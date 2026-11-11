#ifndef EQUIPMENT_H
#define EQUIPMENT_H
#include <optional>
#include <string>

enum class Category
{
  Clothing,         // Одяг
  Footwear,         // Взуття
  Backpack,         // Рюкзаки та сумки
  Shelter,          // Намет, тент, бівак
  Sleeping,         // Спальники, килимки, подушки
  Cooking,          // Пальники, посуд, приладдя для готування
  Food,             // Їжа та туристичні раціони
  Hydration,        // Пляшки, фляги, гідратори
  WaterTreatment,   // Фільтри та засоби очищення води
  Navigation,       // Карти, компаси, GPS
  Lighting,         // Ліхтарі та запасні джерела світла
  Electronics,      // Павербанки, зарядні пристрої
  FirstAid,         // Аптечка та медичні засоби
  Safety,           // Свистки, аварійні ковдри, засоби сигналізації
  Tools,            // Ножі, мультитули, ремонтні інструменти
  Trekking,         // Трекінгові палиці, гамаші
  Climbing,         // Альпіністське спорядження
  Hygiene,          // Засоби гігієни
  SunProtection,    // Окуляри, сонцезахисні засоби
  InsectProtection, // Засоби від комах і кліщів
  Waterproofing,    // Дощовики, чохли, гермомішки
  Storage,          // Органайзери, пакувальні мішки
  Repair,           // Ремонтні набори, латки, клей
  Documents,        // Документи та дозволи
  Other,            // Інше
  Unknown
};
class Equipment
{
private:
  int id_ = 0;
  std::string name_ = "Something";
  double weight_ = 0.0;
  Category category_ = Category::Other;

public:
  Equipment () = default;
  Equipment (std::string name, double weight, Category category);
  double getWeight () const;
  int getId () const;
  std::string getName () const;
  Category getCategory () const;
  void setId (int id);
  void setName (const std::string &name);
  void setWeight (double weight);
  void setCategory (Category category);
  std::optional<Category> toCategory (const std::string &category);
  std::string toString (Category category) const;
};

#endif // EQUIPMENT_H
