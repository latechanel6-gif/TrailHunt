#pragma once
#include <sqlite3.h>
#include <string>
class Database
{
private:
  std::string path_;
  sqlite3 *db_ = nullptr;

public:
  Database ();
  ~Database ();

  Database (const Database &) = delete;
  Database &operator= (const Database &) = delete;

  bool open ();
  bool open (const std::string &path); // новий
  void close ();

  bool execute (const std::string &sql);
  int lastInsertId () const;

  sqlite3 *connection () const;
};
