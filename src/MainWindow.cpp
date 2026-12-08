#include "MainWindow.h"
#include "EquipmentPage.h"
#include "HikesPage.h"
#include "MapWidget.h"
#include "src/algorithm/PathFindingStrategy.h"

#include <QAction>
#include <QComboBox>
#include <QFile>
#include <QFileDialog>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QLabel>
#include <QListWidget>
#include <QMenuBar>
#include <QMessageBox>
#include <QPushButton>
#include <QRadioButton>
#include <QStatusBar>
#include <QTabWidget>
#include <QVBoxLayout>

#include <algorithm>
#include <cmath>
#include <memory>
#include <set>
#include <utility>

MainWindow::MainWindow (Database &db, QWidget *parent)
    : QMainWindow (parent), db_ (db), repo_ (db), equipRepo_ (db),
      equipMgr_ (equipRepo_), hikeRepo_ (db),
      navigator_ (graph_, std::make_unique<DijkstraStrategy> ())
{
  setWindowTitle ("TrailHunt");
  resize (1100, 700);

  map_ = new MapWidget;

  // ---------- права панель ----------
  auto *panel = new QWidget;
  panel->setFixedWidth (300);
  auto *panelLayout = new QVBoxLayout (panel);

  auto *modeBox = new QGroupBox ("Режим кліку по карті");
  auto *modeLayout = new QVBoxLayout (modeBox);
  routeRadio_ = new QRadioButton ("Маршрут: обирати точки");
  addRadio_ = new QRadioButton ("Додати вершину");
  connectRadio_ = new QRadioButton ("З'єднати дві вершини");
  deleteRadio_ = new QRadioButton ("Видалити вершину");
  routeRadio_->setChecked (true);
  modeLayout->addWidget (routeRadio_);
  modeLayout->addWidget (addRadio_);
  modeLayout->addWidget (connectRadio_);
  modeLayout->addWidget (deleteRadio_);
  panelLayout->addWidget (modeBox);

  auto *routeBox = new QGroupBox ("Маршрут");
  auto *routeLayout = new QVBoxLayout (routeBox);

  algorithmBox_ = new QComboBox;
  algorithmBox_->addItems ({ "Алгоритм: Дейкстра", "Алгоритм: A*" });
  costBox_ = new QComboBox; // порядок = PathFindingStrategy::RouteMode
  costBox_->addItems ({ "Найкоротший (відстань)", "Найшвидший (час)",
                        "Збалансований (з підйомами)" });
  waypointList_ = new QListWidget;
  auto *buildBtn = new QPushButton ("Прокласти маршрут");
  auto *undoBtn = new QPushButton ("Прибрати останню точку");
  auto *clearBtn = new QPushButton ("Очистити");
  auto *saveBtn = new QPushButton ("Зберегти похід");
  resultLabel_ = new QLabel;
  resultLabel_->setWordWrap (true);

  routeLayout->addWidget (algorithmBox_);
  routeLayout->addWidget (costBox_);
  routeLayout->addWidget (new QLabel ("Точки маршруту:"));
  routeLayout->addWidget (waypointList_);
  routeLayout->addWidget (buildBtn);
  routeLayout->addWidget (undoBtn);
  routeLayout->addWidget (clearBtn);
  routeLayout->addWidget (saveBtn);
  routeLayout->addWidget (resultLabel_);
  panelLayout->addWidget (routeBox, 1);

  auto *routePage = new QWidget;
  auto *mainLayout = new QHBoxLayout (routePage);
  mainLayout->addWidget (map_, 1);
  mainLayout->addWidget (panel);

  equipPage_ = new EquipmentPage (equipMgr_);
  hikesPage_ = new HikesPage (hikeRepo_, equipMgr_);

  auto *tabs = new QTabWidget;
  tabs->addTab (routePage, "Маршрути");
  tabs->addTab (equipPage_, "Спорядження");
  tabs->addTab (hikesPage_, "Походи");
  setCentralWidget (tabs);

  // ---------- меню ----------
  QMenu *dataMenu = menuBar ()->addMenu ("Дані");
  dataMenu->addAction ("Імпортувати SQL-файл…", this, &MainWindow::importSql);
  dataMenu->addAction ("З'єднати найближчі вершини", this,
                       &MainWindow::autoConnect);
  QAction *reloadAct = dataMenu->addAction ("Перезавантажити з БД");
  connect (reloadAct, &QAction::triggered, this,
           [this]
             {
               reload ();
               equipPage_->reload ();
             });
  dataMenu->addAction ("Показати весь граф", this, &MainWindow::fitMap);

  // ---------- сигнали ----------
  connect (map_, &MapWidget::mapClicked, this, &MainWindow::onMapClicked);
  connect (map_, &MapWidget::vertexClicked, this,
           &MainWindow::onVertexClicked);
  connect (algorithmBox_, QOverload<int>::of (&QComboBox::currentIndexChanged),
           this, &MainWindow::onAlgorithmChanged);
  connect (buildBtn, &QPushButton::clicked, this, &MainWindow::buildRoute);
  connect (undoBtn, &QPushButton::clicked, this,
           &MainWindow::removeLastWaypoint);
  connect (clearBtn, &QPushButton::clicked, this, &MainWindow::clearRoute);
  connect (saveBtn, &QPushButton::clicked, this, &MainWindow::saveHike);
  connect (hikesPage_, &HikesPage::showRoute, this,
           &MainWindow::showHikeRoute);

  reload ();
}

