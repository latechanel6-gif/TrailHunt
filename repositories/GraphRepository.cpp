#include "GraphRepository.h"
#include <iostream>
#include <sqlite3.h>
#include <string>
#include <unordered_map>

namespace
{
// Якщо Graph(true) сам додає зворотне ребро в addEdge, у БД зберігай
// кожну дорогу ОДИН раз (тільки A->B). Підправ, якщо у тебе інакше.
constexpr bool kBidirected = true;

// RAII-обгортка: finalize викликається автоматично, витоків не буде.
class Statement
{
public:
  Statement (sqlite3 *db, const char *sql) : db_ (db)
  {
    if (sqlite3_prepare_v2 (db_, sql, -1, &stmt_, nullptr) != SQLITE_OK)
      {
        std::cerr << sqlite3_errmsg (db_) << "\n";
        stmt_ = nullptr;
      }
  }
  ~Statement () { sqlite3_finalize (stmt_); } // finalize (nullptr) безпечний
  Statement (const Statement &) = delete;
  Statement &operator= (const Statement &) = delete;

  bool
  ok () const
  {
    return stmt_ != nullptr;
  }
  sqlite3_stmt *
  get () const
  {
    return stmt_;
  }

  // для INSERT / UPDATE / DELETE
  bool
  exec ()
  {
    if (sqlite3_step (stmt_) != SQLITE_DONE)
      {
        std::cerr << sqlite3_errmsg (db_) << "\n";
        return false;
      }
    return true;
  }

private:
  sqlite3 *db_;
  sqlite3_stmt *stmt_ = nullptr;
};

// RAII-транзакція: без commit () у деструкторі робиться ROLLBACK.
class Transaction
{
public:
  explicit Transaction (sqlite3 *db) : db_ (db)
  {
    if (sqlite3_exec (db_, "BEGIN", nullptr, nullptr, nullptr) == SQLITE_OK)
      active_ = true;
    else
      std::cerr << sqlite3_errmsg (db_) << "\n";
  }
  ~Transaction ()
  {
    if (active_)
      sqlite3_exec (db_, "ROLLBACK", nullptr, nullptr, nullptr);
  }
  Transaction (const Transaction &) = delete;
  Transaction &operator= (const Transaction &) = delete;

  bool
  ok () const
  {
    return active_;
  }
  bool
  commit ()
  {
    if (!active_)
      return false;
    if (sqlite3_exec (db_, "COMMIT", nullptr, nullptr, nullptr) != SQLITE_OK)
      {
        std::cerr << sqlite3_errmsg (db_) << "\n";
        return false;
      }
    active_ = false;
    return true;
  }

private:
  sqlite3 *db_;
  bool active_ = false;
};

std::string
columnText (sqlite3_stmt *stmt, int col)
{
  const unsigned char *text = sqlite3_column_text (stmt, col);
  return text ? reinterpret_cast<const char *> (text) : "";
}
} // namespace

GraphRepository::GraphRepository (Database &database) : database_ (database) {}

Graph
GraphRepository::loadGraph () const
{
  Graph graph (kBidirected);
  sqlite3 *db = database_.connection ();

  // id у БД може мати "дірки" (після видалень), а Graph нумерує вершини
  // підряд, тому запам'ятовуємо відповідність id в БД -> індекс у Graph.
  std::unordered_map<int, int> indexOf;

  {
    Statement s (db, "SELECT id, name, latitude, longitude, elevation "
                     "FROM Vertex ORDER BY id");
    if (!s.ok ())
      return graph;

    int rc;
    while ((rc = sqlite3_step (s.get ())) == SQLITE_ROW)
      {
        int id = sqlite3_column_int (s.get (), 0);
        std::string name = columnText (s.get (), 1);
        double lat = sqlite3_column_double (s.get (), 2);
        double lon = sqlite3_column_double (s.get (), 3);
        double elevation = sqlite3_column_double (s.get (), 4);

        // Graph::addVertex повертає const Vertex &, а не індекс; індекс
        // нової вершини це її позиція в кінці списку. Порядок параметрів:
        // (name, elevation, latitude, longitude).
        graph.addVertex (name, elevation, lat, lon);
        indexOf[id] = graph.size () - 1;
        graph.setVertexId (indexOf[id], id);
      }
    if (rc != SQLITE_DONE)
      std::cerr << sqlite3_errmsg (db) << "\n";
  }

  {
    Statement s (db, "SELECT fromId, toId, distance, ascent, descent, "
                     "estimatedTime FROM Edge ORDER BY id");
    if (!s.ok ())
      return graph;

    int rc;
    while ((rc = sqlite3_step (s.get ())) == SQLITE_ROW)
      {
        auto from = indexOf.find (sqlite3_column_int (s.get (), 0));
        auto to = indexOf.find (sqlite3_column_int (s.get (), 1));
        if (from == indexOf.end () || to == indexOf.end ())
          continue; // ребро на неіснуючу вершину пропускаємо

        graph.addEdge (from->second, to->second,
                       sqlite3_column_double (s.get (), 2),
                       sqlite3_column_double (s.get (), 3),
                       sqlite3_column_double (s.get (), 4),
                       sqlite3_column_double (s.get (), 5));
      }
    if (rc != SQLITE_DONE)
      std::cerr << sqlite3_errmsg (db) << "\n";
  }

  return graph;
}

