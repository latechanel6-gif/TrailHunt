#include "EquipmentManager.h"
#include <algorithm>
#include <cctype>
#include <numeric>
#include <utility>

namespace
{
std::string
toLower (std::string s)
{
  std::transform (s.begin (), s.end (), s.begin (),
                  [] (unsigned char ch) { return std::tolower (ch); });
  return s;
}
}

EquipmentManager::EquipmentManager (EquipmentRepository &repository)
    : repository_ (repository)
{
}

void
EquipmentManager::load ()
{
  items_ = repository_.getAll ();
}

bool
EquipmentManager::add (Equipment item)
{
  int id = repository_.add (item);
  if (id <= 0)
    return false;

  item.setId (id);
  items_.push_back (std::move (item));
  return true;
}

bool
EquipmentManager::update (const Equipment &item)
{
  EquipmentUpdate changes;
  changes.name = item.getName ();
  changes.weight = item.getWeight ();
  changes.category = item.getCategory ();

  if (!repository_.update (item.getId (), changes))
    return false;

  auto it
      = std::find_if (items_.begin (), items_.end (), [&] (const Equipment &e)
                        { return e.getId () == item.getId (); });
  if (it != items_.end ())
    *it = item;
  return true;
}

bool
EquipmentManager::remove (int id)
{
  if (!repository_.remove (id))
    return false;

  items_.erase (std::remove_if (items_.begin (), items_.end (),
                                [id] (const Equipment &e)
                                  { return e.getId () == id; }),
                items_.end ());
  return true;
}

const std::vector<Equipment> &
EquipmentManager::items () const
{
  return items_;
}

std::vector<Equipment>
EquipmentManager::searchByName (const std::string &query) const
{
  std::vector<Equipment> result;
  const std::string needle = toLower (query);

  std::copy_if (
      items_.begin (), items_.end (), std::back_inserter (result),
      [&] (const Equipment &e)
        { return toLower (e.getName ()).find (needle) != std::string::npos; });
  return result;
}

std::vector<Equipment>
EquipmentManager::filterByCategory (Category c) const
{
  std::vector<Equipment> result;

  std::copy_if (items_.begin (), items_.end (), std::back_inserter (result),
                [c] (const Equipment &e) { return e.getCategory () == c; });
  return result;
}

std::vector<Equipment>
EquipmentManager::filterByWeight (double min, double max) const
{
  std::vector<Equipment> result;

  std::copy_if (items_.begin (), items_.end (), std::back_inserter (result),
                [=] (const Equipment &e)
                  { return e.getWeight () >= min && e.getWeight () <= max; });
  return result;
}

void
EquipmentManager::sortBy (SortField field, bool ascending)
{
  auto less = [field] (const Equipment &a, const Equipment &b)
    {
      switch (field)
        {
        case SortField::Name:
          return a.getName () < b.getName ();
        case SortField::Weight:
          return a.getWeight () < b.getWeight ();
        case SortField::Category:
          return static_cast<int> (a.getCategory ())
                 < static_cast<int> (b.getCategory ());
        }
      return false;
    };

  std::stable_sort (items_.begin (), items_.end (),
                    [&] (const Equipment &a, const Equipment &b)
                      { return ascending ? less (a, b) : less (b, a); });
}

double
EquipmentManager::totalWeight () const
{
  return std::accumulate (items_.begin (), items_.end (), 0.0,
                          [] (double sum, const Equipment &e)
                            { return sum + e.getWeight (); });
}
