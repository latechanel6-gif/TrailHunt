#include "Hike.h"
#include <stdexcept>

Hike::Hike (std::string name, Route route) : name_ (name), route_ (route) {}
const std::vector<HikeEquipment> &
Hike::getEquipment () const
{
  return this->equipment_;
}

void
Hike::addEquipment (Equipment &eq, int quantity)
{
  if (quantity <= 0)
    throw std::invalid_argument ("Quantity must be greater than 0.");

  for (auto &item : equipment_)
    {
      if (item.equipment.getId () == eq.getId ())
        {
          item.quantity += quantity;
          return;
        }
    }
  equipment_.push_back ({ eq, quantity });
}

#include "Hike.h"

int
Hike::getId () const
{
  return id_;
}

void
Hike::setId (int id)
{
  id_ = id;
}

const std::string &
Hike::getName () const
{
  return name_;
}

const Route &
Hike::getRoute () const
{
  return route_;
}
