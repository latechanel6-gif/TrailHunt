#ifndef EQUIPMENTREPOSITORY_H
#define EQUIPMENTREPOSITORY_H

#include "IRepository.h"
#include "database/db.h"
#include "services/Equipment.h"
#include <sqlite3.h>
#include <vector>

struct EquipmentUpdate
{
  std::optional<std::string> name;
  std::optional<double> weight;
  std::optional<Category> category;
};

class EquipmentRepository : public IRepository<Equipment>
{
private:
  Database &database_;

public:
  explicit EquipmentRepository (Database &database);

  std::vector<Equipment> getAll () const override;
  Equipment getById (int id) const override;
  int add (const Equipment &item) override;
  bool update (int id, const EquipmentUpdate &changes);
  bool remove (int id) override;
};

#endif
