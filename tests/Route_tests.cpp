// Граф, розрахунок характеристик маршруту, A* проти Дейкстри, некоректні дані.
#include "src/algorithm/Graph.h"
#include "src/algorithm/Navigator.h"
#include "src/algorithm/PathFindingStrategy.h"
#include <cmath>
#include <gtest/gtest.h>
#include <memory>
#include <stdexcept>

using Mode = PathFindingStrategy::RouteMode;

// ---------------------------------------------------------------------------
// Характеристики маршруту
// ---------------------------------------------------------------------------
class RouteStatsTest : public ::testing::Test
{
protected:
  Graph g;
  int A = 0, B = 0, C = 0;

  void
  SetUp () override
  {
    A = g.addVertex ("A", 1000.0, 48.000, 24.000).idx;
    B = g.addVertex ("B", 1100.0, 48.001, 24.000).idx;
    C = g.addVertex ("C", 1050.0, 48.002, 24.000).idx;
    g.addEdge (A, B, 1000.0, 100.0, 0.0, 0.5); // підйом 100
    g.addEdge (B, C, 500.0, 0.0, 50.0, 0.1);   // спуск 50
  }
};

TEST_F (RouteStatsTest, SumsDistanceAscentDescentAndTime)
{
  Navigator nv (g, std::make_unique<DijkstraStrategy> ());
  std::vector<int> way = { A, C };
  RouteData r = nv.routeThrough (way, Mode::Distance);

  EXPECT_EQ (r.vertexIds, (std::vector<int>{ A, B, C }));
  EXPECT_NEAR (r.distanceKm, 1500.0, 1e-9); // Navigator сумує метри
  EXPECT_NEAR (r.elevationGain, 100.0, 1e-9);
  EXPECT_NEAR (r.elevationLoss, 50.0, 1e-9);
  EXPECT_NEAR (r.estimatedTime, 0.6, 1e-9);
}

TEST_F (RouteStatsTest, ReverseRouteSwapsAscentAndDescent)
{
  Navigator nv (g, std::make_unique<DijkstraStrategy> ());
  std::vector<int> way = { C, A };
  RouteData r = nv.routeThrough (way, Mode::Distance);

  EXPECT_EQ (r.vertexIds, (std::vector<int>{ C, B, A }));
  EXPECT_NEAR (r.distanceKm, 1500.0, 1e-9);
  EXPECT_NEAR (r.elevationGain, 50.0, 1e-9);
  EXPECT_NEAR (r.elevationLoss, 100.0, 1e-9);
}

TEST_F (RouteStatsTest, WaypointsAreVisitedInUserOrder)
{
  Navigator nv (g, std::make_unique<DijkstraStrategy> ());
  std::vector<int> way = { A, C, B }; // порядок задає користувач
  RouteData r = nv.routeThrough (way, Mode::Distance);

  // A->C (через B), потім C->B
  EXPECT_EQ (r.vertexIds, (std::vector<int>{ A, B, C, B }));
}

TEST_F (RouteStatsTest, StartEqualsGoalHasZeroStats)
{
  Navigator nv (g, std::make_unique<DijkstraStrategy> ());
  std::vector<int> way = { B, B };
  RouteData r = nv.routeThrough (way, Mode::Distance);

  EXPECT_EQ (r.vertexIds, (std::vector<int>{ B }));
  EXPECT_NEAR (r.distanceKm, 0.0, 1e-9);
  EXPECT_NEAR (r.elevationGain, 0.0, 1e-9);
  EXPECT_NEAR (r.elevationLoss, 0.0, 1e-9);
}

// ---------------------------------------------------------------------------
// Недосяжні точки (обидва алгоритми)
// ---------------------------------------------------------------------------
TEST (UnreachableTest, BothAlgorithmsThrowOutOfRange)
{
  Graph g;
  int A = g.addVertex ("A", 0.0, 48.00, 24.00).idx;
  int B = g.addVertex ("B", 0.0, 48.01, 24.00).idx;
  int C = g.addVertex ("C", 0.0, 48.02, 24.00).idx; // ізольована
  g.addEdge (A, B, 1.0, 0.0, 0.0, 1.0);

  std::vector<int> way = { A, C };
  Navigator dj (g, std::make_unique<DijkstraStrategy> ());
  Navigator as (g, std::make_unique<AStarStrategy> ());
  EXPECT_THROW (dj.routeThrough (way, Mode::Distance), std::out_of_range);
  EXPECT_THROW (as.routeThrough (way, Mode::Distance), std::out_of_range);
}

// ---------------------------------------------------------------------------
// A* і Дейкстра повинні давати однакову вартість шляху
// ---------------------------------------------------------------------------
static double
cost (const RouteData &r, Mode mode)
{
  switch (mode)
    {
    case Mode::Distance:
      return r.distanceKm;
    case Mode::Time:
      return r.estimatedTime;
    case Mode::Balanced:
      return r.distanceKm + 8.33 * r.elevationGain;
    }
  return 0.0;
}