int
GraphRepository::addVertex (const Vertex &v)
{
  sqlite3 *db = database_.connection ();
  Statement s (db, "INSERT INTO Vertex (name, latitude, longitude, elevation) "
                   "VALUES (?, ?, ?, ?)");
  if (!s.ok ())
    return -1;

  sqlite3_bind_text (s.get (), 1, v.name.c_str (), -1, SQLITE_TRANSIENT);
  sqlite3_bind_double (s.get (), 2, v.latitude);
  sqlite3_bind_double (s.get (), 3, v.longitude);
  sqlite3_bind_double (s.get (), 4, v.elevation);

  if (!s.exec ())
    return -1;
  return static_cast<int> (sqlite3_last_insert_rowid (db));
}

bool
GraphRepository::updateVertex (const Vertex &v)
{
  sqlite3 *db = database_.connection ();
  Statement s (db, "UPDATE Vertex SET name = ?, latitude = ?, longitude = ?, "
                   "elevation = ? WHERE id = ?");
  if (!s.ok ())
    return false;

  sqlite3_bind_text (s.get (), 1, v.name.c_str (), -1, SQLITE_TRANSIENT);
  sqlite3_bind_double (s.get (), 2, v.latitude);
  sqlite3_bind_double (s.get (), 3, v.longitude);
  sqlite3_bind_double (s.get (), 4, v.elevation);
  sqlite3_bind_int (s.get (), 5, v.id);

  return s.exec () && sqlite3_changes (db) > 0;
}

bool
GraphRepository::removeVertex (int id)
{
  sqlite3 *db = database_.connection ();
  Transaction tx (db);
  if (!tx.ok ())
    return false;

  {
    Statement s (db, "DELETE FROM Edge WHERE fromId = ? OR toId = ?");
    if (!s.ok ())
      return false;
    sqlite3_bind_int (s.get (), 1, id);
    sqlite3_bind_int (s.get (), 2, id);
    if (!s.exec ())
      return false;
  }

  Statement s (db, "DELETE FROM Vertex WHERE id = ?");
  if (!s.ok ())
    return false;
  sqlite3_bind_int (s.get (), 1, id);
  if (!s.exec ())
    return false;

  if (sqlite3_changes (db) == 0) // такої вершини немає
    return false;

  return tx.commit ();
}

int
GraphRepository::addEdge (int from, const Edge &e)
{
  sqlite3 *db = database_.connection ();
  Statement s (db, "INSERT INTO Edge (fromId, toId, distance, ascent, "
                   "descent, estimatedTime) VALUES (?, ?, ?, ?, ?, ?)");
  if (!s.ok ())
    return -1;

  sqlite3_bind_int (s.get (), 1, from);
  sqlite3_bind_int (s.get (), 2, e.to);
  sqlite3_bind_double (s.get (), 3, e.distance);
  sqlite3_bind_double (s.get (), 4, e.ascent);
  sqlite3_bind_double (s.get (), 5, e.descent);
  sqlite3_bind_double (s.get (), 6, e.estimatedTime);

  if (!s.exec ())
    return -1;
  return static_cast<int> (sqlite3_last_insert_rowid (db));
}

bool
GraphRepository::updateEdge (int id, const Edge &e)
{
  sqlite3 *db = database_.connection ();
  Statement s (db, "UPDATE Edge SET toId = ?, distance = ?, ascent = ?, "
                   "descent = ?, estimatedTime = ? WHERE id = ?");
  if (!s.ok ())
    return false;

  sqlite3_bind_int (s.get (), 1, e.to);
  sqlite3_bind_double (s.get (), 2, e.distance);
  sqlite3_bind_double (s.get (), 3, e.ascent);
  sqlite3_bind_double (s.get (), 4, e.descent);
  sqlite3_bind_double (s.get (), 5, e.estimatedTime);
  sqlite3_bind_int (s.get (), 6, id);

  return s.exec () && sqlite3_changes (db) > 0;
}

bool
GraphRepository::removeEdge (int id)
{
  sqlite3 *db = database_.connection ();
  Statement s (db, "DELETE FROM Edge WHERE id = ?");
  if (!s.ok ())
    return false;

  sqlite3_bind_int (s.get (), 1, id);
  return s.exec () && sqlite3_changes (db) > 0;
}
