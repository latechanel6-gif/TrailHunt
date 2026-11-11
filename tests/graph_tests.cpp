#include "src/algorithm/Graph.h"
#include "src/algorithm/Navigator.h"
#include "src/algorithm/PathFindingStrategy.h"
#include <gtest/gtest.h>
#include <memory>
#include <stdexcept>

// Вспоміжна функція для простого додавання ребер
static void
edge (Graph &g, int a, int b, double w)
{
  g.addEdge (a, b, w, 0.0, 0.0, w);
}

// ----------------------------------------------------
// Базові тести Дейкстри (кожен тест має свій чистий Graph)
// ----------------------------------------------------

TEST (DijkstraTest, PicksShortestOfSeveralPaths)
{
  Graph g;
  Navigator nv (g, std::make_unique<DijkstraStrategy> ());

  Vertex A = g.addVertex ("A", 0.0, 48.00, 24.00);
  Vertex B = g.addVertex ("B", 0.0, 48.01, 24.00);
  Vertex C = g.addVertex ("C", 0.0, 48.00, 24.01);
  Vertex D = g.addVertex ("D", 0.0, 48.01, 24.01);

  edge (g, A.idx, B.idx, 1);
  edge (g, B.idx, D.idx, 1);
  edge (g, A.idx, C.idx, 1);
  edge (g, C.idx, D.idx, 5);
  edge (g, A.idx, D.idx, 10);

  std::vector<int> way = { A.idx, D.idx };
  std::vector<int> path
      = nv.routeThrough (way, PathFindingStrategy::RouteMode::Distance)
            .vertexIds;
  std::vector<int> expected = { A.idx, B.idx, D.idx };
  EXPECT_EQ (path, expected);
}

TEST (DijkstraTest, StartEqualsGoal)
{
  Graph g;
  Navigator nv (g, std::make_unique<DijkstraStrategy> ());

  Vertex A = g.addVertex ("A", 0.0, 48.0, 24.0);
  std::vector<int> way = { A.idx, A.idx };
  std::vector<int> path
      = nv.routeThrough (way, PathFindingStrategy::RouteMode::Distance)
            .vertexIds;
  ASSERT_EQ (path.size (), 1u);
  EXPECT_EQ (path[0], A.idx);
}

TEST (DijkstraTest, NoPathWhenGraphIsDisconnected)
{
  Graph g;
  Navigator nv (g, std::make_unique<DijkstraStrategy> ());

  Vertex A = g.addVertex ("A", 0.0, 48.00, 24.00);
  Vertex B = g.addVertex ("B", 0.0, 48.01, 24.00);
  Vertex C = g.addVertex ("C", 0.0, 48.02, 24.00);
  edge (g, A.idx, B.idx, 1);

  std::vector<int> way = { A.idx, C.idx };
  EXPECT_THROW (
      nv.routeThrough (way, PathFindingStrategy::RouteMode::Distance),
      std::out_of_range);
}

TEST (DijkstraTest, WorksInBothDirectionsWhenBidirected)
{
  Graph g;
  Navigator nv (g, std::make_unique<DijkstraStrategy> ());

  Vertex A = g.addVertex ("A", 0.0, 48.00, 24.00);
  Vertex B = g.addVertex ("B", 0.0, 48.01, 24.00);
  edge (g, A.idx, B.idx, 1);

  std::vector<int> way = { B.idx, A.idx }; // Перевіряємо шлях НАЗАД (B -> A)
  auto back = nv.routeThrough (way, PathFindingStrategy::RouteMode::Distance)
                  .vertexIds;
  EXPECT_EQ (back.size (), 2u);
}

// ----------------------------------------------------
// Фікстура для тестів режимів (Time vs Distance)
// ----------------------------------------------------

class TimeModeTest : public ::testing::Test
{
protected:
  Graph g;

  Vertex A, B, C, D;

  void
  SetUp () override
  {

    A = g.addVertex ("A", 1000.0, 48.000, 24.000);
    B = g.addVertex ("B", 1400.0, 48.000, 24.004);
    C = g.addVertex ("C", 1000.0, 48.006, 24.004);
    D = g.addVertex ("D", 1000.0, 48.000, 24.020);

    g.addEdgeFromVertexs (A, B);
    g.addEdgeFromVertexs (B, D);
    g.addEdgeFromVertexs (A, C);
    g.addEdgeFromVertexs (C, D);
  }
};

