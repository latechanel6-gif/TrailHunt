// Спорядження: EquipmentManager, EquipmentRepository, Equipment, Hike.
#include "repositories/EquipmentRepository.h"
#include "services/Equipment.h"
#include "services/EquipmentManager.h"
#include "services/Hike.h"
#include "tests/Test_db.h"
#include <gtest/gtest.h>
#include <stdexcept>

class EquipmentManagerTest : public ::testing::Test
{
protected:
  TestDb t;
  EquipmentRepository repo{ t.db };
  EquipmentManager mgr{ repo };

  void
  add (const std::string &name, double weight, Category c)
  {
    mgr.add (Equipment (name, weight, c));
  }

  void
  fill ()
  {
    add ("Tent", 1.9, Category::Shelter);
    add ("Stove", 0.4, Category::Cooking);
    add ("Boots", 1.2, Category::Footwear);
  }

  std::vector<std::string>
  names (const std::vector<Equipment> &v) const
  {
    std::vector<std::string> out;
    for (const Equipment &e : v)
      out.push_back (e.getName ());
    return out;
  }
};

// ---- додавання / збереження / завантаження --------------------------------
TEST_F (EquipmentManagerTest, AddAssignsIdAndPersists)
{
  add ("Tent", 1.9, Category::Shelter);
  ASSERT_EQ (mgr.items ().size (), 1u);
  EXPECT_GT (mgr.items ()[0].getId (), 0);

  EquipmentManager other (repo); // нове завантаження з БД
  other.load ();
  ASSERT_EQ (other.items ().size (), 1u);
  EXPECT_EQ (other.items ()[0].getName (), "Tent");
  EXPECT_NEAR (other.items ()[0].getWeight (), 1.9, 1e-9);
  EXPECT_EQ (other.items ()[0].getCategory (), Category::Shelter);
}

// ---- зміна ----------------------------------------------------------------
TEST_F (EquipmentManagerTest, UpdatePersistsChanges)
{
  add ("Tent", 1.9, Category::Shelter);
  Equipment item = mgr.items ()[0];
  item.setName ("Big tent");
  item.setWeight (2.5);
  item.setCategory (Category::Other);
  mgr.update (item);

  EquipmentManager other (repo);
  other.load ();
  ASSERT_EQ (other.items ().size (), 1u);
  EXPECT_EQ (other.items ()[0].getName (), "Big tent");
  EXPECT_NEAR (other.items ()[0].getWeight (), 2.5, 1e-9);
  EXPECT_EQ (other.items ()[0].getCategory (), Category::Other);
}

// ---- видалення ------------------------------------------------------------
TEST_F (EquipmentManagerTest, RemoveDeletesFromMemoryAndDb)
{
  fill ();
  const int id = mgr.items ()[0].getId ();
  mgr.remove (id);
  EXPECT_EQ (mgr.items ().size (), 2u);

  EquipmentManager other (repo);
  other.load ();
  EXPECT_EQ (other.items ().size (), 2u);
}

TEST_F (EquipmentManagerTest, RemoveUnknownIdChangesNothing)
{
  fill ();
  mgr.remove (9999);
  EXPECT_EQ (mgr.items ().size (), 3u);
}

// ---- пошук ----------------------------------------------------------------
TEST_F (EquipmentManagerTest, SearchByNameIsCaseInsensitive)
{
  add ("Tent", 1.9, Category::Shelter);
  add ("tent pegs", 0.2, Category::Repair);
  add ("Stove", 0.4, Category::Cooking);

  EXPECT_EQ (mgr.searchByName ("TENT").size (), 2u);
  EXPECT_EQ (mgr.searchByName ("stove").size (), 1u);
  EXPECT_EQ (mgr.searchByName ("xyz").size (), 0u);
  EXPECT_EQ (mgr.searchByName ("").size (), 3u);
}

// ---- фільтрація -----------------------------------------------------------
TEST_F (EquipmentManagerTest, FilterByCategory)
{
  fill ();
  add ("Pegs", 0.2, Category::Shelter);

  EXPECT_EQ (mgr.filterByCategory (Category::Shelter).size (), 2u);
  EXPECT_EQ (mgr.filterByCategory (Category::Cooking).size (), 1u);
  EXPECT_EQ (mgr.filterByCategory (Category::Climbing).size (), 0u);
}

