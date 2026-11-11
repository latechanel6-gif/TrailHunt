#ifndef NAVIGATOR_H
#define NAVIGATOR_H
#include "Graph.h"
#include "src/algorithm/PathFindingStrategy.h"
#include "src/common/RouteData.h"
#include <memory>

class Navigator
{
  const Graph &graph_;
  std::unique_ptr<PathFindingStrategy> strategy_;

public:
  Navigator (const Graph &graph,
             std::unique_ptr<PathFindingStrategy> strategy);
  void setStrategy (std::unique_ptr<PathFindingStrategy> strategy);
  RouteData routeThrough (std::vector<int> &waypoints,
                          PathFindingStrategy::RouteMode mode);
};

#endif