TEST_F (TimeModeTest, PicksFastestPathNotShortest)
{
  Navigator nv (g, std::make_unique<DijkstraStrategy> ());
  std::vector<int> way = { A.idx, D.idx };
  std::vector<int> path
      = nv.routeThrough (way, PathFindingStrategy::RouteMode::Time).vertexIds;

  // За часом обхід через C швидший, бо немає підйому на 4000м
  std::vector<int> expected = { A.idx, C.idx, D.idx };
  EXPECT_EQ (path, expected);
}

TEST_F (TimeModeTest, DistanceModePicksDifferentPath)
{
  Navigator nv (g, std::make_unique<DijkstraStrategy> ());
  std::vector<int> way = { A.idx, D.idx };

  std::vector<int> path
      = nv.routeThrough (way, PathFindingStrategy::RouteMode::Distance)
            .vertexIds;

  // За відстанню коротший напрямий шлях через пагорб B
  std::vector<int> expected = { A.idx, B.idx, D.idx };
  EXPECT_EQ (path, expected);
}
// ----------------------------------------------------
// Тести перевірки валідації addEdge
// ----------------------------------------------------

TEST (AddEdgeTest, NegativeValuesThrow)
{
  Graph g;
  Vertex A = g.addVertex ("A", 0.0, 48.0, 24.0);
  Vertex B = g.addVertex ("B", 0.0, 48.1, 24.0);

  EXPECT_THROW (g.addEdge (A.idx, B.idx, -1.0, 0.0, 0.0, 0.0),
                std::invalid_argument);
  EXPECT_THROW (g.addEdge (A.idx, B.idx, 1.0, -1.0, 0.0, 0.0),
                std::invalid_argument);
  EXPECT_THROW (g.addEdge (A.idx, B.idx, 1.0, 0.0, -1.0, 0.0),
                std::invalid_argument);
  EXPECT_THROW (g.addEdge (A.idx, B.idx, 1.0, 0.0, 0.0, -1.0),
                std::invalid_argument);
}

TEST (AddEdgeTest, ZeroValuesAreAllowed)
{
  Graph g;
  Vertex A = g.addVertex ("A", 0.0, 48.0, 24.0);
  Vertex B = g.addVertex ("B", 0.0, 48.1, 24.0);
  EXPECT_NO_THROW (g.addEdge (A.idx, B.idx, 0.0, 0.0, 0.0, 0.0));
}

TEST (AddEdgeTest, InvalidVertexIndexThrows)
{
  Graph g;
  g.addVertex ("A", 0.0, 48.0, 24.0);
  EXPECT_ANY_THROW (g.addEdge (0, 999, 1.0, 0.0, 0.0, 0.0));
}

TEST (BalancedModeTest, PrefersLongerRouteWithLessAscent)
{
  Graph g;
  Navigator nv (g, std::make_unique<DijkstraStrategy> ());

  Vertex A = g.addVertex ("A", 1000.0, 48.000, 24.000);
  Vertex B = g.addVertex ("B", 1400.0, 48.001, 24.000);
  Vertex C = g.addVertex ("C", 1000.0, 48.002, 24.000);
  Vertex D = g.addVertex ("D", 1400.0, 48.003, 24.000);

  // Маршрут через B: коротший, але з великим набором висоти
  g.addEdge (A.idx, B.idx, 1000.0, 200.0, 0.0, 0.53);
  g.addEdge (B.idx, D.idx, 1000.0, 200.0, 0.0, 0.53);

  // Маршрут через C: довший, але без набору висоти
  g.addEdge (A.idx, C.idx, 1800.0, 0.0, 0.0, 0.36);
  g.addEdge (C.idx, D.idx, 1800.0, 0.0, 0.0, 0.36);

  std::vector<int> way = { A.idx, D.idx };

  // Звичайна дистанція повинна обрати коротший шлях через B
  auto distancePath
      = nv.routeThrough (way, PathFindingStrategy::RouteMode::Distance)
            .vertexIds;

  std::vector<int> expectedDistance = { A.idx, B.idx, D.idx };
  EXPECT_EQ (distancePath, expectedDistance);

  // Баланс повинен обрати довший шлях через C
  auto balancedPath
      = nv.routeThrough (way, PathFindingStrategy::RouteMode::Balanced)
            .vertexIds;

  std::vector<int> expectedBalanced = { A.idx, C.idx, D.idx };
  EXPECT_EQ (balancedPath, expectedBalanced);
}

