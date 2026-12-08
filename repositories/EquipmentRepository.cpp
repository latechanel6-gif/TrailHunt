#include "EquipmentRepository.h"
#include <iostream>
#include <optional>
EquipmentRepository::EquipmentRepository (Database &database)
    : database_ (database)
{
}

std::vector<Equipment>
EquipmentRepository::getAll () const
{
  std::vector<Equipment> result;
  sqlite3_stmt *stmt = nullptr;

  const char *sql = "SELECT * FROM Equipment";

  if (sqlite3_prepare_v2 (database_.connection (), sql, -1, &stmt, nullptr)
      != SQLITE_OK)
    {
      std::cerr << sqlite3_errmsg (database_.connection ()) << "\n";
      return result;
    }

  int rc;

  while ((rc = sqlite3_step (stmt)) == SQLITE_ROW)
    {
      Equipment equipment;
      equipment.setId (sqlite3_column_int (stmt, 0));

      const unsigned char *name = sqlite3_column_text (stmt, 1);
      if (name != nullptr)
        {
          equipment.setName (reinterpret_cast<const char *> (name));
        }
      equipment.setWeight (sqlite3_column_double (stmt, 2));
      const unsigned char *category = sqlite3_column_text (stmt, 3);
      if (category != nullptr)
        {
          std::string raw_category
              = (reinterpret_cast<const char *> (category));

          std::optional<Category> toCategory
              = equipment.toCategory (raw_category);
          if (!toCategory.has_value ())
            {
              equipment.setCategory (Category::Unknown);
            }
          else
            {
              equipment.setCategory (toCategory.value ());
            }
        }
      result.push_back (equipment);
    }
  if (rc != SQLITE_DONE)
    {
      std::cerr << sqlite3_errmsg (database_.connection ()) << '\n';
    }

  sqlite3_finalize (stmt);

  return result;
}

Equipment
EquipmentRepository::getById (int id) const
{
  Equipment equipment;
  sqlite3_stmt *stmt = nullptr;

  const char *sql = "SELECT * FROM Equipment WHERE id IS ?";

  if (sqlite3_prepare_v2 (database_.connection (), sql, -1, &stmt, nullptr)
      != SQLITE_OK)
    {
      std::cerr << sqlite3_errmsg (database_.connection ()) << "\n";
      return equipment;
    }

  if (sqlite3_bind_int (stmt, 1, id) != SQLITE_OK)
    {
      std::cerr << sqlite3_errmsg (database_.connection ()) << '\n';
      sqlite3_finalize (stmt);
      return equipment;
    }

  int rc = sqlite3_step (stmt);
  if (rc == SQLITE_ROW)
    {

      equipment.setId (sqlite3_column_int (stmt, 0));

      const unsigned char *name = sqlite3_column_text (stmt, 1);
      if (name != nullptr)
        {
          equipment.setName (reinterpret_cast<const char *> (name));
        }
      equipment.setWeight (sqlite3_column_double (stmt, 2));
      const unsigned char *category = sqlite3_column_text (stmt, 3);
      if (category != nullptr)
        {
          std::string raw_category
              = (reinterpret_cast<const char *> (category));

          std::optional<Category> toCategory
              = equipment.toCategory (raw_category);
          if (!toCategory.has_value ())
            {
              equipment.setCategory (Category::Unknown);
            }
          else
            {
              equipment.setCategory (toCategory.value ());
            }
        }
    }
  else if (rc != SQLITE_DONE)
    {
      std::cerr << sqlite3_errmsg (database_.connection ()) << '\n';
    }

  sqlite3_finalize (stmt);

  return equipment;
}

int
EquipmentRepository::add (const Equipment &item)
{
  Equipment equipment;
  sqlite3_stmt *stmt = nullptr;

  const char *sql
      = "INSERT INTO Equipment (name, weight, category) VALUES (?, ?, ?)";

  if (sqlite3_prepare_v2 (database_.connection (), sql, -1, &stmt, nullptr)
      != SQLITE_OK)
    {
      std::cerr << sqlite3_errmsg (database_.connection ()) << "\n";
      return -1;
    };

  const std::string name = item.getName ();
  const double weight = item.getWeight ();
  const Category category_raw = item.getCategory ();
  const std::string category = equipment.toString (category_raw);

  if (sqlite3_bind_text (stmt, 1, name.c_str (), -1, SQLITE_TRANSIENT)
      != SQLITE_OK)
    {

      std::cerr << sqlite3_errmsg (database_.connection ()) << '\n';
      sqlite3_finalize (stmt);
      return -1;
    }

  if (sqlite3_bind_double (stmt, 2, weight) != SQLITE_OK)
    {

      std::cerr << sqlite3_errmsg (database_.connection ()) << '\n';
      sqlite3_finalize (stmt);
      return -1;
    }

  if (sqlite3_bind_text (stmt, 3, category.c_str (), -1, SQLITE_TRANSIENT)
      != SQLITE_OK)
    {

      std::cerr << sqlite3_errmsg (database_.connection ()) << '\n';
      sqlite3_finalize (stmt);
      return -1;
    }

  if (sqlite3_step (stmt) != SQLITE_DONE)
    {

      std::cerr << sqlite3_errmsg (database_.connection ()) << '\n';
      sqlite3_finalize (stmt);
      return -1;
    }

  int id
      = static_cast<int> (sqlite3_last_insert_rowid (database_.connection ()));
  sqlite3_finalize (stmt);

  return id;
}

