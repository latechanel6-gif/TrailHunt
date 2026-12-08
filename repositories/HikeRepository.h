#ifndef HIKEREPOSITORY_H
#define HIKEREPOSITORY_H

#include "EquipmentRepository.h"
#include "RouteRepository.h"
#include "database/db.h"
#include "repositories/IRepository.h"
#include "services/Hike.h"
#include <vector>

class HikeRepository : public IRepository<Hike>
{
private:
  Database &database_;
  RouteRepository routeRepo_;
  EquipmentRepository equipmentRepo_;

  void loadEquipment (Hike &hike) const;
  bool insertEquipment (int hikeId, const std::vector<HikeEquipment> &items);
  bool deleteEquipment (int hikeId);

public:
  explicit HikeRepository (Database &database);

  std::vector<Hike> getAll () const override;
  Hike getById (int id) const override;
  int add (const Hike &item) override;
  bool update (const Hike &item);
  bool remove (int id) override;
};

#endif // HIKEREPOSITORY_H
