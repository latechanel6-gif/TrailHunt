#include "Route.h"

Route::Route (RouteData data) : data_ (data) {}

RouteData
Route::getData () const
{
  return this->data_;
}
