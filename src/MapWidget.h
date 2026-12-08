#ifndef MAPWIDGET_H
#define MAPWIDGET_H

#include "src/algorithm/Graph.h"
#include <QHash>
#include <QNetworkAccessManager>
#include <QPixmap>
#include <QSet>
#include <QString>
#include <QWidget>
#include <vector>

class QNetworkReply;
class QResizeEvent;
class QToolButton;

// Проста карта: плитки OpenStreetMap + вершини/ребра графа + маршрут.
// Перетягування мишею, колесо для масштабу, клік по карті / вершині.
class MapWidget : public QWidget
{
  Q_OBJECT

public:
  explicit MapWidget (QWidget *parent = nullptr);

  void setGraph (const Graph *graph);
  void setWaypoints (const std::vector<int> &waypoints); // індекси в Graph
  void setRoute (const std::vector<int> &route);         // індекси в Graph
  void setView (double lat, double lon, int zoom);
  void fitToGraph ();

signals:
  void mapClicked (double lat, double lon);
  void vertexClicked (int index);

protected:
  void paintEvent (QPaintEvent *event) override;
  void mousePressEvent (QMouseEvent *event) override;
  void mouseMoveEvent (QMouseEvent *event) override;
  void mouseReleaseEvent (QMouseEvent *event) override;
  void wheelEvent (QWheelEvent *event) override;
  void resizeEvent (QResizeEvent *event) override;

private slots:
  void onTileReady (QNetworkReply *reply);

private:
  static constexpr int kTile = 256;

  QPointF toScreen (double lat, double lon) const;
  void toGeo (const QPointF &p, double &lat, double &lon) const;
  void setCenterFromTile (double cx, double cy);
  void requestTile (int z, int x, int y);
  void zoomAt (const QPointF &pos, int dz); // точка під pos лишається на місці
  static QString tileKey (int z, int x, int y);

  const Graph *graph_ = nullptr;
  std::vector<int> waypoints_;
  std::vector<int> route_;

  double centerLat_ = 48.16;
  double centerLon_ = 24.50;
  int zoom_ = 10;

  QNetworkAccessManager net_;
  QHash<QString, QPixmap> cache_;
  QSet<QString> pending_;

  bool dragging_ = false;
  bool moved_ = false;
  QPointF pressPos_;
  QPointF lastPos_;

  QToolButton *zoomIn_ = nullptr;
  QToolButton *zoomOut_ = nullptr;
  int wheelAcc_ = 0;
};

#endif // MAPWIDGET_H
