#include "MapWidget.h"

#include <QFontMetrics>
#include <QMouseEvent>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QPainter>
#include <QToolButton>
#include <QToolTip>
#include <QWheelEvent>
#include <algorithm>
#include <cmath>

namespace
{
constexpr double kPi = 3.14159265358979323846;
constexpr int kMinZoom = 4;
constexpr int kMaxZoom = 19;

// Web Mercator: координати "плиток" (дробові) <-> широта/довгота
double
lonToTile (double lon, int z)
{
  return (lon + 180.0) / 360.0 * std::pow (2.0, z);
}

double
latToTile (double lat, int z)
{
  double r = lat * kPi / 180.0;
  return (1.0 - std::asinh (std::tan (r)) / kPi) / 2.0 * std::pow (2.0, z);
}

double
tileToLon (double x, int z)
{
  return x / std::pow (2.0, z) * 360.0 - 180.0;
}

double
tileToLat (double y, int z)
{
  double n = kPi - 2.0 * kPi * y / std::pow (2.0, z);
  return 180.0 / kPi * std::atan (std::sinh (n));
}
} // namespace

MapWidget::MapWidget (QWidget *parent) : QWidget (parent)
{
  setMinimumSize (600, 450);
  setMouseTracking (true);

  zoomIn_ = new QToolButton (this);
  zoomIn_->setText ("+");
  zoomOut_ = new QToolButton (this);
  zoomOut_->setText (QString::fromUtf8 ("−"));
  for (QToolButton *b : { zoomIn_, zoomOut_ })
    {
      b->setFixedSize (32, 32);
      b->setAutoRaise (false);
      b->setStyleSheet ("QToolButton { background: white; color: black; "
                        "border: 1px solid #888; font-size: 18px; }"
                        "QToolButton:hover { background: #eee; }");
    }
  connect (zoomIn_, &QToolButton::clicked, this,
           [this] { zoomAt (QPointF (width () / 2.0, height () / 2.0), +1); });
  connect (zoomOut_, &QToolButton::clicked, this,
           [this] { zoomAt (QPointF (width () / 2.0, height () / 2.0), -1); });
  connect (&net_, &QNetworkAccessManager::finished, this,
           &MapWidget::onTileReady);
}

void
MapWidget::setGraph (const Graph *graph)
{
  graph_ = graph;
  update ();
}

void
MapWidget::setWaypoints (const std::vector<int> &waypoints)
{
  waypoints_ = waypoints;
  update ();
}

void
MapWidget::setRoute (const std::vector<int> &route)
{
  route_ = route;
  update ();
}

void
MapWidget::setView (double lat, double lon, int zoom)
{
  centerLat_ = lat;
  centerLon_ = lon;
  zoom_ = std::clamp (zoom, kMinZoom, kMaxZoom);
  update ();
}

void
MapWidget::fitToGraph ()
{
  if (graph_ == nullptr || graph_->size () == 0)
    return;

  double minLa = 90, maxLa = -90, minLo = 180, maxLo = -180;
  for (int i = 0; i < graph_->size (); ++i)
    {
      const Vertex &v = graph_->getVertex (i);
      minLa = std::min (minLa, v.latitude);
      maxLa = std::max (maxLa, v.latitude);
      minLo = std::min (minLo, v.longitude);
      maxLo = std::max (maxLo, v.longitude);
    }

  centerLat_ = (minLa + maxLa) / 2.0;
  centerLon_ = (minLo + maxLo) / 2.0;

  for (int z = 16; z >= kMinZoom; --z)
    {
      zoom_ = z;
      double w = (lonToTile (maxLo, z) - lonToTile (minLo, z)) * kTile;
      double h = (latToTile (minLa, z) - latToTile (maxLa, z)) * kTile;
      if (w < width () - 80 && h < height () - 80)
        break;
    }
  update ();
}

QString
MapWidget::tileKey (int z, int x, int y)
{
  return QString ("%1/%2/%3").arg (z).arg (x).arg (y);
}

QPointF
MapWidget::toScreen (double lat, double lon) const
{
  double tx = lonToTile (lon, zoom_);
  double ty = latToTile (lat, zoom_);
  double cx = lonToTile (centerLon_, zoom_);
  double cy = latToTile (centerLat_, zoom_);
  return QPointF (width () / 2.0 + (tx - cx) * kTile,
                  height () / 2.0 + (ty - cy) * kTile);
}

