#include "RouteRepository.h"
#include <iostream>
#include <optional>
#include <utility>

RouteRepository::RouteRepository (Database &database) : database_ (database) {}

std::vector<int>
RouteRepository::getVertexIds (int routeId) const
{
  std::vector<int> result;
  sqlite3_stmt *stmt = nullptr;

  const char *sql
      = "SELECT id FROM vertexIds WHERE routeId = ? ORDER BY position";

  if (sqlite3_prepare_v2 (database_.connection (), sql, -1, &stmt, nullptr)
      != SQLITE_OK)
    {
      std::cerr << sqlite3_errmsg (database_.connection ()) << "\n";
      return {};
    }

  if (sqlite3_bind_int (stmt, 1, routeId) != SQLITE_OK)
    {
      std::cerr << sqlite3_errmsg (database_.connection ()) << "\n";
      sqlite3_finalize (stmt);
      return {};
    }

  while (sqlite3_step (stmt) == SQLITE_ROW)
    {
      result.push_back (sqlite3_column_int (stmt, 0));
    }

  sqlite3_finalize (stmt);
  return result;
}

std::vector<Route>
RouteRepository::getAll () const
{
  std::vector<Route> result;
  sqlite3_stmt *stmt = nullptr;

  const char *sql
      = "SELECT id, distanceKm, elevationGain, estimatedTime FROM Route";

  if (sqlite3_prepare_v2 (database_.connection (), sql, -1, &stmt, nullptr)
      != SQLITE_OK)
    {
      std::cerr << sqlite3_errmsg (database_.connection ()) << "\n";
      return {};
    }

  while (sqlite3_step (stmt) == SQLITE_ROW)
    {
      Route route;
      int id = sqlite3_column_int (stmt, 0);

      route.setId (id);
      route.setDistanceKm (sqlite3_column_double (stmt, 1));
      route.setElevationGain (sqlite3_column_double (stmt, 2));
      route.setEstimatedTime (sqlite3_column_double (stmt, 3));
      route.setVertexIds (getVertexIds (id));

      result.push_back (std::move (route));
    }

  sqlite3_finalize (stmt);
  return result;
}

bool
RouteRepository::insertVertexIds (int routeId, const std::vector<int> &ids)
{
  sqlite3_stmt *stmt = nullptr;
  const char *sql
      = "INSERT INTO vertexIds (id, position, routeId) VALUES (?, ?, ?)";

  if (sqlite3_prepare_v2 (database_.connection (), sql, -1, &stmt, nullptr)
      != SQLITE_OK)
    {
      std::cerr << sqlite3_errmsg (database_.connection ()) << "\n";
      return false;
    }

  for (std::size_t i = 0; i < ids.size (); ++i)
    {
      sqlite3_reset (stmt);
      sqlite3_bind_int (stmt, 1, ids[i]);
      sqlite3_bind_int (stmt, 2, static_cast<int> (i));
      sqlite3_bind_int (stmt, 3, routeId);

      if (sqlite3_step (stmt) != SQLITE_DONE)
        {
          std::cerr << sqlite3_errmsg (database_.connection ()) << "\n";
          sqlite3_finalize (stmt);
          return false;
        }
    }

  sqlite3_finalize (stmt);
  return true;
}

bool
RouteRepository::deleteVertexIds (int routeId)
{
  sqlite3_stmt *stmt = nullptr;
  const char *sql = "DELETE FROM vertexIds WHERE routeId = ?";

  if (sqlite3_prepare_v2 (database_.connection (), sql, -1, &stmt, nullptr)
      != SQLITE_OK)
    {
      std::cerr << sqlite3_errmsg (database_.connection ()) << "\n";
      return false;
    }

  sqlite3_bind_int (stmt, 1, routeId);
  bool ok = sqlite3_step (stmt) == SQLITE_DONE;

  if (!ok)
    std::cerr << sqlite3_errmsg (database_.connection ()) << "\n";

  sqlite3_finalize (stmt);
  return ok;
}

Route
RouteRepository::getById (int id) const
{
  Route route;
  sqlite3_stmt *stmt = nullptr;

  const char *sql = "SELECT id, distanceKm, elevationGain, estimatedTime "
                    "FROM Route WHERE id = ?";

  if (sqlite3_prepare_v2 (database_.connection (), sql, -1, &stmt, nullptr)
      != SQLITE_OK)
    {
      std::cerr << sqlite3_errmsg (database_.connection ()) << "\n";
      return route;
    }

  sqlite3_bind_int (stmt, 1, id);

  if (sqlite3_step (stmt) == SQLITE_ROW)
    {
      route.setId (sqlite3_column_int (stmt, 0));
      route.setDistanceKm (sqlite3_column_double (stmt, 1));
      route.setElevationGain (sqlite3_column_double (stmt, 2));
      route.setEstimatedTime (sqlite3_column_double (stmt, 3));
      route.setVertexIds (getVertexIds (id));
    }

  sqlite3_finalize (stmt);
  return route;
}

