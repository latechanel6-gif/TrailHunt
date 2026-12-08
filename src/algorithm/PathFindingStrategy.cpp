#include "PathFindingStrategy.h"
#include <algorithm>

#include <cmath>
#include <limits>
#include <queue>
#include <src/common/Edge.h>
#include <stdexcept>

double
PathFindingStrategy::edgeWeight (const Edge &e, RouteMode mode) const
{
  switch (mode)
    {
    case RouteMode::Distance:
      return e.distance;
    case RouteMode::Time:
      return e.estimatedTime;
    case RouteMode::Balanced:
      double balance_weight = e.distance + 8.33 * e.ascent;
      return balance_weight;
    }
  return e.distance;
}

// DIJKSTRA
std::vector<int>
DijkstraStrategy::findPath (const Graph &g, std::vector<int> waypoints,
                            RouteMode mode) const
{

  const double INF = std::numeric_limits<double>::infinity ();
  std::vector<int> path;

  for (std::size_t i = 0; i + 1 < waypoints.size (); ++i)
    {
      std::vector<int> parent (g.size (), -1);
      std::vector<double> weight (g.size (), INF);

      using QItem = std::pair<double, int>;

      std::priority_queue<QItem, std::vector<QItem>, std::greater<QItem>> heap;
      weight[waypoints[i]] = 0.0;
      heap.push ({ 0.0, waypoints[i] });

      while (!heap.empty ())
        {
          auto [d, v] = heap.top ();
          heap.pop ();

          if (d > weight[v])
            continue;

          if (v == waypoints[i + 1])
            break;

          for (const Edge &e : g.checkNeighbours (v))
            {
              double w = edgeWeight (e, mode);
              double nd = d + w;
              if (nd < weight[e.to])
                {
                  weight[e.to] = nd;
                  parent[e.to] = v;
                  heap.push ({ nd, e.to });
                }
            }
        }

      if (weight[waypoints[i + 1]] == INF)
        throw std::out_of_range ("No connection with this Vertex.");

      std::vector<int> segment;
      for (int v = waypoints[i + 1]; v != -1; v = parent[v])
        segment.push_back (v);
      std::reverse (segment.begin (), segment.end ());

      if (path.empty ())
        path = segment;
      else
        path.insert (path.end (), segment.begin () + 1, segment.end ());
    }

  return path;
}
// A*

double
AStarStrategy::heuristik (const Graph &g, int start, int target,
                          RouteMode mode) const
{
  switch (mode)
    {
    case RouteMode::Distance:
      {
        const Vertex &a = g.getVertex (start);
        const Vertex &b = g.getVertex (target);
        double dh = b.elevation - a.elevation;

        double hz
            = g.haversine (a.latitude, b.latitude, a.longitude, b.longitude);
        return std::sqrt (hz * hz + dh * dh);
      }
    case RouteMode::Time:
      return 0.0;
    case RouteMode::Balanced:

      return 0.0;
    }
  return 0.0;
}

std::vector<int>
AStarStrategy::findPath (const Graph &g, std::vector<int> waypoints,
                         RouteMode mode) const
{
  const double INF = std::numeric_limits<double>::infinity ();
  std::vector<int> path;

  for (std::size_t i = 0; i + 1 < waypoints.size (); ++i)
    {
      std::vector<int> parent (g.size (), -1);
      std::vector<double> weight (g.size (), INF);

      using QItem = std::pair<double, int>;

      std::priority_queue<QItem, std::vector<QItem>, std::greater<QItem>> heap;
      weight[waypoints[i]] = 0.0;
      heap.push ({ heuristik (g, waypoints[i], waypoints[i + 1], mode),
                   waypoints[i] });

      while (!heap.empty ())
        {
          auto [f, v] = heap.top ();
          heap.pop ();
          const double d = weight[v]; // g(v), без евристики

          if (f > d + heuristik (g, v, waypoints[i + 1], mode))
            continue;

          if (v == waypoints[i + 1])
            break;

          for (const Edge &e : g.checkNeighbours (v))
            {
              double w = edgeWeight (e, mode);
              double nd = d + w;
              if (nd < weight[e.to])
                {
                  weight[e.to] = nd;
                  parent[e.to] = v;
                  heap.push (
                      { nd + heuristik (g, e.to, waypoints[i + 1], mode),
                        e.to });
                }
            }
        }

      if (weight[waypoints[i + 1]] == INF)
        throw std::out_of_range ("No connection with this Vertex.");

      std::vector<int> segment;
      for (int v = waypoints[i + 1]; v != -1; v = parent[v])
        segment.push_back (v);
      std::reverse (segment.begin (), segment.end ());

      if (path.empty ())
        path = segment;
      else
        path.insert (path.end (), segment.begin () + 1, segment.end ());
    }

  return path;
}
