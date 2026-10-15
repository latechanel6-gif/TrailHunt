#include "Graph.h"
#include <cmath>
#include <stdexcept>
Graph::Graph (bool bidirected) : bidirected_ (bidirected) {}

void
Graph::checkVertex (int v) const
{
  if (v < 0 || v >= this->vertices_.size ())
    throw std::out_of_range ("Invalid vertex id");
}

double
Graph::haversine (double lat1, double lat2, double long1, double long2)
{
  lat1 *= PI / 180.0;
  lat2 *= PI / 180.0;
  long1 *= PI / 180.0;
  long2 *= PI / 180.0;
  double a = std::pow (std::sin ((lat2 - lat1) / 2), 2)
             + std::cos (lat1) * std::cos (lat2)
                   * std::pow (std::sin ((long2 - long1) / 2), 2);
  if (a < 0.0)
    a = 0.0;
  if (a > 1.0)
    a = 1.0;
  const double earth_radius = 6371000.009;
  double distance = 2 * earth_radius * std::asin (std::sqrt (a));

  return distance;
}

int
Graph::addVertex (const std::string &name, double elevation, double latitude,
                  double longitude)
{
  int idx = vertices_.size ();
  this->vertices_.push_back (
      { idx, -1, name, elevation, latitude, longitude });
  this->adjacent_.emplace_back ();

  return static_cast<int> (this->vertices_.size ()) - 1;
}

void
Graph::addEdge (int from, int to, double distance, double ascent,
                double descent, double estimatedTime)
{
  checkVertex (from);
  checkVertex (to);
  if (distance < 0.0 || ascent < 0.0 || descent < 0.0 || estimatedTime)
    this->adjacent_[from].push_back (
        { to, distance, ascent, descent, estimatedTime });
  if (bidirected_)
    {
      this->adjacent_[to].push_back (
          { from, distance, ascent, descent, estimatedTime });
    }
}

void
Graph::addEdgeFromVertexs (const struct Vertex &A, const struct Vertex &B)
{
  double flat = haversine (A.latitude, B.latitude, A.longitude, B.longitude);
  double dh = B.elevation - A.elevation;

  double distance = (std::pow (flat, 2) + std::pow (dh, 2));
  double asc = dh > 0 ? dh : 0;
  double desc = dh < 0 ? -dh : 0;
  double time = ((flat / 1000) / 5) + dh / 600;

  addEdge (A.id, B.id, distance, asc, desc, (time > 0.0 ? time : 0.0));
}

const std::vector<Graph::Edge> &
Graph::checkNeighbours (int v) const
{
  checkVertex (v);
  return this->adjacent_[v];
}

int
Graph::size () const
{
  return static_cast<int> (vertices_.size ());
}

const struct Graph::Vertex &
Graph::Vertex (int v) const
{
  checkVertex (v);
  return this->vertices_[v];
}

bool
Graph::IsBidirected () const
{
  return this->bidirected_;
}