void
MapWidget::toGeo (const QPointF &p, double &lat, double &lon) const
{
  double cx = lonToTile (centerLon_, zoom_);
  double cy = latToTile (centerLat_, zoom_);
  double tx = cx + (p.x () - width () / 2.0) / kTile;
  double ty = cy + (p.y () - height () / 2.0) / kTile;
  lon = tileToLon (tx, zoom_);
  lat = tileToLat (ty, zoom_);
}

void
MapWidget::setCenterFromTile (double cx, double cy)
{
  const double n = static_cast<double> (1 << zoom_);
  centerLon_ = tileToLon (cx, zoom_);
  centerLat_ = tileToLat (std::clamp (cy, 0.0, n), zoom_);
}

void
MapWidget::requestTile (int z, int x, int y)
{
  const QString key = tileKey (z, x, y);
  if (cache_.contains (key) || pending_.contains (key))
    return;
  pending_.insert (key);

  QNetworkRequest req (
      QUrl (QString ("https://tile.openstreetmap.org/%1/%2/%3.png")
                .arg (z)
                .arg (x)
                .arg (y)));
  // OSM вимагає вказувати User-Agent
  req.setHeader (QNetworkRequest::UserAgentHeader,
                 "TrailHunt/0.1 (student project)");
  req.setAttribute (QNetworkRequest::User, key);
  net_.get (req);
}

void
MapWidget::onTileReady (QNetworkReply *reply)
{
  const QString key
      = reply->request ().attribute (QNetworkRequest::User).toString ();
  pending_.remove (key);

  if (reply->error () == QNetworkReply::NoError)
    {
      QPixmap pix;
      if (pix.loadFromData (reply->readAll ()))
        {
          if (cache_.size () > 500)
            cache_.clear ();
          cache_.insert (key, pix);
          update ();
        }
    }
  reply->deleteLater ();
}

void
MapWidget::paintEvent (QPaintEvent *)
{
  QPainter p (this);
  p.setRenderHint (QPainter::Antialiasing);
  p.fillRect (rect (), QColor (220, 220, 220));

  // ---- плитки ----
  const int n = 1 << zoom_;
  const double cx = lonToTile (centerLon_, zoom_);
  const double cy = latToTile (centerLat_, zoom_);
  const int x0 = static_cast<int> (std::floor (cx - width () / 2.0 / kTile));
  const int x1 = static_cast<int> (std::floor (cx + width () / 2.0 / kTile));
  const int y0 = static_cast<int> (std::floor (cy - height () / 2.0 / kTile));
  const int y1 = static_cast<int> (std::floor (cy + height () / 2.0 / kTile));

  for (int ty = y0; ty <= y1; ++ty)
    {
      if (ty < 0 || ty >= n)
        continue;
      for (int tx = x0; tx <= x1; ++tx)
        {
          const int wx = ((tx % n) + n) % n;
          const QPointF topLeft (width () / 2.0 + (tx - cx) * kTile,
                                 height () / 2.0 + (ty - cy) * kTile);
          auto it = cache_.constFind (tileKey (zoom_, wx, ty));
          if (it != cache_.constEnd ())
            p.drawPixmap (topLeft, *it);
          else
            requestTile (zoom_, wx, ty);
        }
    }

  // ---- граф ----
  if (graph_ != nullptr)
    {
      const int count = graph_->size ();
      std::vector<QPointF> pts (count);
      for (int i = 0; i < count; ++i)
        {
          const Vertex &v = graph_->getVertex (i);
          pts[i] = toScreen (v.latitude, v.longitude);
        }
      auto valid = [count] (int i) { return i >= 0 && i < count; };

      // ребра
      p.setPen (QPen (QColor (80, 80, 80, 150), 1.5));
      for (int i = 0; i < count; ++i)
        for (const Edge &e : graph_->checkNeighbours (i))
          if (valid (e.to) && (!graph_->IsBidirected () || e.to > i))
            p.drawLine (pts[i], pts[e.to]);

      // маршрут
      if (route_.size () > 1)
        {
          p.setPen (QPen (QColor (30, 110, 230), 5, Qt::SolidLine,
                          Qt::RoundCap, Qt::RoundJoin));
          for (std::size_t k = 0; k + 1 < route_.size (); ++k)
            if (valid (route_[k]) && valid (route_[k + 1]))
              p.drawLine (pts[route_[k]], pts[route_[k + 1]]);
        }

      // вершини
      p.setPen (QPen (Qt::white, 1.0));
      p.setBrush (Qt::black);
      for (int i = 0; i < count; ++i)
        p.drawEllipse (pts[i], 4.0, 4.0);

      // обрані точки маршруту з номерами
      for (std::size_t k = 0; k < waypoints_.size (); ++k)
        {
          if (!valid (waypoints_[k]))
            continue;
          const QPointF c = pts[waypoints_[k]];
          p.setPen (QPen (Qt::white, 2));
          p.setBrush (QColor (240, 140, 0));
          p.drawEllipse (c, 10.0, 10.0);
          p.setPen (Qt::white);
          p.drawText (QRectF (c.x () - 10, c.y () - 10, 20, 20),
                      Qt::AlignCenter, QString::number (k + 1));
        }
    }

  // ---- атрибуція (вимога ліцензії OSM) ----
  const QString credit = QString::fromUtf8 ("© OpenStreetMap contributors");
  QRect r
      = QFontMetrics (p.font ()).boundingRect (credit).adjusted (-4, -2, 4, 2);
  r.moveBottomRight (rect ().bottomRight () - QPoint (2, 2));
  p.fillRect (r, QColor (255, 255, 255, 210));
  p.setPen (Qt::black);
  p.drawText (r, Qt::AlignCenter, credit);
}