TEST_F (EquipmentManagerTest, FilterByWeightIsInclusive)
{
  add ("A", 0.5, Category::Other);
  add ("B", 1.0, Category::Other);
  add ("C", 2.0, Category::Other);

  EXPECT_EQ (mgr.filterByWeight (0.5, 1.0).size (), 2u);
  EXPECT_EQ (mgr.filterByWeight (1.5, 3.0).size (), 1u);
  EXPECT_EQ (mgr.filterByWeight (5.0, 9.0).size (), 0u);
}

// ---- сортування -----------------------------------------------------------
TEST_F (EquipmentManagerTest, SortByNameAscendingAndDescending)
{
  fill ();
  mgr.sortBy (SortField::Name, true);
  EXPECT_EQ (names (mgr.items ()),
             (std::vector<std::string>{ "Boots", "Stove", "Tent" }));
  mgr.sortBy (SortField::Name, false);
  EXPECT_EQ (names (mgr.items ()),
             (std::vector<std::string>{ "Tent", "Stove", "Boots" }));
}

TEST_F (EquipmentManagerTest, SortByWeight)
{
  fill ();
  mgr.sortBy (SortField::Weight, true);
  EXPECT_EQ (names (mgr.items ()),
             (std::vector<std::string>{ "Stove", "Boots", "Tent" }));
}

TEST_F (EquipmentManagerTest, SortByCategoryUsesEnumOrder)
{
  fill (); // Footwear < Shelter < Cooking? (порядок за enum)
  mgr.sortBy (SortField::Category, true);
  // enum: Footwear(1) < Shelter(3) < Cooking(5)
  EXPECT_EQ (names (mgr.items ()),
             (std::vector<std::string>{ "Boots", "Tent", "Stove" }));
}

// ---- загальна вага --------------------------------------------------------
TEST_F (EquipmentManagerTest, TotalWeight)
{
  EXPECT_NEAR (mgr.totalWeight (), 0.0, 1e-9);
  fill ();
  EXPECT_NEAR (mgr.totalWeight (), 3.5, 1e-9);
}

// ---------------------------------------------------------------------------
// Некоректні дані
// ---------------------------------------------------------------------------
TEST (EquipmentTest, NonPositiveWeightIsIgnored)
{
  Equipment e;
  e.setWeight (1.5);
  e.setWeight (-3.0);
  EXPECT_NEAR (e.getWeight (), 1.5, 1e-9);
  e.setWeight (0.0);
  EXPECT_NEAR (e.getWeight (), 1.5, 1e-9);
}

TEST (EquipmentTest, UnknownCategoryStringIsRejected)
{
  Equipment e;
  EXPECT_FALSE (e.toCategory ("garbage").has_value ());
  EXPECT_FALSE (e.toCategory ("").has_value ());
}

TEST (EquipmentTest, CategoryStringRoundTrip)
{
  Equipment e;
  for (int i = static_cast<int> (Category::Clothing);
       i <= static_cast<int> (Category::Other); ++i)
    {
      const Category c = static_cast<Category> (i);
      auto back = e.toCategory (e.toString (c));
      ASSERT_TRUE (back.has_value ());
      EXPECT_EQ (*back, c);
    }
}

TEST_F (EquipmentManagerTest, RepositoryRejectsBadOperations)
{
  EquipmentUpdate none; // нічого не змінюємо
  EXPECT_FALSE (repo.update (1, none));
  EXPECT_FALSE (repo.remove (9999));
  EXPECT_EQ (repo.getById (9999).getId (), 0); // не знайдено -> порожній
}

// ---------------------------------------------------------------------------
// Спорядження в поході
// ---------------------------------------------------------------------------
TEST (HikeTest, SameEquipmentIsMergedByQuantity)
{
  Hike h ("Test", Route ());
  Equipment e ("Tent", 1.9, Category::Shelter);
  e.setId (1);
  h.addEquipment (e, 1);
  h.addEquipment (e, 2);

  ASSERT_EQ (h.getEquipment ().size (), 1u);
  EXPECT_EQ (h.getEquipment ()[0].quantity, 3);
}

TEST (HikeTest, NonPositiveQuantityThrows)
{
  Hike h ("Test", Route ());
  Equipment e ("Tent", 1.9, Category::Shelter);
  e.setId (1);
  EXPECT_THROW (h.addEquipment (e, 0), std::invalid_argument);
  EXPECT_THROW (h.addEquipment (e, -2), std::invalid_argument);
}
