#ifndef PATHFINDINGSTRATEGY_H
#define PATHFINDINGSTRATEGY_H
#include "algorithm/Graph.h"
#include <vector>

class PathFindingStrategy
{
public:
  enum class RouteMode
  {
    Distance,
    Time,
    Balanced
  };
  double edgeWeight (const Edge &e, RouteMode mode) const;

  virtual std::vector<int>
  findPath (const Graph &g, std::vector<int> waypoints, RouteMode mode) const
      = 0;
  ~PathFindingStrategy () = default;
};

class DijkstraStrategy : public PathFindingStrategy
{
public:
  std::vector<int> findPath (const Graph &g, std::vector<int> waypoints,
                             RouteMode mode) const override;
};

class AStarStrategy : public PathFindingStrategy
{
private:
  double heuristik (const Graph &graph, int start, int target);

public:
  std::vector<int> findPath (const Graph &g, std::vector<int> waypoints,
                             RouteMode mode) const override;
};

#endif
