#ifndef ROUTE_H
#define ROUTE_H
#include "src/common/RouteData.h"
#include <vector>

class Route
{
private:
  int id_ = 0;
  RouteData data_ = {};

public:
  Route () = default;
  Route (RouteData data);

  RouteData getData () const;

  int getId () const;
  void setId (int id);

  void setData (const RouteData &data);
  void setVertexIds (std::vector<int> vertexIds);
  void setDistanceKm (double distanceKm);
  void setElevationGain (double elevationGain);
  void setEstimatedTime (double estimatedTime);
};

#endif // ROUTE_H
