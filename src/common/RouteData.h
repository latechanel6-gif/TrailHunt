#ifndef ROUTEDATA_H
#define ROUTEDATA_H
#include <vector>

struct RouteData
{
  std::vector<int> vertexIds;
  double distanceKm = 0.0;
  double elevationGain = 0.0;
  double estimatedTime = 0.0;
  double elevationLoss = 0.0; // сумарний спуск, м (не зберігається в БД)
};

#endif