// A*

class AStarStrategyTest : public ::testing::Test
{
protected:
  AStarStrategy astar;
};
TEST_F (AStarStrategyTest, FindsShortestDistancePath)
{
  Graph g;

  // 0 ---- 1 ---- 3
  //  \           /
  //   ----- 2 ---

  Vertex A, B, C, D;

  A = g.addVertex ("A", 1000.0, 48.000, 24.000);
  B = g.addVertex ("B", 1400.0, 48.000, 24.004);
  C = g.addVertex ("C", 1000.0, 48.006, 24.004);
  D = g.addVertex ("D", 1000.0, 48.000, 24.020);

  g.addEdge (A.idx, B.idx, 2.0, 200.0, 9.0, 0.0);
  g.addEdge (B.idx, D.idx, 2.0, 0.0, 0.0, 0.0);
  g.addEdge (A.idx, C.idx, 1.0, 0.0, 0.0, 0.0);
  g.addEdge (C.idx, D.idx, 10.0, 0.0, 0.0, 0.0);

  std::vector<int> path
      = astar.findPath (g, { 0, 3 }, PathFindingStrategy::RouteMode::Distance);

  EXPECT_EQ (path, (std::vector<int>{ 0, 1, 3 }));
}

TEST_F (AStarStrategyTest, ReturnsEmptyPathWhenTargetIsUnreachable)
{
  Graph g;
  Vertex A, B, C, D;

  A = g.addVertex ("A", 1000.0, 48.000, 24.000);
  B = g.addVertex ("B", 1400.0, 48.000, 24.004);
  C = g.addVertex ("C", 1000.0, 48.006, 24.004);

  g.addEdge (A.idx, B.idx, 2.0, 200.0, 9.0, 0.0);

  // Створи три вершини.
  // З'єднай 0 з 1, але залиш 2 ізольованою.

  EXPECT_ANY_THROW (
      astar.findPath (g, { 0, 2 }, PathFindingStrategy::RouteMode::Distance));
}
TEST_F (AStarStrategyTest, StartEqualsTarget)
{
  Graph g;
  Vertex A = g.addVertex ("A", 1000.0, 48.000, 24.000);

  std::vector<int> path = astar.findPath (
      g, { A.idx, A.idx }, PathFindingStrategy::RouteMode::Distance);

  EXPECT_EQ (path, (std::vector<int>{ A.idx }));
}
TEST_F (AStarStrategyTest, FindsPathThroughMultipleWaypoints)
{
  Graph g;

  Vertex A = g.addVertex ("A", 1000.0, 48.000, 24.000);
  Vertex B = g.addVertex ("B", 1000.0, 48.001, 24.000);
  Vertex C = g.addVertex ("C", 1000.0, 48.002, 24.000);

  g.addEdge (A.idx, B.idx, 2.0, 0.0, 0.0, 0.0);
  g.addEdge (B.idx, C.idx, 3.0, 0.0, 0.0, 0.0);

  std::vector<int> path = astar.findPath (
      g, { A.idx, B.idx, C.idx }, PathFindingStrategy::RouteMode::Distance);

  EXPECT_EQ (path, (std::vector<int>{ A.idx, B.idx, C.idx }));
}
TEST_F (AStarStrategyTest, ChoosesDirectShortestPath)
{
  Graph g;

  Vertex A = g.addVertex ("A", 1000.0, 48.000, 24.000);
  Vertex B = g.addVertex ("B", 1000.0, 48.001, 24.000);
  Vertex C = g.addVertex ("C", 1000.0, 48.002, 24.000);

  g.addEdge (A.idx, C.idx, 2.0, 0.0, 0.0, 0.0);
  g.addEdge (A.idx, B.idx, 1.0, 0.0, 0.0, 0.0);
  g.addEdge (B.idx, C.idx, 5.0, 0.0, 0.0, 0.0);

  std::vector<int> path = astar.findPath (
      g, { A.idx, C.idx }, PathFindingStrategy::RouteMode::Distance);

  EXPECT_EQ (path, (std::vector<int>{ A.idx, C.idx }));
}
