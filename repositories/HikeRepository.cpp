#include "HikeRepository.h"
#include <iostream>
#include <sqlite3.h>
#include <utility>

HikeRepository::HikeRepository (Database &database)
    : database_ (database), routeRepo_ (database), equipmentRepo_ (database)
{
}

void
HikeRepository::loadEquipment (Hike &hike) const
{
  sqlite3_stmt *stmt = nullptr;
  const char *sql
      = "SELECT equipmentId, quantity FROM HikeEquipment WHERE hikeId = ?";

  if (sqlite3_prepare_v2 (database_.connection (), sql, -1, &stmt, nullptr)
      != SQLITE_OK)
    {
      std::cerr << sqlite3_errmsg (database_.connection ()) << "\n";
      return;
    }

  sqlite3_bind_int (stmt, 1, hike.getId ());

  while (sqlite3_step (stmt) == SQLITE_ROW)
    {
      int equipmentId = sqlite3_column_int (stmt, 0);
      int quantity = sqlite3_column_int (stmt, 1);
      Equipment equipment = equipmentRepo_.getById (equipmentId);

      hike.addEquipment (equipment, quantity);
    }

  sqlite3_finalize (stmt);
}

bool
HikeRepository::insertEquipment (int hikeId,
                                 const std::vector<HikeEquipment> &items)
{
  sqlite3_stmt *stmt = nullptr;
  const char *sql = "INSERT INTO HikeEquipment (hikeId, equipmentId, "
                    "quantity) VALUES (?, ?, ?)";

  if (sqlite3_prepare_v2 (database_.connection (), sql, -1, &stmt, nullptr)
      != SQLITE_OK)
    {
      std::cerr << sqlite3_errmsg (database_.connection ()) << "\n";
      return false;
    }

  for (const HikeEquipment &item : items)
    {
      sqlite3_reset (stmt);
      sqlite3_bind_int (stmt, 1, hikeId);
      sqlite3_bind_int (stmt, 2, item.equipment.getId ());
      sqlite3_bind_int (stmt, 3, item.quantity);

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
HikeRepository::deleteEquipment (int hikeId)
{
  sqlite3_stmt *stmt = nullptr;
  const char *sql = "DELETE FROM HikeEquipment WHERE hikeId = ?";

  if (sqlite3_prepare_v2 (database_.connection (), sql, -1, &stmt, nullptr)
      != SQLITE_OK)
    {
      std::cerr << sqlite3_errmsg (database_.connection ()) << "\n";
      return false;
    }

  sqlite3_bind_int (stmt, 1, hikeId);
  bool ok = sqlite3_step (stmt) == SQLITE_DONE;

  if (!ok)
    std::cerr << sqlite3_errmsg (database_.connection ()) << "\n";

  sqlite3_finalize (stmt);
  return ok;
}

std::vector<Hike>
HikeRepository::getAll () const
{
  std::vector<Hike> result;
  sqlite3_stmt *stmt = nullptr;
  const char *sql = "SELECT id, name, routeId FROM Hike";

  if (sqlite3_prepare_v2 (database_.connection (), sql, -1, &stmt, nullptr)
      != SQLITE_OK)
    {
      std::cerr << sqlite3_errmsg (database_.connection ()) << "\n";
      return {};
    }

  while (sqlite3_step (stmt) == SQLITE_ROW)
    {
      int id = sqlite3_column_int (stmt, 0);
      const unsigned char *text = sqlite3_column_text (stmt, 1);
      std::string name = text ? reinterpret_cast<const char *> (text) : "";
      int routeId = sqlite3_column_int (stmt, 2);

      Hike hike (name, routeRepo_.getById (routeId));
      hike.setId (id);
      loadEquipment (hike);

      result.push_back (std::move (hike));
    }

  sqlite3_finalize (stmt);
  return result;
}

Hike
HikeRepository::getById (int id) const
{
  Hike hike ("", Route ());
  sqlite3_stmt *stmt = nullptr;
  const char *sql = "SELECT id, name, routeId FROM Hike WHERE id = ?";

  if (sqlite3_prepare_v2 (database_.connection (), sql, -1, &stmt, nullptr)
      != SQLITE_OK)
    {
      std::cerr << sqlite3_errmsg (database_.connection ()) << "\n";
      return hike;
    }

  sqlite3_bind_int (stmt, 1, id);

  if (sqlite3_step (stmt) == SQLITE_ROW)
    {
      const unsigned char *text = sqlite3_column_text (stmt, 1);
      std::string name = text ? reinterpret_cast<const char *> (text) : "";
      int routeId = sqlite3_column_int (stmt, 2);

      hike = Hike (name, routeRepo_.getById (routeId));
      hike.setId (sqlite3_column_int (stmt, 0));
      loadEquipment (hike);
    }

  sqlite3_finalize (stmt);
  return hike;
}

int
HikeRepository::add (const Hike &item)
{
  sqlite3 *db = database_.connection ();

  int routeId = item.getRoute ().getId ();
  bool routeCreated = false;

  if (routeId == 0)
    {
      routeId = routeRepo_.add (item.getRoute ());
      if (routeId < 0)
        return -1;
      routeCreated = true;
    }

  auto rollback = [&] ()
    {
      sqlite3_exec (db, "ROLLBACK", nullptr, nullptr, nullptr);
      if (routeCreated)
        routeRepo_.remove (routeId);
      return -1;
    };

  if (sqlite3_exec (db, "BEGIN", nullptr, nullptr, nullptr) != SQLITE_OK)
    {
      std::cerr << sqlite3_errmsg (db) << "\n";
      return rollback ();
    }

  sqlite3_stmt *stmt = nullptr;
  const char *sql = "INSERT INTO Hike (name, routeId) VALUES (?, ?)";

  if (sqlite3_prepare_v2 (db, sql, -1, &stmt, nullptr) != SQLITE_OK)
    {
      std::cerr << sqlite3_errmsg (db) << "\n";
      return rollback ();
    }

  sqlite3_bind_text (stmt, 1, item.getName ().c_str (), -1, SQLITE_TRANSIENT);
  sqlite3_bind_int (stmt, 2, routeId);

  if (sqlite3_step (stmt) != SQLITE_DONE)
    {
      std::cerr << sqlite3_errmsg (db) << "\n";
      sqlite3_finalize (stmt);
      return rollback ();
    }
  sqlite3_finalize (stmt);

  int newId = static_cast<int> (sqlite3_last_insert_rowid (db));

  if (!insertEquipment (newId, item.getEquipment ()))
    return rollback ();

  sqlite3_exec (db, "COMMIT", nullptr, nullptr, nullptr);
  return newId;
}

bool
HikeRepository::update (const Hike &item)
{
  sqlite3 *db = database_.connection ();

  if (sqlite3_exec (db, "BEGIN", nullptr, nullptr, nullptr) != SQLITE_OK)
    {
      std::cerr << sqlite3_errmsg (db) << "\n";
      return false;
    }

  sqlite3_stmt *stmt = nullptr;
  const char *sql = "UPDATE Hike SET name = ?, routeId = ? WHERE id = ?";

  if (sqlite3_prepare_v2 (db, sql, -1, &stmt, nullptr) != SQLITE_OK)
    {
      std::cerr << sqlite3_errmsg (db) << "\n";
      sqlite3_exec (db, "ROLLBACK", nullptr, nullptr, nullptr);
      return false;
    }

  sqlite3_bind_text (stmt, 1, item.getName ().c_str (), -1, SQLITE_TRANSIENT);
  sqlite3_bind_int (stmt, 2, item.getRoute ().getId ());
  sqlite3_bind_int (stmt, 3, item.getId ());

  bool ok = sqlite3_step (stmt) == SQLITE_DONE;
  if (!ok)
    std::cerr << sqlite3_errmsg (db) << "\n";
  sqlite3_finalize (stmt);

  if (!ok || sqlite3_changes (db) == 0)
    {
      sqlite3_exec (db, "ROLLBACK", nullptr, nullptr, nullptr);
      return false;
    }

  if (!deleteEquipment (item.getId ())
      || !insertEquipment (item.getId (), item.getEquipment ()))
    {
      sqlite3_exec (db, "ROLLBACK", nullptr, nullptr, nullptr);
      return false;
    }

  sqlite3_exec (db, "COMMIT", nullptr, nullptr, nullptr);
  return true;
}

bool
HikeRepository::remove (int id)
{
  sqlite3 *db = database_.connection ();

  if (sqlite3_exec (db, "BEGIN", nullptr, nullptr, nullptr) != SQLITE_OK)
    {
      std::cerr << sqlite3_errmsg (db) << "\n";
      return false;
    }

  if (!deleteEquipment (id))
    {
      sqlite3_exec (db, "ROLLBACK", nullptr, nullptr, nullptr);
      return false;
    }

  sqlite3_stmt *stmt = nullptr;
  const char *sql = "DELETE FROM Hike WHERE id = ?";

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
