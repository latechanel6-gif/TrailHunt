#ifndef GRAPH_H
#define GRAPH_H
#include "src/common/Edge.h"
#include "src/common/Vertex.h"
#include <string>
#include <vector>
const double PI = 3.14159265358979323846;

class Graph
{
private:
  std::vector<Vertex> vertices_;
  std::vector<std::vector<Edge>> adjacent_;
  bool bidirected_ = true;

public:
  Graph () = default;
  Graph (bool bidiracted);

  void checkVertex (int v) const;
  double haversine (double lat1, double lat2, double long1,
                    double long2) const;
  const Vertex &addVertex (const std::string &name, double elevation,
                           double latitude, double longitude);
  void addEdge (int from, int to, double distance, double ascent,
                double descent, double estimatedTime);
  void addEdgeFromVertexs (const Vertex &A, const Vertex &B);
  const std::vector<Edge> &checkNeighbours (int v) const;
  int size () const;
  const Vertex &getVertex (int v) const;
  void setVertexId (int v, int dbId); // id вершини в БД
  const Edge &getEdge (int from, int to) const;
  bool IsBidirected () const;
};

#endif // GRAPH_H