void
MainWindow::fitMap ()
{
  map_->fitToGraph ();
}

// ---------------------------------------------------------------------------
void
MainWindow::reload ()
{
  graph_
      = repo_.loadGraph (); // navigator_ тримає посилання на ЦЕЙ самий об'єкт
  waypoints_.clear ();
  pendingLink_ = -1;

  map_->setGraph (&graph_);
  map_->setRoute ({});
  lastRoute_ = RouteData{};
  map_->setWaypoints ({});
  refreshWaypointList ();
  resultLabel_->clear ();

  statusBar ()->showMessage (QString ("Вершин: %1").arg (graph_.size ()));
}

void
MainWindow::refreshWaypointList ()
{
  waypointList_->clear ();
  for (std::size_t k = 0; k < waypoints_.size (); ++k)
    waypointList_->addItem (QString ("%1. %2").arg (k + 1).arg (
        QString::fromUtf8 (graph_.getVertex (waypoints_[k]).name.c_str ())));
}

// ---------------------------------------------------------------------------
void
MainWindow::onMapClicked (double lat, double lon)
{
  if (!addRadio_->isChecked ())
    return;

  bool ok = false;
  const QString name = QInputDialog::getText (
      this, "Нова вершина", "Назва:", QLineEdit::Normal, "", &ok);
  if (!ok || name.trimmed ().isEmpty ())
    return;

  const double elevation = QInputDialog::getDouble (
      this, "Нова вершина", "Висота, м:", 1000.0, -100.0, 3000.0, 1, &ok);
  if (!ok)
    return;

  Vertex v{};
  v.name = name.trimmed ().toUtf8 ().toStdString ();
  v.latitude = lat;
  v.longitude = lon;
  v.elevation = elevation;

  if (repo_.addVertex (v) < 0)
    {
      QMessageBox::warning (this, "Помилка", "Не вдалося зберегти вершину.");
      return;
    }
  reload ();
}

