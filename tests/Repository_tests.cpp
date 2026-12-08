// Збереження і завантаження: GraphRepository, RouteRepository, HikeRepository.
#include "Test_db.h"
#include "repositories/EquipmentRepository.h"
#include "repositories/GraphRepository.h"
#include "repositories/HikeRepository.h"
#include "repositories/RouteRepository.h"
#include <filesystem>
#include <gtest/gtest.h>

static Vertex
vertex (const std::string &name, double lat, double lon, double ele)
{
  Vertex v{};
  v.name = name;
  v.latitude = lat;
  v.longitude = lon;
  v.elevation = ele;
  return v;
}

static Edge
edgeTo (int to, double dist, double asc, double desc, double time)
{
  Edge e;
  e.to = to;
  e.distance = dist;
  e.ascent = asc;
  e.descent = desc;
  e.estimatedTime = time;
  return e;
}

// ---------------------------------------------------------------------------
// Граф
// ---------------------------------------------------------------------------
class GraphRepoTest : public ::testing::Test
{
protected:
  TestDb t;
  GraphRepository repo{ t.db };
};

TEST_F (GraphRepoTest, VertexIsSavedAndLoadedWithDbId)
{
  const int id = repo.addVertex (vertex ("Hoverla", 48.16, 24.50, 2061));
  ASSERT_GT (id, 0);

  Graph g = repo.loadGraph ();
  ASSERT_EQ (g.size (), 1);
  EXPECT_EQ (g.getVertex (0).id, id);
  EXPECT_EQ (g.getVertex (0).name, "Hoverla");
  EXPECT_NEAR (g.getVertex (0).latitude, 48.16, 1e-9);
  EXPECT_NEAR (g.getVertex (0).elevation, 2061.0, 1e-9);
}

TEST_F (GraphRepoTest, EdgeIsLoadedInBothDirections)
{
  const int a = repo.addVertex (vertex ("A", 48.0, 24.0, 1000));
  const int b = repo.addVertex (vertex ("B", 48.1, 24.0, 1100));
  ASSERT_GT (repo.addEdge (a, edgeTo (b, 1000, 100, 0, 0.5)), 0);

  Graph g = repo.loadGraph ();
  ASSERT_EQ (g.checkNeighbours (0).size (), 1u);
  EXPECT_EQ (g.checkNeighbours (0)[0].to, 1);
  EXPECT_NEAR (g.checkNeighbours (0)[0].ascent, 100.0, 1e-9);

  ASSERT_EQ (g.checkNeighbours (1).size (), 1u);
  EXPECT_EQ (g.checkNeighbours (1)[0].to, 0);
  EXPECT_NEAR (g.checkNeighbours (1)[0].descent, 100.0, 1e-9);
}

TEST_F (GraphRepoTest, GapsInDbIdsMapToCorrectGraphIndexes)
{
  const int a = repo.addVertex (vertex ("A", 48.0, 24.0, 1000));
  const int b = repo.addVertex (vertex ("B", 48.1, 24.0, 1000));
  const int c = repo.addVertex (vertex ("C", 48.2, 24.0, 1000));
  ASSERT_TRUE (repo.removeVertex (b)); // у БД лишаються id a і c

  ASSERT_GT (repo.addEdge (a, edgeTo (c, 10, 0, 0, 0.1)), 0);
  Graph g = repo.loadGraph ();
  ASSERT_EQ (g.size (), 2);
  EXPECT_EQ (g.getVertex (0).id, a);
  EXPECT_EQ (g.getVertex (1).id, c);
  ASSERT_EQ (g.checkNeighbours (0).size (), 1u);
  EXPECT_EQ (g.checkNeighbours (0)[0].to, 1); // індекс, а не id
}

TEST_F (GraphRepoTest, RemoveVertexAlsoRemovesItsEdges)
{
  const int a = repo.addVertex (vertex ("A", 48.0, 24.0, 1000));
  const int b = repo.addVertex (vertex ("B", 48.1, 24.0, 1000));
  const int c = repo.addVertex (vertex ("C", 48.2, 24.0, 1000));
  repo.addEdge (a, edgeTo (b, 10, 0, 0, 0.1));
  repo.addEdge (b, edgeTo (c, 10, 0, 0, 0.1));

  ASSERT_TRUE (repo.removeVertex (b));
  Graph g = repo.loadGraph ();
  ASSERT_EQ (g.size (), 2);
  EXPECT_TRUE (g.checkNeighbours (0).empty ());
  EXPECT_TRUE (g.checkNeighbours (1).empty ());
}

