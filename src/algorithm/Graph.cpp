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
Graph::haversine (double lat1, double lat2, double long1, double long2) const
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

const Vertex &
Graph::addVertex (const std::string &name, double elevation, double latitude,
                  double longitude)
{
  int idx = static_cast<int> (vertices_.size ());
  this->vertices_.push_back (
      { idx, -1, name, elevation, latitude, longitude });
  this->adjacent_.emplace_back ();

  return vertices_[idx];
}

void
Graph::addEdge (int from, int to, double distance, double ascent,
                double descent, double estimatedTime)
{
  checkVertex (from);
  checkVertex (to);
  if (distance < 0.0 || ascent < 0.0 || descent < 0.0 || estimatedTime < 0.0)
    {
      throw std::invalid_argument ("Edge values cannot be negative");
    }
  this->adjacent_[from].push_back (
      { to, distance, ascent, descent, estimatedTime });
  if (bidirected_)
    {
      double reverseTime = ((distance / 1000.0) / 5.0) + (descent / 600.0);
      this->adjacent_[to].push_back (
          { from, distance, descent, ascent, reverseTime });
    }
}

void
Graph::addEdgeFromVertexs (const struct Vertex &A, const struct Vertex &B)
{
  double flat = haversine (A.latitude, B.latitude, A.longitude, B.longitude);
  double dh = B.elevation - A.elevation;

  double distance = std::sqrt (std::pow (flat, 2) + std::pow (dh, 2));
  double asc = dh > 0 ? dh : 0;
  double desc = dh < 0 ? -dh : 0;
  double timeAB = ((flat / 1000.0) / 5.0) + (asc / 600.0);

  addEdge (A.idx, B.idx, distance, asc, desc, timeAB);
}

const std::vector<Edge> &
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

const struct Vertex &
Graph::getVertex (int v) const
{
  checkVertex (v);
  return this->vertices_[v];
}

void
Graph::setVertexId (int v, int dbId)
{
  checkVertex (v);
  vertices_[v].id = dbId;
}

const Edge &
Graph::getEdge (int from, int to) const
{
  checkVertex (from);
  checkVertex (to);

  for (const Edge &e : adjacent_[from])
    {
      if (e.to == to)
        return e;
    }

  throw std::runtime_error ("Edge not found");
}

bool
Graph::IsBidirected () const
{
  return this->bidirected_;
}