void
MainWindow::onVertexClicked (int index)
{
  if (routeRadio_->isChecked ())
    {
      waypoints_.push_back (index);
      refreshWaypointList ();
      map_->setWaypoints (waypoints_);
      return;
    }

  if (deleteRadio_->isChecked ())
    {
      const Vertex &v = graph_.getVertex (index);
      if (QMessageBox::question (
              this, "Видалення",
              QString ("Видалити вершину «%1» разом з її ребрами?")
                  .arg (QString::fromUtf8 (v.name.c_str ())))
          != QMessageBox::Yes)
        return;
      if (!repo_.removeVertex (v.id))
        QMessageBox::warning (this, "Помилка", "Не вдалося видалити вершину.");
      reload ();
      return;
    }

  if (connectRadio_->isChecked ())
    {
      const QString name
          = QString::fromUtf8 (graph_.getVertex (index).name.c_str ());

      if (pendingLink_ < 0)
        {
          pendingLink_ = index;
          statusBar ()->showMessage (
              QString ("Перша вершина: %1. Оберіть другу.").arg (name));
          return;
        }
      if (pendingLink_ == index)
        {
          pendingLink_ = -1;
          statusBar ()->showMessage ("Скасовано.");
          return;
        }

      bool exists = false;
      for (const Edge &e : graph_.checkNeighbours (pendingLink_))
        if (e.to == index)
          exists = true;

      if (exists)
        statusBar ()->showMessage ("Ці вершини вже з'єднані.");
      else if (!linkVertices (pendingLink_, index))
        QMessageBox::warning (this, "Помилка", "Не вдалося зберегти ребро.");

      pendingLink_ = -1;
      reload ();
    }
}

// ---------------------------------------------------------------------------
void
MainWindow::onAlgorithmChanged (int index)
{
  std::unique_ptr<PathFindingStrategy> strategy;
  if (index == 1)
    strategy = std::make_unique<AStarStrategy> ();
  else
    strategy = std::make_unique<DijkstraStrategy> ();
  navigator_.setStrategy (std::move (strategy));
}

void
MainWindow::buildRoute ()
{
  if (waypoints_.size () < 2)
    {
      QMessageBox::information (this, "Маршрут",
                                "Оберіть щонайменше дві точки на карті.");
      return;
    }

  const auto mode = static_cast<PathFindingStrategy::RouteMode> (
      costBox_->currentIndex ());

  try
    {
      const RouteData r = navigator_.routeThrough (waypoints_, mode);
      map_->setRoute (r.vertexIds);
      lastRoute_ = r;

      // Navigator складає edge.distance (метри), тому ділимо на 1000
      const int totalMin
          = static_cast<int> (std::lround (r.estimatedTime * 60.0));
      resultLabel_->setText (
          QString ("Відстань: %1 км\nНабір висоти: %2 м\nСпуск: %3 м\n"
                   "Час: %4 год %5 хв\nВершин на шляху: %6")
              .arg (r.distanceKm / 1000.0, 0, 'f', 1)
              .arg (r.elevationGain, 0, 'f', 0)
              .arg (r.elevationLoss, 0, 'f', 0)
              .arg (totalMin / 60)
              .arg (totalMin % 60)
              .arg (r.vertexIds.size ()));
    }
  catch (const std::exception &ex)
    {
      map_->setRoute ({});
      lastRoute_ = RouteData{};
      resultLabel_->clear ();
      QMessageBox::warning (this, "Маршрут не знайдено",
                            QString::fromUtf8 (ex.what ()));
    }
}

void
MainWindow::clearRoute ()
{
  waypoints_.clear ();
  refreshWaypointList ();
  map_->setWaypoints ({});
  map_->setRoute ({});
  lastRoute_ = RouteData{};
  resultLabel_->clear ();
}

void
MainWindow::removeLastWaypoint ()
{
  if (waypoints_.empty ())
    return;
  waypoints_.pop_back ();
  refreshWaypointList ();
  map_->setWaypoints (waypoints_);
  map_->setRoute ({});
  lastRoute_ = RouteData{};
  resultLabel_->clear ();
}

// ---------------------------------------------------------------------------
// Створює ребро між вершинами так само, як Graph::addEdgeFromVertexs,
// і зберігає його в БД. Зворотне ребро Graph додасть сам при завантаженні.
bool
MainWindow::linkVertices (int i, int j)
{
  const Vertex &a = graph_.getVertex (i);
  const Vertex &b = graph_.getVertex (j);

  const double flat
      = graph_.haversine (a.latitude, b.latitude, a.longitude, b.longitude);
  const double dh = b.elevation - a.elevation;

  Edge e;
  e.to = b.id; // id вершини в БД
  e.distance = std::sqrt (flat * flat + dh * dh);
  e.ascent = dh > 0 ? dh : 0;
  e.descent = dh < 0 ? -dh : 0;
  e.estimatedTime = (flat / 1000.0) / 5.0 + e.ascent / 600.0;

  return repo_.addEdge (a.id, e) > 0;
}

