#ifndef ROUTEREPOSITORY_H
#define ROUTEREPOSITORY_H
#include "IRepository.h"
#include "database/db.h"
#include "services/Route.h"
#include <optional>
#include <vector>

struct RouteUpdate
{
  std::optional<std::vector<int>> vertexIds;
  std::optional<double> distanceKm;
  std::optional<double> elevationGain;
  std::optional<double> estimatedTime;
};

class RouteRepository : public IRepository<Route>
{
private:
  Database &database_;
  bool insertVertexIds (int routeId, const std::vector<int> &ids);
  bool deleteVertexIds (int routeId);

public:
  explicit RouteRepository (Database &database);

  std::vector<Route> getAll () const override;
  Route getById (int id) const override;
  int add (const Route &item) override;
  bool update (int id, const RouteUpdate &changes);
  bool remove (int id) override;
  std::vector<int> getVertexIds (int routeId) const;
};

#endif // ROUTEREPOSITORY_H
