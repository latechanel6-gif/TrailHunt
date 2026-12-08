#include "Navigator.h"
#include <src/common/Edge.h>
#include <stdexcept>
Navigator::Navigator (const Graph &graph,
                      std::unique_ptr<PathFindingStrategy> strategy)
    : graph_ (graph), strategy_ (std::move (strategy))
{
}

void
Navigator::setStrategy (std::unique_ptr<PathFindingStrategy> strategy)
{
  this->strategy_ = std::move (strategy);
}

RouteData
Navigator::routeThrough (std::vector<int> &waypoints,
                         PathFindingStrategy::RouteMode mode)
{
  if (waypoints.size () < 2)
    throw std::invalid_argument ("At least two waypoints are required.");

  for (int v : waypoints)
    graph_.checkVertex (v);

  std::vector<int> vertexIds
      = this->strategy_->findPath (graph_, waypoints, mode);

  double distanceKm = 0.0;
  double elevationGain = 0.0;
  double estimatedTime = 0.0;
  double elevationLoss = 0.0;

  for (std::size_t i = 0; i + 1 < vertexIds.size (); ++i)
    {
      Edge edge = this->graph_.getEdge (vertexIds[i], vertexIds[i + 1]);
      distanceKm += edge.distance;
      elevationGain += edge.ascent;
      elevationLoss += edge.descent;
      estimatedTime += edge.estimatedTime;
    }
  return { vertexIds, distanceKm, elevationGain, estimatedTime,
           elevationLoss };
}
