#ifndef HIKESPAGE_H
#define HIKESPAGE_H

#include "repositories/HikeRepository.h"
#include "services/EquipmentManager.h"

#include <QWidget>
#include <vector>

class QLabel;
class QListWidget;

// Вкладка "Походи": збережені маршрути зі спорядженням.
class HikesPage : public QWidget
{
  Q_OBJECT

public:
  HikesPage (HikeRepository &hikes, EquipmentManager &equipment,
             QWidget *parent = nullptr);

  void reload ();
  // route.vertexIds = id вершин у БД; показує діалог (назва + спорядження)
  void createHike (const RouteData &route);

signals:
  void showRoute (const std::vector<int> &dbVertexIds);

private slots:
  void onSelected ();
  void showOnMap ();
  void removeHike ();

private:
  HikeRepository &hikeRepo_;
  EquipmentManager &manager_;
  std::vector<Hike> hikes_;

  QListWidget *list_ = nullptr;
  QLabel *details_ = nullptr;
};

#endif // HIKESPAGE_H
