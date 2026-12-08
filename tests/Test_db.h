#ifndef TEST_DB_H
#define TEST_DB_H

#include "database/db.h"
#include <string>

// Та сама схема, що й у carpathians.sql / reset_hikes.sql (без даних).
inline const char *kTestSchema = R"SQL(
PRAGMA foreign_keys = ON;
CREATE TABLE IF NOT EXISTS Vertex (
  id INTEGER PRIMARY KEY AUTOINCREMENT, name TEXT NOT NULL,
  latitude REAL NOT NULL, longitude REAL NOT NULL, elevation REAL NOT NULL DEFAULT 0);
CREATE TABLE IF NOT EXISTS Edge (
  id INTEGER PRIMARY KEY AUTOINCREMENT,
  fromId INTEGER NOT NULL REFERENCES Vertex(id) ON DELETE CASCADE,
  toId INTEGER NOT NULL REFERENCES Vertex(id) ON DELETE CASCADE,
  distance REAL NOT NULL CHECK (distance >= 0),
  ascent REAL NOT NULL DEFAULT 0 CHECK (ascent >= 0),
  descent REAL NOT NULL DEFAULT 0 CHECK (descent >= 0),
  estimatedTime REAL NOT NULL DEFAULT 0 CHECK (estimatedTime >= 0));
CREATE TABLE IF NOT EXISTS Equipment (
  id INTEGER PRIMARY KEY AUTOINCREMENT, name TEXT NOT NULL,
  weight REAL NOT NULL DEFAULT 0, category TEXT NOT NULL DEFAULT 'Other');
CREATE TABLE IF NOT EXISTS Route (
  id INTEGER PRIMARY KEY AUTOINCREMENT, distanceKm REAL NOT NULL DEFAULT 0,
  elevationGain REAL NOT NULL DEFAULT 0, estimatedTime REAL NOT NULL DEFAULT 0);
CREATE TABLE IF NOT EXISTS vertexIds (
  id INTEGER NOT NULL, position INTEGER NOT NULL,
  routeId INTEGER NOT NULL REFERENCES Route(id) ON DELETE CASCADE,
  PRIMARY KEY (routeId, position));
CREATE TABLE IF NOT EXISTS Hike (
  id INTEGER PRIMARY KEY AUTOINCREMENT, name TEXT NOT NULL,
  routeId INTEGER NOT NULL REFERENCES Route(id));
CREATE TABLE IF NOT EXISTS HikeEquipment (
  hikeId INTEGER NOT NULL REFERENCES Hike(id) ON DELETE CASCADE,
  equipmentId INTEGER NOT NULL REFERENCES Equipment(id),
  quantity INTEGER NOT NULL CHECK (quantity > 0),
  PRIMARY KEY (hikeId, equipmentId));
)SQL";

// Порожня БД у пам'яті зі схемою; кожен тест отримує свою.
class TestDb
{
public:
  Database db;
  TestDb ()
  {
    db.open (std::string (":memory:"));
    db.execute (kTestSchema);
  }
};

#endif // TEST_DB_H
