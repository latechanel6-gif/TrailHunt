#ifndef ROUTEDATA_H
#define ROUTEDATA_H
#include <vector>

struct RouteData
{
  std::vector<int> vertexIds;
  double distanceKm;
  double elevationGain;
  double estimatedTime;
};

#endif
