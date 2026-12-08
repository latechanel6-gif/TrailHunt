#include "EquipmentPage.h"
#include "services/EquipmentManager.h"

#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>

#include <algorithm>

namespace
{
// Порядок = enum class Category (без Unknown)
const char *const kCategoryNames[] = { "Одяг",
                                       "Взуття",
                                       "Рюкзаки та сумки",
                                       "Намет, тент",
                                       "Спальне",
                                       "Готування",
                                       "Їжа",
                                       "Пляшки, фляги",
                                       "Очищення води",
                                       "Навігація",
                                       "Світло",
                                       "Електроніка",
                                       "Аптечка",
                                       "Безпека",
                                       "Інструменти",
                                       "Трекінг",
                                       "Альпінізм",
                                       "Гігієна",
                                       "Захист від сонця",
                                       "Захист від комах",
                                       "Дощовики",
                                       "Зберігання",
                                       "Ремонт",
                                       "Документи",
                                       "Інше" };
constexpr int kCategoryCount = sizeof (kCategoryNames) / sizeof (char *);

QString
categoryName (Category c)
{
  const int i = static_cast<int> (c);
  return i >= 0 && i < kCategoryCount ? QString::fromUtf8 (kCategoryNames[i])
                                      : QString::fromUtf8 ("—");
}

void
fillCategories (QComboBox *box)
{
  for (int i = 0; i < kCategoryCount; ++i)
    box->addItem (QString::fromUtf8 (kCategoryNames[i]), i);
}

// Діалог додавання / редагування одного предмета.
bool
editDialog (QWidget *parent, const QString &title, Equipment &item)
{
  QDialog dlg (parent);
  dlg.setWindowTitle (title);
  auto *form = new QFormLayout (&dlg);

  auto *name = new QLineEdit (QString::fromUtf8 (item.getName ().c_str ()));
  auto *weight = new QDoubleSpinBox;
  weight->setRange (0.01, 100.0);
  weight->setDecimals (2);
  weight->setSuffix (" кг");
  weight->setValue (item.getWeight () > 0 ? item.getWeight () : 0.5);
  auto *category = new QComboBox;
  fillCategories (category);
  category->setCurrentIndex (std::clamp (
      static_cast<int> (item.getCategory ()), 0, kCategoryCount - 1));

  form->addRow ("Назва:", name);
  form->addRow ("Вага:", weight);
  form->addRow ("Категорія:", category);

  auto *buttons
      = new QDialogButtonBox (QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
  form->addRow (buttons);
  QObject::connect (buttons, &QDialogButtonBox::accepted, &dlg,
                    &QDialog::accept);
  QObject::connect (buttons, &QDialogButtonBox::rejected, &dlg,
                    &QDialog::reject);

  while (dlg.exec () == QDialog::Accepted)
    {
      if (name->text ().trimmed ().isEmpty ())
        {
          QMessageBox::warning (&dlg, "Помилка", "Введіть назву предмета.");
          continue;
        }
      item.setName (name->text ().trimmed ().toUtf8 ().toStdString ());
      item.setWeight (weight->value ());
      item.setCategory (static_cast<Category> (category->currentIndex ()));
      return true;
    }
  return false;
}
} // namespace

EquipmentPage::EquipmentPage (EquipmentManager &manager, QWidget *parent)
    : QWidget (parent), manager_ (manager)
{
  search_ = new QLineEdit;
  search_->setPlaceholderText ("Пошук за назвою…");
  search_->setClearButtonEnabled (true);

  categoryBox_ = new QComboBox;
  categoryBox_->addItem ("Усі категорії", -1);
  fillCategories (categoryBox_);

  sortBox_ = new QComboBox;
  sortBox_->addItems ({ "Сортувати: назва", "Сортувати: вага",
                        "Сортувати: категорія" }); // = enum SortField
  orderBox_ = new QComboBox;
  orderBox_->addItems ({ "За зростанням", "За спаданням" });

  auto *filters = new QHBoxLayout;
  filters->addWidget (search_, 1);
  filters->addWidget (categoryBox_);
  filters->addWidget (sortBox_);
  filters->addWidget (orderBox_);

  table_ = new QTableWidget (0, 3);
  table_->setHorizontalHeaderLabels ({ "Назва", "Вага, кг", "Категорія" });
  table_->horizontalHeader ()->setSectionResizeMode (0, QHeaderView::Stretch);
  table_->setSelectionBehavior (QAbstractItemView::SelectRows);
  table_->setSelectionMode (QAbstractItemView::SingleSelection);
  table_->setEditTriggers (QAbstractItemView::NoEditTriggers);
  table_->verticalHeader ()->hide ();

  auto *addBtn = new QPushButton ("Додати");
  auto *editBtn = new QPushButton ("Змінити");
  auto *delBtn = new QPushButton ("Видалити");
  totalLabel_ = new QLabel;

  auto *bottom = new QHBoxLayout;
  bottom->addWidget (totalLabel_, 1);
  bottom->addWidget (addBtn);
  bottom->addWidget (editBtn);
  bottom->addWidget (delBtn);

  auto *layout = new QVBoxLayout (this);
  layout->addLayout (filters);
  layout->addWidget (table_, 1);
  layout->addLayout (bottom);

  connect (search_, &QLineEdit::textChanged, this, &EquipmentPage::refresh);
  connect (categoryBox_, QOverload<int>::of (&QComboBox::currentIndexChanged),
           this, &EquipmentPage::refresh);
  connect (sortBox_, QOverload<int>::of (&QComboBox::currentIndexChanged),
           this, &EquipmentPage::refresh);
  connect (orderBox_, QOverload<int>::of (&QComboBox::currentIndexChanged),
           this, &EquipmentPage::refresh);
  connect (addBtn, &QPushButton::clicked, this, &EquipmentPage::addItem);
  connect (editBtn, &QPushButton::clicked, this, &EquipmentPage::editItem);
  connect (table_, &QTableWidget::cellDoubleClicked, this,
           &EquipmentPage::editItem);
  connect (delBtn, &QPushButton::clicked, this, &EquipmentPage::removeItem);

  reload ();
}

void
EquipmentPage::reload ()
{
  manager_.load ();
  refresh ();
}

void
EquipmentPage::refresh ()
{
  manager_.sortBy (static_cast<SortField> (sortBox_->currentIndex ()),
                   orderBox_->currentIndex () == 0);

  // пошук і фільтр зберігають порядок сортування
  std::vector<Equipment> view = manager_.searchByName (
      search_->text ().trimmed ().toUtf8 ().toStdString ());
  const int cat = categoryBox_->currentData ().toInt ();
  if (cat >= 0)
    view.erase (std::remove_if (
                    view.begin (), view.end (), [cat] (const Equipment &e)
                      { return static_cast<int> (e.getCategory ()) != cat; }),
                view.end ());

  table_->setRowCount (static_cast<int> (view.size ()));
  double shown = 0.0;
  for (int r = 0; r < static_cast<int> (view.size ()); ++r)
    {
      const Equipment &e = view[r];
      shown += e.getWeight ();

      auto *nameItem
          = new QTableWidgetItem (QString::fromUtf8 (e.getName ().c_str ()));
      nameItem->setData (Qt::UserRole, e.getId ());
      auto *weightItem
          = new QTableWidgetItem (QString::number (e.getWeight (), 'f', 2));
      weightItem->setTextAlignment (Qt::AlignRight | Qt::AlignVCenter);
      table_->setItem (r, 0, nameItem);
      table_->setItem (r, 1, weightItem);
      table_->setItem (r, 2,
                       new QTableWidgetItem (categoryName (e.getCategory ())));
    }

  totalLabel_->setText (
      QString ("Загальна вага: %1 кг   (показано %2 з %3, %4 кг)")
          .arg (manager_.totalWeight (), 0, 'f', 2)
          .arg (view.size ())
          .arg (manager_.items ().size ())
          .arg (shown, 0, 'f', 2));
}

int
EquipmentPage::selectedId () const
{
  const int row = table_->currentRow ();
  if (row < 0 || table_->item (row, 0) == nullptr)
    return -1;
  return table_->item (row, 0)->data (Qt::UserRole).toInt ();
}

void
EquipmentPage::addItem ()
{
  Equipment item;
  if (!editDialog (this, "Новий предмет", item))
    return;
  if (!manager_.add (item))
    QMessageBox::warning (this, "Помилка", "Не вдалося зберегти предмет.");
  refresh ();
}

void
EquipmentPage::editItem ()
{
  const int id = selectedId ();
  if (id < 0)
    {
      QMessageBox::information (this, "Спорядження",
                                "Оберіть предмет у таблиці.");
      return;
    }
  const auto &all = manager_.items ();
  auto it = std::find_if (all.begin (), all.end (), [id] (const Equipment &e)
                            { return e.getId () == id; });
  if (it == all.end ())
    return;

  Equipment item = *it;
  if (!editDialog (this, "Змінити предмет", item))
    return;
  if (!manager_.update (item))
    QMessageBox::warning (this, "Помилка", "Не вдалося змінити предмет.");
  refresh ();
}

void
EquipmentPage::removeItem ()
{
  const int id = selectedId ();
  if (id < 0)
    {
      QMessageBox::information (this, "Спорядження",
                                "Оберіть предмет у таблиці.");
      return;
    }
  if (QMessageBox::question (this, "Видалення", "Видалити обраний предмет?")
      != QMessageBox::Yes)
    return;
  if (!manager_.remove (id))
    QMessageBox::warning (this, "Помилка", "Не вдалося видалити предмет.");
  refresh ();
}
