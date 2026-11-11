#include <iostream>
#include <vector>

#include "database/db.h"
#include "repositories/EquipmentRepository.h"
#include "services/Equipment.h"

int
main ()
{
  Equipment eqic;
  Database db;
  if (!db.open ())
    {
      std::cerr << "Failed to open database\n";
      return 1;
    }

  EquipmentRepository repo (db);

  Equipment eq = repo.getById (45);
  std::string category = eqic.toString (eq.getCategory ());

  std::cout << eq.getId () << " | " << eq.getName () << " | "
            << eq.getWeight () << " kg | category: " << category << "\n";

  if (repo.remove (63) != true)
    {
      std::cout << "Fuck you";
    }
  else
    {
      std::cout << "Hello";
    }

  return 0;
}
