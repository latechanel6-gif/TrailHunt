#include "HikesPage.h"

#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPushButton>
#include <QSpinBox>
#include <QTableWidget>
#include <QVBoxLayout>

#include <cmath>

HikesPage::HikesPage (HikeRepository &hikes, EquipmentManager &equipment,
                      QWidget *parent)
    : QWidget (parent), hikeRepo_ (hikes), manager_ (equipment)
{
  list_ = new QListWidget;
  details_ = new QLabel ("Оберіть похід зі списку.");
  details_->setAlignment (Qt::AlignTop | Qt::AlignLeft);
  details_->setWordWrap (true);

  auto *showBtn = new QPushButton ("Показати на карті");
  auto *delBtn = new QPushButton ("Видалити");
  auto *buttons = new QHBoxLayout;
  buttons->addStretch (1);
  buttons->addWidget (showBtn);
  buttons->addWidget (delBtn);

  auto *layout = new QVBoxLayout (this);
  layout->addWidget (list_, 1);
  layout->addWidget (details_, 2);
  layout->addLayout (buttons);

  connect (list_, &QListWidget::currentRowChanged, this,
           &HikesPage::onSelected);
  connect (showBtn, &QPushButton::clicked, this, &HikesPage::showOnMap);
  connect (delBtn, &QPushButton::clicked, this, &HikesPage::removeHike);

  reload ();
}

void
HikesPage::reload ()
{
  hikes_ = hikeRepo_.getAll ();
  list_->clear ();
  for (const Hike &h : hikes_)
    list_->addItem (QString::fromUtf8 (h.getName ().c_str ()));
  details_->setText ("Оберіть похід зі списку.");
}

void
HikesPage::onSelected ()
{
  const int row = list_->currentRow ();
  if (row < 0 || row >= static_cast<int> (hikes_.size ()))
    return;

  const Hike &h = hikes_[row];
  const RouteData r = h.getRoute ().getData ();
  const int min = static_cast<int> (std::lround (r.estimatedTime * 60.0));

  QString text = QString ("Відстань: %1 км\nНабір висоти: %2 м\n"
                          "Час: %3 год %4 хв\nВершин на шляху: %5\n\n"
                          "Спорядження:\n")
                     .arg (r.distanceKm, 0, 'f', 1)
                     .arg (r.elevationGain, 0, 'f', 0)
                     .arg (min / 60)
                     .arg (min % 60)
                     .arg (r.vertexIds.size ());

  double total = 0.0;
  for (const HikeEquipment &it : h.getEquipment ())
    {
      total += it.equipment.getWeight () * it.quantity;
      text += QString ("• %1 × %2 (%3 кг)\n")
                  .arg (QString::fromUtf8 (it.equipment.getName ().c_str ()))
                  .arg (it.quantity)
                  .arg (it.equipment.getWeight () * it.quantity, 0, 'f', 2);
    }
  if (h.getEquipment ().empty ())
    text += "— немає —\n";
  text += QString ("\nЗагальна вага: %1 кг").arg (total, 0, 'f', 2);
  details_->setText (text);
}

void
HikesPage::showOnMap ()
{
  const int row = list_->currentRow ();
  if (row < 0 || row >= static_cast<int> (hikes_.size ()))
    {
      QMessageBox::information (this, "Походи", "Оберіть похід зі списку.");
      return;
    }
  emit showRoute (hikes_[row].getRoute ().getData ().vertexIds);
}

void
HikesPage::removeHike ()
{
  const int row = list_->currentRow ();
  if (row < 0 || row >= static_cast<int> (hikes_.size ()))
    {
      QMessageBox::information (this, "Походи", "Оберіть похід зі списку.");
      return;
    }
  if (QMessageBox::question (this, "Видалення", "Видалити обраний похід?")
      != QMessageBox::Yes)
    return;
  if (!hikeRepo_.remove (hikes_[row].getId ()))
    QMessageBox::warning (this, "Помилка", "Не вдалося видалити похід.");
  reload ();
}

void
HikesPage::createHike (const RouteData &route)
{
  const std::vector<Equipment> &items = manager_.items ();

  QDialog dlg (this);
  dlg.setWindowTitle ("Зберегти похід");
  dlg.resize (420, 480);
  auto *form = new QFormLayout (&dlg);

  auto *name = new QLineEdit;
  form->addRow ("Назва:", name);

  // кількість 0 = предмет не береться в похід
  auto *table = new QTableWidget (static_cast<int> (items.size ()), 2);
  table->setHorizontalHeaderLabels ({ "Спорядження", "Кількість" });
  table->horizontalHeader ()->setSectionResizeMode (0, QHeaderView::Stretch);
  table->verticalHeader ()->hide ();
  table->setEditTriggers (QAbstractItemView::NoEditTriggers);
  for (int r = 0; r < static_cast<int> (items.size ()); ++r)
    {
      table->setItem (r, 0,
                      new QTableWidgetItem (
                          QString::fromUtf8 (items[r].getName ().c_str ())));
      auto *spin = new QSpinBox;
      spin->setRange (0, 20);
      table->setCellWidget (r, 1, spin);
    }
  form->addRow (table);

  auto *box
      = new QDialogButtonBox (QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
  form->addRow (box);
  connect (box, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
  connect (box, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);

  while (dlg.exec () == QDialog::Accepted)
    {
      if (name->text ().trimmed ().isEmpty ())
        {
          QMessageBox::warning (&dlg, "Помилка", "Введіть назву походу.");
          continue;
        }

      Hike hike (name->text ().trimmed ().toUtf8 ().toStdString (),
                 Route (route));
      for (int r = 0; r < static_cast<int> (items.size ()); ++r)
        {
          const int q
              = qobject_cast<QSpinBox *> (table->cellWidget (r, 1))->value ();
          if (q > 0)
            {
              Equipment eq = items[r];
              hike.addEquipment (eq, q);
            }
        }

      if (hikeRepo_.add (hike) < 0)
        QMessageBox::warning (this, "Помилка", "Не вдалося зберегти похід.");
      else
        reload ();
      return;
    }
}
