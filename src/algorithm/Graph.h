#ifndef GRAPH_H
#define GRAPH_H
#include <string>
#include <vector>

const double PI = 3.14159265358979323846;

class Graph
{
private:
  struct Vertex
  {
    int idx;
    int id = -1;
    std::string name;
    double elevation = 2.061;
    double latitude = 48.16;
    double longitude = 24.50;
  };
  struct Edge
  {
    int to = 0;
    double distance = 0.0;
    double ascent = 0.0;
    double descent = 0.0;
    double estimatedTime = 0.0;
  };

  std::vector<Vertex> vertices_;
  std::vector<std::vector<Edge>> adjacent_;
  bool bidirected_ = true;

public:
  Graph () = default;
  Graph (bool bidiracted);

  void checkVertex (int v) const;
  double haversine (double lat1, double lat2, double long1, double long2);
  int addVertex (const std::string &name, double elevation, double latitude,
                 double longitude);
  void addEdge (int from, int to, double distance, double ascent,
                double descent, double estimatedTime);
  void addEdgeFromVertexs (const Vertex &A, const Vertex &B);
  const std::vector<Edge> &checkNeighbours (int v) const;
  int size () const;
  const Vertex &Vertex (int v) const;
  bool IsBidirected () const;
};

#endif // GRAPH_H
