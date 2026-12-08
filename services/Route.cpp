#include "Route.h"
#include <utility>

Route::Route (RouteData data) : data_ (std::move (data)) {}

RouteData
Route::getData () const
{
  return data_;
}

int
Route::getId () const
{
  return this->id_;
}

void
Route::setId (int id)
{
  id_ = id;
}

void
Route::setData (const RouteData &data)
{
  data_ = data;
}

void
Route::setVertexIds (std::vector<int> vertexIds)
{
  data_.vertexIds = std::move (vertexIds);
}

void
Route::setDistanceKm (double distanceKm)
{
  data_.distanceKm = distanceKm;
}

void
Route::setElevationGain (double elevationGain)
{
  data_.elevationGain = elevationGain;
}

void
Route::setEstimatedTime (double estimatedTime)
{
  data_.estimatedTime = estimatedTime;
}