TEST_F (GraphRepoTest, UpdateVertexChangesStoredValues)
{
  const int id = repo.addVertex (vertex ("Old", 48.0, 24.0, 1000));
  Vertex v = vertex ("New", 48.5, 24.5, 1500);
  v.id = id;
  ASSERT_TRUE (repo.updateVertex (v));

  Graph g = repo.loadGraph ();
  EXPECT_EQ (g.getVertex (0).name, "New");
  EXPECT_NEAR (g.getVertex (0).elevation, 1500.0, 1e-9);
}

TEST_F (GraphRepoTest, UpdateAndRemoveEdge)
{
  const int a = repo.addVertex (vertex ("A", 48.0, 24.0, 1000));
  const int b = repo.addVertex (vertex ("B", 48.1, 24.0, 1000));
  const int eid = repo.addEdge (a, edgeTo (b, 10, 0, 0, 0.1));
  ASSERT_GT (eid, 0);

  ASSERT_TRUE (repo.updateEdge (eid, edgeTo (b, 99, 5, 0, 0.3)));
  EXPECT_NEAR (repo.loadGraph ().checkNeighbours (0)[0].distance, 99.0, 1e-9);

  EXPECT_TRUE (repo.removeEdge (eid));
  EXPECT_TRUE (repo.loadGraph ().checkNeighbours (0).empty ());
}

TEST_F (GraphRepoTest, InvalidOperationsAreRejected)
{
  const int a = repo.addVertex (vertex ("A", 48.0, 24.0, 1000));

  EXPECT_FALSE (repo.removeVertex (9999));
  EXPECT_FALSE (repo.removeEdge (9999));
  Vertex ghost = vertex ("Ghost", 0, 0, 0);
  ghost.id = 9999;
  EXPECT_FALSE (repo.updateVertex (ghost));
  // ребро до неіснуючої вершини порушує зовнішній ключ
  EXPECT_LT (repo.addEdge (a, edgeTo (9999, 10, 0, 0, 0.1)), 0);
  // від'ємні значення відхиляє CHECK у схемі
  const int b = repo.addVertex (vertex ("B", 48.1, 24.0, 1000));
  EXPECT_LT (repo.addEdge (a, edgeTo (b, -5, 0, 0, 0.1)), 0);
}

// ---------------------------------------------------------------------------
// Дані переживають перезапуск (файлова БД)
// ---------------------------------------------------------------------------
TEST (PersistenceTest, DataSurvivesReopen)
{
  const std::string path
      = (std::filesystem::temp_directory_path () / "trailhunt_test.db")
            .string ();
  std::filesystem::remove (path);

  {
    Database db;
    ASSERT_TRUE (db.open (path));
    ASSERT_TRUE (db.execute (kTestSchema));
    GraphRepository gr (db);
    gr.addVertex (vertex ("Hoverla", 48.16, 24.50, 2061));
    EquipmentRepository er (db);
    er.add (Equipment ("Tent", 1.9, Category::Shelter));
  }
  {
    Database db;
    ASSERT_TRUE (db.open (path));
    GraphRepository gr (db);
    EXPECT_EQ (gr.loadGraph ().size (), 1);
    EquipmentRepository er (db);
    auto all = er.getAll ();
    ASSERT_EQ (all.size (), 1u);
    EXPECT_EQ (all[0].getName (), "Tent");
  }
  std::filesystem::remove (path);
}

// ---------------------------------------------------------------------------
// Маршрути
// ---------------------------------------------------------------------------
class RouteRepoTest : public ::testing::Test
{
protected:
  TestDb t;
  RouteRepository repo{ t.db };

  static RouteData
  sample ()
  {
    RouteData rd;
    rd.vertexIds = { 5, 6, 5, 7 }; // вершини можуть повторюватись
    rd.distanceKm = 1.5;
    rd.elevationGain = 100.0;
    rd.estimatedTime = 0.6;
    return rd;
  }
};

TEST_F (RouteRepoTest, RouteRoundTripKeepsOrderAndValues)
{
  const int id = repo.add (Route (sample ()));
  ASSERT_GT (id, 0);

  RouteData back = repo.getById (id).getData ();
  EXPECT_EQ (back.vertexIds, (std::vector<int>{ 5, 6, 5, 7 }));
  EXPECT_NEAR (back.distanceKm, 1.5, 1e-9);
  EXPECT_NEAR (back.elevationGain, 100.0, 1e-9);
  EXPECT_NEAR (back.estimatedTime, 0.6, 1e-9);
  EXPECT_EQ (repo.getAll ().size (), 1u);
}

