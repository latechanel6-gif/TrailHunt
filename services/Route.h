#ifndef ROUTE_H
#define ROUTE_H
#include "src/common/RouteData.h"
class Route
{
private:
  int id_;
  RouteData data_;

public:
  Route (RouteData data);
  RouteData getData () const;
};

#endif // ROUTE_H
