#ifndef EQUIPMENTPAGE_H
#define EQUIPMENTPAGE_H

#include <QWidget>

class EquipmentManager;
class QComboBox;
class QLabel;
class QLineEdit;
class QTableWidget;

// Вкладка "Спорядження": пошук, фільтр, сортування, додати/змінити/видалити.
class EquipmentPage : public QWidget
{
  Q_OBJECT

public:
  explicit EquipmentPage (EquipmentManager &manager,
                          QWidget *parent = nullptr);
  void reload ();

private slots:
  void refresh ();
  void addItem ();
  void editItem ();
  void removeItem ();

private:
  int selectedId () const;

  EquipmentManager &manager_;
  QLineEdit *search_ = nullptr;
  QComboBox *categoryBox_ = nullptr;
  QComboBox *sortBox_ = nullptr;
  QComboBox *orderBox_ = nullptr;
  QTableWidget *table_ = nullptr;
  QLabel *totalLabel_ = nullptr;
};

#endif // EQUIPMENTPAGE_H
