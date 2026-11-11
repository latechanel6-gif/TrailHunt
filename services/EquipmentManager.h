
#ifndef EQUIPMENT_MANAGER_H
#define EQUIPMENT_MANAGER_H

#include <string>
#include <vector>

#include "Equipment.h"

#include "repositories/EquipmentRepository.h"

class EquipmentManager
{
private:
  EquipmentRepository &repository_;
  std::vector<Equipment> items_;

public:
  explicit EquipmentManager (EquipmentRepository &repository);

  void load () const;
  void add (Equipment item);
  void update (const Equipment &item);
  void remove (int id);

  const std::vector<Equipment> &items () const;

  std::vector<Equipment> searchByName (std::string query) const;
  std::vector<Equipment> filterByCategory (Category c) const;
  std::vector<Equipment> filterByWeight (double min, double max) const;

  double totalWeight () const;
};

#endif // EQUIPMENT_MANAGER_H
