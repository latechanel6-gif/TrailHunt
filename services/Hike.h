#ifndef HIKE_H
#define HIKE_H
#include "Equipment.h"
#include "Route.h"
#include <string>
#include <vector>
struct HikeEquipment
{
  const Equipment equipment;
  int quantity;
};

class Hike
{
private:
  int id_ = 0;
  std::string name_;
  Route route_;
  std::vector<HikeEquipment> equipment_;

public:
  Hike (std::string name, Route route);
  const std::vector<HikeEquipment> &getEquipment () const;
  void addEquipment (Equipment &eq, int quantity);
  int getId () const;
  const std::string &getName () const;
  const Route &getRoute () const;
  void setId (int id);
};

#endif // HIKE_H