void
MapWidget::mousePressEvent (QMouseEvent *event)
{
  if (event->button () != Qt::LeftButton)
    return;
  dragging_ = true;
  moved_ = false;
  pressPos_ = lastPos_ = event->position ();
}

void
MapWidget::mouseMoveEvent (QMouseEvent *event)
{
  const QPointF pos = event->position ();

  if (!dragging_)
    {
      if (graph_ != nullptr)
        for (int i = 0; i < graph_->size (); ++i)
          {
            const Vertex &v = graph_->getVertex (i);
            const QPointF s = toScreen (v.latitude, v.longitude);
            if (std::hypot (s.x () - pos.x (), s.y () - pos.y ()) < 8.0)
              {
                QToolTip::showText (
                    event->globalPosition ().toPoint (),
                    QString ("%1\n%2 м")
                        .arg (QString::fromUtf8 (v.name.c_str ()))
                        .arg (v.elevation, 0, 'f', 0),
                    this);
                return;
              }
          }
      QToolTip::hideText ();
      return;
    }

  const QPointF d = pos - lastPos_;
  lastPos_ = pos;

  if ((pos - pressPos_).manhattanLength () > 4)
    moved_ = true;
  if (!moved_)
    return;

  setCenterFromTile (lonToTile (centerLon_, zoom_) - d.x () / kTile,
                     latToTile (centerLat_, zoom_) - d.y () / kTile);
  update ();
}

void
MapWidget::mouseReleaseEvent (QMouseEvent *event)
{
  if (event->button () != Qt::LeftButton)
    return;

  const bool wasClick = dragging_ && !moved_;
  dragging_ = false;
  if (!wasClick)
    return;

  const QPointF pos = event->position ();

  int best = -1;
  double bestDist = 12.0; // радіус "влучання" у пікселях
  if (graph_ != nullptr)
    for (int i = 0; i < graph_->size (); ++i)
      {
        const Vertex &v = graph_->getVertex (i);
        const QPointF s = toScreen (v.latitude, v.longitude);
        const double d = std::hypot (s.x () - pos.x (), s.y () - pos.y ());
        if (d < bestDist)
          {
            bestDist = d;
            best = i;
          }
      }

  if (best >= 0)
    emit vertexClicked (best);
  else
    {
      double lat, lon;
      toGeo (pos, lat, lon);
      emit mapClicked (lat, lon);
    }
}

void
MapWidget::zoomAt (const QPointF &pos, int dz)
{
  const int z = std::clamp (zoom_ + dz, kMinZoom, kMaxZoom);
  if (z == zoom_)
    return;

  double lat, lon;
  toGeo (pos, lat, lon); // точка під pos має лишитись на місці
  zoom_ = z;

  setCenterFromTile (
      lonToTile (lon, zoom_) - (pos.x () - width () / 2.0) / kTile,
      latToTile (lat, zoom_) - (pos.y () - height () / 2.0) / kTile);
  update ();
}

void
MapWidget::wheelEvent (QWheelEvent *event)
{
  // колесо миші дає angleDelta, частина тачпадів лише pixelDelta
  int dy = event->angleDelta ().y ();
  if (dy == 0)
    dy = event->pixelDelta ().y ();
  if (dy == 0)
    return;

  wheelAcc_ += dy;
  const int steps = wheelAcc_ / 120;
  if (steps == 0)
    return;
  wheelAcc_ -= steps * 120;

  zoomAt (event->position (), steps > 0 ? 1 : -1);
}

void
MapWidget::resizeEvent (QResizeEvent *)
{
  zoomIn_->move (width () - 42, 10);
  zoomOut_->move (width () - 42, 46);
}