TEST_F (RouteRepoTest, UpdateChangesOnlyGivenFields)
{
  const int id = repo.add (Route (sample ()));
  RouteUpdate u;
  u.distanceKm = 9.0;
  u.vertexIds = std::vector<int>{ 1, 2 };
  ASSERT_TRUE (repo.update (id, u));

  RouteData back = repo.getById (id).getData ();
  EXPECT_NEAR (back.distanceKm, 9.0, 1e-9);
  EXPECT_NEAR (back.elevationGain, 100.0, 1e-9); // не змінювали
  EXPECT_EQ (back.vertexIds, (std::vector<int>{ 1, 2 }));
}

TEST_F (RouteRepoTest, RemoveAndMissingId)
{
  const int id = repo.add (Route (sample ()));
  ASSERT_TRUE (repo.remove (id));
  EXPECT_TRUE (repo.getById (id).getData ().vertexIds.empty ());
  EXPECT_FALSE (repo.remove (id)); // вже видалено
  EXPECT_FALSE (repo.update (9999, RouteUpdate{}));
}

// ---------------------------------------------------------------------------
// Походи (маршрут + спорядження)
// ---------------------------------------------------------------------------
class HikeRepoTest : public ::testing::Test
{
protected:
  TestDb t;
  EquipmentRepository equipment{ t.db };
  HikeRepository hikes{ t.db };

  Equipment
  savedTent ()
  {
    Equipment tent ("Tent", 1.9, Category::Shelter);
    tent.setId (equipment.add (tent));
    return tent;
  }

  static RouteData
  route ()
  {
    RouteData rd;
    rd.vertexIds = { 1, 2, 3 };
    rd.distanceKm = 4.2;
    rd.elevationGain = 300.0;
    rd.estimatedTime = 1.5;
    return rd;
  }
};

TEST_F (HikeRepoTest, HikeWithRouteAndEquipmentRoundTrip)
{
  Equipment tent = savedTent ();
  ASSERT_GT (tent.getId (), 0);

  Hike h ("Hoverla", Route (route ()));
  h.addEquipment (tent, 2);
  const int id = hikes.add (h);
  ASSERT_GT (id, 0);

  Hike back = hikes.getById (id);
  EXPECT_EQ (back.getName (), "Hoverla");
  EXPECT_EQ (back.getRoute ().getData ().vertexIds,
             (std::vector<int>{ 1, 2, 3 }));
  ASSERT_EQ (back.getEquipment ().size (), 1u);
  EXPECT_EQ (back.getEquipment ()[0].quantity, 2);
  EXPECT_EQ (back.getEquipment ()[0].equipment.getName (), "Tent");
  EXPECT_EQ (hikes.getAll ().size (), 1u);
}

TEST_F (HikeRepoTest, UpdateReplacesNameAndEquipment)
{
  Equipment tent = savedTent ();
  Hike h ("Old", Route (route ()));
  h.addEquipment (tent, 1);
  const int id = hikes.add (h);

  Hike changed ("Renamed", hikes.getById (id).getRoute ());
  changed.setId (id); // без спорядження
  ASSERT_TRUE (hikes.update (changed));

  Hike back = hikes.getById (id);
  EXPECT_EQ (back.getName (), "Renamed");
  EXPECT_TRUE (back.getEquipment ().empty ());
}

TEST_F (HikeRepoTest, RemoveDeletesHikeAndItsEquipment)
{
  Equipment tent = savedTent ();
  Hike h ("Temp", Route (route ()));
  h.addEquipment (tent, 1);
  const int id = hikes.add (h);

  ASSERT_TRUE (hikes.remove (id));
  EXPECT_TRUE (hikes.getAll ().empty ());
  EXPECT_FALSE (hikes.remove (id)); // повторне видалення
}

TEST_F (HikeRepoTest, EquipmentMustExistInDb)
{
  Equipment ghost ("Ghost", 1.0, Category::Other);
  ghost.setId (9999); // у БД такого немає
  Hike h ("Bad", Route (route ()));
  h.addEquipment (ghost, 1);

  EXPECT_LT (hikes.add (h), 0);           // порушення зовнішнього ключа
  EXPECT_TRUE (hikes.getAll ().empty ()); // нічого не збереглось
}
