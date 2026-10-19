#include "algorithm/Graph.h"
#include "algorithm/Navigator.h"
#include "algorithm/PathFindingStrategy.h"
#include <QApplication>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <vector>

void
saveRouteHoverlaPetros (const std::string &file = "route.txt")
{
  std::ofstream out (file);
  out << std::setprecision (8);
  out << 48.16021 << "," << 24.49994 << "\n"; // Hoverla
  out << 48.17201 << "," << 24.42147 << "\n"; // Petros
}

#include "ui/pugixml.hpp"
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <string>
#include <unordered_map>
#include <vector>

// Читає map.osm і заповнює граф. Повертає всі створені вершини (для пошуку
// найближчої).
static std::vector<Vertex>
loadOsmIntoGraph (Graph &g, const std::string &file)
{
  std::vector<Vertex> created;

  pugi::xml_document doc;
  if (!doc.load_file (file.c_str ()))
    {
      std::cout << "Не вдалося прочитати " << file << "\n";
      return created;
    }
  pugi::xml_node root = doc.child ("osm");

  struct Pt
  {
    double lat, lon;
  };
  std::unordered_map<long long, Pt> raw;
  for (auto n : root.children ("node"))
    raw[n.attribute ("id").as_llong ()] = { n.attribute ("lat").as_double (),
                                            n.attribute ("lon").as_double () };

  std::unordered_map<long long, Vertex> verts; // OSM id -> твоя вершина
  auto getVertex = [&] (long long osmId) -> Vertex
    {
      auto it = verts.find (osmId);
      if (it != verts.end ())
        return it->second;
      // висоти в OSM немає, тому 0.0
      Vertex v = g.addVertex (std::to_string (osmId), 0.0, raw[osmId].lat,
                              raw[osmId].lon);
      verts[osmId] = v;
      created.push_back (v);
      return v;
    };

  for (auto w : root.children ("way"))
    {
      bool isRoad = false;
      for (auto t : w.children ("tag"))
        if (std::string (t.attribute ("k").value ()) == "highway")
          isRoad = true;
      if (!isRoad)
        continue;

      long long prev = 0;
      bool has = false;
      for (auto nd : w.children ("nd"))
        {
          long long id = nd.attribute ("ref").as_llong ();
          if (!raw.count (id))
            {
              has = false;
              continue;
            }
          if (has)
            g.addEdgeFromVertexs (getVertex (prev), getVertex (id));
          prev = id;
          has = true;
        }
    }
  return created;
}

// Найближча вершина до координат
static Vertex
nearestVertex (const std::vector<Vertex> &all, double lat, double lon,
               double *distOut = nullptr)
{
  Graph g;
  Vertex best = all.front ();
  double bestD = std::numeric_limits<double>::max ();
  for (const auto &v : all)
    {
      double d = g.haversine (lat, v.latitude, lon, v.longitude);
      if (d < bestD)
        {
          bestD = d;
          best = v;
        }
    }
  if (distOut)
    *distOut = bestD;
  return best;
}
int
main (int argc, char *argv[])
{
  Graph g;
  QApplication a (argc, argv);
  Navigator nv (g, std::make_unique<DijkstraStrategy> ());
  auto all
      = loadOsmIntoGraph (g, "/home/volodia/Cursova_oop/APP/src/ui/map.osm");
  if (all.empty ())
    return 1;
  std::cout << "Вершин: " << all.size () << "\n";

  double d1, d2;
  Vertex start = nearestVertex (all, 48.16021, 24.49994, &d1); // Говерла
  Vertex Petrosul
      = g.addVertex ("Petrosul", 1848.0, 48.18102, 24.41902); // second
  Vertex goal = nearestVertex (all, 48.17201, 24.42147, &d2); // Петрос
  std::cout << "Говерла -> вузол на " << d1 << " м, Петрос -> на " << d2
            << " м\n";

  std::vector<int> way = { start.idx, goal.idx };

  std::vector<int> pathIdx
      = nv.routeThrough (way, PathFindingStrategy::RouteMode::Balanced)
            .vertexIds; /* твій dijkstra(start.idx, goal.idx) */
  ;

  // idx -> координати
  std::unordered_map<int, Vertex> byIdx;
  for (const auto &v : all)
    byIdx[v.idx] = v;

  std::ofstream out ("route.txt");
  out << std::setprecision (8);
  for (int i : pathIdx)
    out << byIdx[i].latitude << "," << byIdx[i].longitude << "\n";
  std::cout << "Збережено route.txt, точок: " << pathIdx.size () << "\n";
  return 0;
}
