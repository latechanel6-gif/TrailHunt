#ifndef GRAPHREPOSITORY_H
#define GRAPHREPOSITORY_H

#include "database/db.h"
#include "src/algorithm/Graph.h"
class GraphRepository
{
private:
  Database &database_;

public:
  explicit GraphRepository (Database &database);

  Graph loadGraph () const;

  int addVertex (const Vertex &v);
  bool updateVertex (const Vertex &v);
  bool removeVertex (int id);

  int addEdge (int from, const Edge &e);
  bool updateEdge (int id, const Edge &e);
  bool removeEdge (int id);
};

#endif // GRAPHREPOSITORY_H
