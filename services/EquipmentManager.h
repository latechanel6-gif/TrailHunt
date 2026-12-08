#ifndef EQUIPMENTMANAGER_H
#define EQUIPMENTMANAGER_H

#include "repositories/EquipmentRepository.h"
#include "services/Equipment.h"
#include <string>
#include <vector>

enum class SortField
{
  Name,
  Weight,
  Category
};

class EquipmentManager
{
private:
  EquipmentRepository &repository_;
  std::vector<Equipment> items_;

public:
  explicit EquipmentManager (EquipmentRepository &repository);

  void load ();

  bool add (Equipment item);
  bool update (const Equipment &item);
  bool remove (int id);

  const std::vector<Equipment> &items () const;

  std::vector<Equipment> searchByName (const std::string &query) const;
  std::vector<Equipment> filterByCategory (Category c) const;
  std::vector<Equipment> filterByWeight (double min, double max) const;

  void sortBy (SortField field, bool ascending);
  double totalWeight () const;
};

#endif // EQUIPMENTMANAGER_H
