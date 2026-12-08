#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include "database/db.h"
#include "repositories/EquipmentRepository.h"
#include "repositories/GraphRepository.h"
#include "repositories/HikeRepository.h"
#include "services/EquipmentManager.h"
#include "src/algorithm/Graph.h"
#include "src/algorithm/Navigator.h"
#include "src/common/RouteData.h"

#include <QMainWindow>
#include <vector>

class EquipmentPage;
class HikesPage;
class MapWidget;
class QComboBox;
class QLabel;
class QListWidget;
class QRadioButton;

class MainWindow : public QMainWindow
{
  Q_OBJECT

public:
  explicit MainWindow (Database &db, QWidget *parent = nullptr);
  void fitMap (); // викликати після show ()

private slots:
  void onMapClicked (double lat, double lon);
  void onVertexClicked (int index);
  void onAlgorithmChanged (int index);
  void buildRoute ();
  void clearRoute ();
  void removeLastWaypoint ();
  void importSql ();
  void saveHike ();
  void showHikeRoute (const std::vector<int> &dbVertexIds);
  void autoConnect ();
  void reload ();

private:
  bool linkVertices (int i, int j); // індекси в Graph
  void refreshWaypointList ();

  // порядок оголошення важливий: graph_ має бути перед navigator_
  Database &db_;
  GraphRepository repo_;
  EquipmentRepository equipRepo_;
  EquipmentManager equipMgr_;
  HikeRepository hikeRepo_;
  Graph graph_;
  Navigator navigator_;

  MapWidget *map_ = nullptr;
  EquipmentPage *equipPage_ = nullptr;
  HikesPage *hikesPage_ = nullptr;
  RouteData lastRoute_; // останній побудований маршрут (індекси в Graph)
  QRadioButton *routeRadio_ = nullptr;
  QRadioButton *addRadio_ = nullptr;
  QRadioButton *connectRadio_ = nullptr;
  QRadioButton *deleteRadio_ = nullptr;
  QComboBox *algorithmBox_ = nullptr;
  QComboBox *costBox_ = nullptr;
  QListWidget *waypointList_ = nullptr;
  QLabel *resultLabel_ = nullptr;

  std::vector<int> waypoints_; // індекси в Graph
  int pendingLink_ = -1;
};

#endif // MAINWINDOW_H