TEST (AStarVsDijkstraTest, SameCostOnGridInAllModes)
{
  Graph g;
  const int N = 5;
  for (int r = 0; r < N; ++r)
    for (int c = 0; c < N; ++c)
      g.addVertex ("v", 1000.0 + 37.0 * ((r * N + c) % 7), 48.0 + 0.002 * r,
                   24.0 + 0.002 * c);

  auto at = [N] (int r, int c) { return r * N + c; };
  for (int r = 0; r < N; ++r)
    for (int c = 0; c < N; ++c)
      {
        if (c + 1 < N)
          g.addEdgeFromVertexs (g.getVertex (at (r, c)),
                                g.getVertex (at (r, c + 1)));
        if (r + 1 < N)
          g.addEdgeFromVertexs (g.getVertex (at (r, c)),
                                g.getVertex (at (r + 1, c)));
      }

  Navigator dj (g, std::make_unique<DijkstraStrategy> ());
  Navigator as (g, std::make_unique<AStarStrategy> ());

  const std::vector<std::pair<int, int>> pairs
      = { { 0, 24 }, { 4, 20 }, { 12, 3 }, { 7, 17 }, { 24, 0 } };
  for (Mode mode : { Mode::Distance, Mode::Time, Mode::Balanced })
    for (auto [from, to] : pairs)
      {
        std::vector<int> way = { from, to };
        const RouteData a = dj.routeThrough (way, mode);
        const RouteData b = as.routeThrough (way, mode);
        EXPECT_NEAR (cost (a, mode), cost (b, mode), 1e-6);
      }
}

// ---------------------------------------------------------------------------
// Граф: базові властивості
// ---------------------------------------------------------------------------
TEST (GraphTest, VerticesGetSequentialIndexes)
{
  Graph g;
  EXPECT_EQ (g.addVertex ("A", 0, 48.0, 24.0).idx, 0);
  EXPECT_EQ (g.addVertex ("B", 0, 48.1, 24.0).idx, 1);
  EXPECT_EQ (g.size (), 2);
}

TEST (GraphTest, BidirectedAddsReverseEdgeWithSwappedAscent)
{
  Graph g (true);
  int A = g.addVertex ("A", 0, 48.0, 24.0).idx;
  int B = g.addVertex ("B", 0, 48.1, 24.0).idx;
  g.addEdge (A, B, 1000.0, 120.0, 0.0, 0.5);

  const Edge &back = g.getEdge (B, A);
  EXPECT_NEAR (back.distance, 1000.0, 1e-9);
  EXPECT_NEAR (back.ascent, 0.0, 1e-9);
  EXPECT_NEAR (back.descent, 120.0, 1e-9);
}

TEST (GraphTest, DirectedGraphHasNoReverseEdge)
{
  Graph g (false);
  int A = g.addVertex ("A", 0, 48.0, 24.0).idx;
  int B = g.addVertex ("B", 0, 48.1, 24.0).idx;
  g.addEdge (A, B, 1.0, 0.0, 0.0, 1.0);

  EXPECT_EQ (g.checkNeighbours (A).size (), 1u);
  EXPECT_TRUE (g.checkNeighbours (B).empty ());
}

TEST (GraphTest, HaversineKnownDistances)
{
  Graph g;
  EXPECT_NEAR (g.haversine (48.0, 48.0, 24.0, 24.0), 0.0, 1e-6);
  // 0.01° довготи на широті 48° ≈ 744 м
  EXPECT_NEAR (g.haversine (48.0, 48.0, 24.0, 24.01), 744.0, 3.0);
  // 0.01° широти ≈ 1112 м
  EXPECT_NEAR (g.haversine (48.0, 48.01, 24.0, 24.0), 1112.0, 3.0);
}

TEST (GraphTest, AddEdgeFromVertexsComputesAscentAndTime)
{
  Graph g;
  int A = g.addVertex ("A", 1000.0, 48.000, 24.0).idx;
  int B = g.addVertex ("B", 1300.0, 48.010, 24.0).idx;
  g.addEdgeFromVertexs (g.getVertex (A), g.getVertex (B));

  const Edge &e = g.getEdge (A, B);
  EXPECT_NEAR (e.ascent, 300.0, 1e-9);
  EXPECT_NEAR (e.descent, 0.0, 1e-9);
  const double flat = g.haversine (48.000, 48.010, 24.0, 24.0);
  EXPECT_NEAR (e.distance, std::sqrt (flat * flat + 300.0 * 300.0), 1e-6);
  EXPECT_NEAR (e.estimatedTime, (flat / 1000.0) / 5.0 + 300.0 / 600.0, 1e-9);
}

// ---------------------------------------------------------------------------
// Некоректні вхідні дані
// ---------------------------------------------------------------------------
TEST (InvalidInputTest, GraphRejectsBadIndexes)
{
  Graph g;
  g.addVertex ("A", 0, 48.0, 24.0);
  EXPECT_THROW (g.getVertex (5), std::out_of_range);
  EXPECT_THROW (g.getVertex (-1), std::out_of_range);
  EXPECT_THROW (g.checkNeighbours (7), std::out_of_range);
  EXPECT_THROW (g.getEdge (0, 0), std::runtime_error); // ребра немає
}

TEST (InvalidInputTest, NavigatorRejectsUnknownWaypoint)
{
  Graph g;
  int A = g.addVertex ("A", 0, 48.0, 24.0).idx;
  Navigator nv (g, std::make_unique<DijkstraStrategy> ());
  std::vector<int> way = { A, 999 };
  EXPECT_THROW (nv.routeThrough (way, Mode::Distance), std::out_of_range);
}

TEST (InvalidInputTest, NavigatorNeedsAtLeastTwoWaypoints)
{
  Graph g;
  int A = g.addVertex ("A", 0, 48.0, 24.0).idx;
  Navigator nv (g, std::make_unique<DijkstraStrategy> ());

  std::vector<int> one = { A };
  std::vector<int> none;
  EXPECT_THROW (nv.routeThrough (one, Mode::Distance), std::invalid_argument);
  EXPECT_THROW (nv.routeThrough (none, Mode::Distance), std::invalid_argument);
}
