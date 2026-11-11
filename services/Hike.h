#ifndef HIKE_H
#define HIKE_H
#include "Equipment.h"
#include "Route.h"
#include <string>
#include <vector>
class Hike
{
private:
  struct HikeEquipment
  {
    Equipment equipment;
    int quantity;
  };
  int id_;
  std::string name_;
  Route route_;
  std::vector<HikeEquipment> equipment_;

public:
  Hike (std::string name, Route route);
  const std::vector<HikeEquipment> &getEquipment () const;
  void addEquipment (Equipment &eq, int quantity);
};

#endif // HIKE_H