int
RouteRepository::add (const Route &item)
{
  sqlite3 *db = database_.connection ();

  if (sqlite3_exec (db, "BEGIN", nullptr, nullptr, nullptr) != SQLITE_OK)
    {
      std::cerr << sqlite3_errmsg (db) << "\n";
      return -1;
    }

  sqlite3_stmt *stmt = nullptr;
  const char *sql = "INSERT INTO Route (distanceKm, elevationGain, "
                    "estimatedTime) VALUES (?, ?, ?)";

  if (sqlite3_prepare_v2 (db, sql, -1, &stmt, nullptr) != SQLITE_OK)
    {
      std::cerr << sqlite3_errmsg (db) << "\n";
      sqlite3_exec (db, "ROLLBACK", nullptr, nullptr, nullptr);
      return -1;
    }

  const RouteData &data = item.getData ();
  sqlite3_bind_double (stmt, 1, data.distanceKm);
  sqlite3_bind_double (stmt, 2, data.elevationGain);
  sqlite3_bind_double (stmt, 3, data.estimatedTime);

  if (sqlite3_step (stmt) != SQLITE_DONE)
    {
      std::cerr << sqlite3_errmsg (db) << "\n";
      sqlite3_finalize (stmt);
      sqlite3_exec (db, "ROLLBACK", nullptr, nullptr, nullptr);
      return -1;
    }
  sqlite3_finalize (stmt);

  int newId = static_cast<int> (sqlite3_last_insert_rowid (db));

  if (!insertVertexIds (newId, data.vertexIds))
    {
      sqlite3_exec (db, "ROLLBACK", nullptr, nullptr, nullptr);
      return -1;
    }

  sqlite3_exec (db, "COMMIT", nullptr, nullptr, nullptr);
  return newId;
}

bool
RouteRepository::update (int id, const RouteUpdate &changes)
{
  sqlite3 *db = database_.connection ();

  if (sqlite3_exec (db, "BEGIN", nullptr, nullptr, nullptr) != SQLITE_OK)
    {
      std::cerr << sqlite3_errmsg (db) << "\n";
      return false;
    }

  sqlite3_stmt *stmt = nullptr;
  // COALESCE залишає стару значення, якщо прив'язано NULL
  const char *sql = "UPDATE Route SET "
                    "distanceKm = COALESCE(?, distanceKm), "
                    "elevationGain = COALESCE(?, elevationGain), "
                    "estimatedTime = COALESCE(?, estimatedTime) "
                    "WHERE id = ?";

  if (sqlite3_prepare_v2 (db, sql, -1, &stmt, nullptr) != SQLITE_OK)
    {
      std::cerr << sqlite3_errmsg (db) << "\n";
      sqlite3_exec (db, "ROLLBACK", nullptr, nullptr, nullptr);
      return false;
    }

  auto bindOpt = [&] (int index, const std::optional<double> &value)
    {
      if (value)
        sqlite3_bind_double (stmt, index, *value);
      else
        sqlite3_bind_null (stmt, index);
    };

  bindOpt (1, changes.distanceKm);
  bindOpt (2, changes.elevationGain);
  bindOpt (3, changes.estimatedTime);
  sqlite3_bind_int (stmt, 4, id);

  bool ok = sqlite3_step (stmt) == SQLITE_DONE;
  if (!ok)
    std::cerr << sqlite3_errmsg (db) << "\n";
  sqlite3_finalize (stmt);

  // sqlite3_changes () == 0 означає, що маршруту з таким id немає
  if (!ok || sqlite3_changes (db) == 0)
    {
      sqlite3_exec (db, "ROLLBACK", nullptr, nullptr, nullptr);
      return false;
    }

  if (changes.vertexIds)
    {
      if (!deleteVertexIds (id) || !insertVertexIds (id, *changes.vertexIds))
        {
          sqlite3_exec (db, "ROLLBACK", nullptr, nullptr, nullptr);
          return false;
        }
    }

  sqlite3_exec (db, "COMMIT", nullptr, nullptr, nullptr);
  return true;
}

bool
RouteRepository::remove (int id)
{
  sqlite3 *db = database_.connection ();

  if (sqlite3_exec (db, "BEGIN", nullptr, nullptr, nullptr) != SQLITE_OK)
    {
      std::cerr << sqlite3_errmsg (db) << "\n";
      return false;
    }

  if (!deleteVertexIds (id))
    {
      sqlite3_exec (db, "ROLLBACK", nullptr, nullptr, nullptr);
      return false;
    }

  sqlite3_stmt *stmt = nullptr;
  const char *sql = "DELETE FROM Route WHERE id = ?";

  if (sqlite3_prepare_v2 (db, sql, -1, &stmt, nullptr) != SQLITE_OK)
    {
      std::cerr << sqlite3_errmsg (db) << "\n";
      sqlite3_exec (db, "ROLLBACK", nullptr, nullptr, nullptr);
      return false;
    }

  sqlite3_bind_int (stmt, 1, id);
  bool ok = sqlite3_step (stmt) == SQLITE_DONE;
  if (!ok)
    std::cerr << sqlite3_errmsg (db) << "\n";
  sqlite3_finalize (stmt);

  if (!ok || sqlite3_changes (db) == 0)
    {
      sqlite3_exec (db, "ROLLBACK", nullptr, nullptr, nullptr);
      return false;
    }

  sqlite3_exec (db, "COMMIT", nullptr, nullptr, nullptr);
  return true;
}