bool
EquipmentRepository::update (int id, const EquipmentUpdate &changes)
{
  sqlite3_stmt *stmt = nullptr;

  std::string sql = "UPDATE Equipment SET ";
  bool first = true;
  if (!changes.name && !changes.weight && !changes.category)
    return false;

  if (changes.name.has_value ())
    {
      sql += "name = ?";
      first = false;
    }

  if (changes.weight.has_value ())
    {
      if (!first)
        sql += ", ";
      sql += "weight = ?";
      first = false;
    }

  if (changes.category.has_value ())
    {
      if (!first)
        sql += ", ";
      sql += "category = ?";
    }

  sql += " WHERE id IS ?";

  if (sqlite3_prepare_v2 (database_.connection (), sql.c_str (), -1, &stmt,
                          nullptr)
      != SQLITE_OK)
    {
      std::cerr << sqlite3_errmsg (database_.connection ()) << '\n';
      sqlite3_finalize (stmt);
      return false;
    }

  int index = 1;

  if (changes.name)
    {
      if (sqlite3_bind_text (stmt, index++, changes.name->c_str (), -1,
                             SQLITE_TRANSIENT)
          != SQLITE_OK)
        {
          std::cerr << sqlite3_errmsg (database_.connection ()) << '\n';
          sqlite3_finalize (stmt);
          return false;
        }
    }

  if (changes.weight)
    {
      if (sqlite3_bind_double (stmt, index++, *changes.weight) != SQLITE_OK)
        {
          std::cerr << sqlite3_errmsg (database_.connection ()) << '\n';
          sqlite3_finalize (stmt);
          return false;
        }
    }

  if (changes.category)
    {
      Equipment eq;

      const std::string category = eq.toString (*changes.category);
      if (sqlite3_bind_text (stmt, index++, category.c_str (), -1,
                             SQLITE_TRANSIENT)
          != SQLITE_OK)
        {
          std::cerr << sqlite3_errmsg (database_.connection ()) << '\n';
          sqlite3_finalize (stmt);
          return false;
        }
    }
  if (sqlite3_bind_int (stmt, index, id) != SQLITE_OK)
    {
      std::cerr << sqlite3_errmsg (database_.connection ()) << '\n';
      sqlite3_finalize (stmt);
      return false;
    };
  if (sqlite3_step (stmt) != SQLITE_DONE)
    {
      std::cerr << sqlite3_errmsg (database_.connection ()) << '\n';
      sqlite3_finalize (stmt);
      return false;
    }
  sqlite3_finalize (stmt);
  // sqlite3_changes () == 0 означає, що предмета з таким id немає
  return sqlite3_changes (database_.connection ()) > 0;
}

bool
EquipmentRepository::remove (int id)
{

  sqlite3_stmt *stmt = nullptr;
  const char *sql = "DELETE FROM Equipment WHERE id IS ?";

  if (sqlite3_prepare_v2 (database_.connection (), sql, -1, &stmt, nullptr)
      != SQLITE_OK)
    {
      std::cerr << sqlite3_errmsg (database_.connection ()) << '\n';
      sqlite3_finalize (stmt);
      return false;
    }

  if (sqlite3_bind_int (stmt, 1, id) != SQLITE_OK)
    {
      std::cerr << sqlite3_errmsg (database_.connection ()) << '\n';
      sqlite3_finalize (stmt);
      return false;
    }

  bool ok = sqlite3_step (stmt) == SQLITE_DONE;
  if (!ok)
    std::cerr << sqlite3_errmsg (database_.connection ()) << '\n';
  sqlite3_finalize (stmt);
  return ok && sqlite3_changes (database_.connection ()) > 0;
}
