#include "Equipment.h"

Equipment::Equipment (std::string name, double weight, Category category)
    : name_ (name), weight_ (weight), category_ (category)
{
}

double
Equipment::getWeight () const
{
  return this->weight_;
}

std::string
Equipment::getName () const
{
  return this->name_;
}
int
Equipment::getId () const
{
  return this->id_;
}

Category
Equipment::getCategory () const
{
  return this->category_;
}

void
Equipment::setId (int id)
{
  this->id_ = id;
}

void
Equipment::setName (const std::string &name)
{
  this->name_ = name;
}

void
Equipment::setWeight (double weight)
{
  if (weight > 0.0)
    {
      this->weight_ = weight;
    }
}

void
Equipment::setCategory (Category category)
{
  this->category_ = category;
}

std::optional<Category>
Equipment::toCategory (const std::string &category)
{
  if (category == "Clothing")
    return Category::Clothing;
  if (category == "Footwear")
    return Category::Footwear;
  if (category == "Backpack")
    return Category::Backpack;
  if (category == "Shelter")
    return Category::Shelter;
  if (category == "Sleeping")
    return Category::Sleeping;
  if (category == "Cooking")
    return Category::Cooking;
  if (category == "Food")
    return Category::Food;
  if (category == "Hydration")
    return Category::Hydration;
  if (category == "WaterTreatment")
    return Category::WaterTreatment;
  if (category == "Navigation")
    return Category::Navigation;
  if (category == "Lighting")
    return Category::Lighting;
  if (category == "Electronics")
    return Category::Electronics;
  if (category == "FirstAid")
    return Category::FirstAid;
  if (category == "Safety")
    return Category::Safety;
  if (category == "Tools")
    return Category::Tools;
  if (category == "Trekking")
    return Category::Trekking;
  if (category == "Climbing")
    return Category::Climbing;
  if (category == "Hygiene")
    return Category::Hygiene;
  if (category == "SunProtection")
    return Category::SunProtection;
  if (category == "InsectProtection")
    return Category::InsectProtection;
  if (category == "Waterproofing")
    return Category::Waterproofing;
  if (category == "Storage")
    return Category::Storage;
  if (category == "Repair")
    return Category::Repair;
  if (category == "Documents")
    return Category::Documents;
  if (category == "Other")
    return Category::Other;

  return std::nullopt;
}

std::string
Equipment::toString (Category category) const
{
  switch (category)
    {
    case Category::Clothing:
      return "Clothing";
    case Category::Footwear:
      return "Footwear";
    case Category::Backpack:
      return "Backpack";
    case Category::Shelter:
      return "Shelter";
    case Category::Sleeping:
      return "Sleeping";
    case Category::Cooking:
      return "Cooking";
    case Category::Food:
      return "Food";
    case Category::Hydration:
      return "Hydration";
    case Category::WaterTreatment:
      return "WaterTreatment";
    case Category::Navigation:
      return "Navigation";
    case Category::Lighting:
      return "Lighting";
    case Category::Electronics:
      return "Electronics";
    case Category::FirstAid:
      return "FirstAid";
    case Category::Safety:
      return "Safety";
    case Category::Tools:
      return "Tools";
    case Category::Trekking:
      return "Trekking";
    case Category::Climbing:
      return "Climbing";
    case Category::Hygiene:
      return "Hygiene";
    case Category::SunProtection:
      return "SunProtection";
    case Category::InsectProtection:
      return "InsectProtection";
    case Category::Waterproofing:
      return "Waterproofing";
    case Category::Storage:
      return "Storage";
    case Category::Repair:
      return "Repair";
    case Category::Documents:
      return "Documents";
    case Category::Other:
      return "Other";
    }

  return "Unknown";
}
