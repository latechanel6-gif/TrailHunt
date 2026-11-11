#include "Hike.h"
#include <stdexcept>

Hike::Hike (std::string name, Route route) : name_ (name), route_ (route) {}
const std::vector<Hike::HikeEquipment> &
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