void
MainWindow::autoConnect ()
{
  const int k = 3;                // скільки найближчих сусідів з'єднувати
  const double maxMeters = 20000; // не з'єднувати вершини далі за 20 км

  std::set<std::pair<int, int>> done;
  for (int i = 0; i < graph_.size (); ++i)
    for (const Edge &e : graph_.checkNeighbours (i))
      done.insert ({ std::min (i, e.to), std::max (i, e.to) });

  int created = 0;
  db_.execute ("BEGIN;"); // один commit замість сотень

  for (int i = 0; i < graph_.size (); ++i)
    {
      const Vertex &a = graph_.getVertex (i);
      std::vector<std::pair<double, int>> near;
      for (int j = 0; j < graph_.size (); ++j)
        {
          if (j == i)
            continue;
          const Vertex &b = graph_.getVertex (j);
          near.push_back ({ graph_.haversine (a.latitude, b.latitude,
                                              a.longitude, b.longitude),
                            j });
        }
      std::sort (near.begin (), near.end ());

      for (int n = 0; n < k && n < static_cast<int> (near.size ()); ++n)
        {
          if (near[n].first > maxMeters)
            break;
          const int j = near[n].second;
          const std::pair<int, int> key{ std::min (i, j), std::max (i, j) };
          if (done.count (key))
            continue;
          done.insert (key);
          if (linkVertices (i, j))
            ++created;
        }
    }

  db_.execute ("COMMIT;");
  reload ();
  statusBar ()->showMessage (QString ("Створено ребер: %1").arg (created));
}

void
MainWindow::importSql ()
{
  const QString path = QFileDialog::getOpenFileName (
      this, "SQL-файл з вершинами", QString (), "SQL (*.sql);;Усі файли (*)");
  if (path.isEmpty ())
    return;

  QFile f (path);
  if (!f.open (QIODevice::ReadOnly))
    {
      QMessageBox::warning (this, "Помилка", "Не вдалося відкрити файл.");
      return;
    }

  if (!db_.execute (QString::fromUtf8 (f.readAll ()).toStdString ()))
    {
      db_.execute ("ROLLBACK;"); // якщо файл зупинився посередині транзакції
      QMessageBox::warning (this, "Помилка",
                            "Помилка виконання SQL (деталі в консолі).");
    }

  reload ();
  equipPage_->reload ();
  fitMap ();
}

void
MainWindow::saveHike ()
{
  if (lastRoute_.vertexIds.size () < 2)
    {
      QMessageBox::information (this, "Похід", "Спочатку прокладіть маршрут.");
      return;
    }

  RouteData r = lastRoute_;
  for (int &i : r.vertexIds)
    i = graph_.getVertex (i).id; // індекс у Graph -> id в БД
  r.distanceKm /= 1000.0;        // Navigator рахує в метрах

  equipPage_->reload ();
  hikesPage_->createHike (r);
}

void
MainWindow::showHikeRoute (const std::vector<int> &dbVertexIds)
{
  std::vector<int> idx;
  for (int dbId : dbVertexIds)
    {
      int found = -1;
      for (int i = 0; i < graph_.size (); ++i)
        if (graph_.getVertex (i).id == dbId)
          {
            found = i;
            break;
          }
      if (found < 0)
        {
          QMessageBox::warning (this, "Похід",
                                "Частини маршруту вже немає в графі.");
          return;
        }
      idx.push_back (found);
    }

  waypoints_.clear ();
  refreshWaypointList ();
  map_->setWaypoints ({});
  map_->setRoute (idx);
  resultLabel_->clear ();
  static_cast<QTabWidget *> (centralWidget ())->setCurrentIndex (0);
}
