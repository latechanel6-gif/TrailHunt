
cmake_minimum_required(VERSION 3.16)

project(APP VERSION 0.1 LANGUAGES CXX)

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ---------- 1. Qt ----------
find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS
    Widgets
    Network
)

find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS
    Widgets
    Network
)

# ---------- 2. Ядро (без UI і main.cpp) ----------
add_library(core STATIC
    src/algorithm/Graph.cpp
    src/algorithm/Graph.h
    src/algorithm/Navigator.cpp
    src/algorithm/Navigator.h
    src/algorithm/PathFindingStrategy.cpp
    src/algorithm/PathFindingStrategy.h

    src/common/RouteData.h
    src/common/Edge.h
    src/common/Vertex.h

    src/ui/pugixml.cpp
    src/ui/pugixml.hpp
    src/ui/pugiconfig.hpp

    services/Equipment.cpp
    services/Equipment.h
    services/Hike.cpp
    services/Hike.h
    services/Route.cpp
    services/Route.h
    services/EquipmentManager.h
    services/EquipmentManager.cpp

    repositories/EquipmentRepository.h
    repositories/EquipmentRepository.cpp
    repositories/IRepository.h
    repositories/RouteRepository.cpp
    repositories/RouteRepository.h
    repositories/HikeRepository.cpp
    repositories/HikeRepository.h
    repositories/GraphRepository.cpp
    repositories/GraphRepository.h

    database/db.h
    database/db.cpp

    trailhunt.db
)

target_include_directories(core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
)

# ---------- 3. SQLite ----------
find_package(SQLite3 REQUIRED)

target_link_libraries(core PUBLIC
    SQLite::SQLite3
)

# ---------- 4. Основна програма ----------
set(PROJECT_SOURCES
    src/main.cpp

    src/ui/Graph.ui

    src/MainWindow.cpp
    src/MainWindow.h

    src/MapWidget.cpp
    src/MapWidget.h

    src/EquipmentPage.cpp
    src/EquipmentPage.h


        src/HikesPage.cpp       # НОВЕ
        src/HikesPage.h         # НОВЕ
)

source_group(TREE ${CMAKE_CURRENT_SOURCE_DIR}
    FILES ${PROJECT_SOURCES}
)

add_executable(APP ${PROJECT_SOURCES})

target_link_libraries(APP PRIVATE
    core
    Qt${QT_VERSION_MAJOR}::Widgets
    Qt${QT_VERSION_MAJOR}::Network
)

# ---------- 5. GoogleTest ----------
include(FetchContent)

FetchContent_Declare(
    googletest
    URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.zip
)

FetchContent_MakeAvailable(googletest)

enable_testing()

add_executable(tests
    tests/graph_tests.cpp
    tests/Equipment_tests.cpp
    tests/Test_db.h
    tests/Repository_tests.cpp
    tests/Route_tests.cpp
)

target_link_libraries(tests PRIVATE
    core
    GTest::gtest_main
)

include(GoogleTest)

gtest_discover_tests(tests)
