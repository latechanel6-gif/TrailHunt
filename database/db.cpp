#include "db.h"

#include <iostream>

Database::Database () : path_ ("/home/volodia/Cursova_oop/APP/trailhunt.db") {}

Database::~Database () { close (); }

bool
Database::open (const std::string &path)
{
  close ();
  path_ = path;

  if (sqlite3_open (path_.c_str (), &db_) != SQLITE_OK)
    {
      std::cerr << sqlite3_errmsg (db_) << "\n";
      return false;
    }

  sqlite3_exec (db_, "PRAGMA foreign_keys = ON;", nullptr, nullptr, nullptr);
  return true;
}

bool
Database::open ()
{
  if (db_ != nullptr)
    return true;

  if (sqlite3_open (path_.c_str (), &db_) != SQLITE_OK)
    {
      std::cerr << "Cannot open database: "
                << (db_ ? sqlite3_errmsg (db_) : "out of memory") << "\n";
      close ();
      return false;
    }

  return execute ("PRAGMA foreign_keys = ON;");
}

void
Database::close ()
{
  if (db_ != nullptr)
    {
      sqlite3_close (db_);
      db_ = nullptr;
    }
}

bool
Database::execute (const std::string &sql)
{
  if (db_ == nullptr)
    {
      std::cerr << "Database is not open\n";
      return false;
    }

  char *errMsg = nullptr;
  if (sqlite3_exec (db_, sql.c_str (), nullptr, nullptr, &errMsg) != SQLITE_OK)
    {
      std::cerr << "SQL error: " << (errMsg ? errMsg : "unknown") << "\n";
      sqlite3_free (errMsg);
      return false;
    }
  return true;
}

int
Database::lastInsertId () const
{
  if (db_ == nullptr)
    return -1;
  return static_cast<int> (sqlite3_last_insert_rowid (db_));
}

sqlite3 *
Database::connection () const
{
  return db_;
}
