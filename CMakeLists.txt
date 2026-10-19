cmake_minimum_required(VERSION 3.16)

project(APP VERSION 0.1 LANGUAGES CXX)

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets)

# ---------- 1. Ядро (без UI і без main.cpp) ----------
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
)
target_include_directories(core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)

# ---------- 2. Програма ----------
set(PROJECT_SOURCES
    src/main.cpp
    src/ui/Graph.ui
    .gitignore
    requirements.md
)
source_group(TREE ${CMAKE_CURRENT_SOURCE_DIR} FILES ${PROJECT_SOURCES})

add_executable(APP ${PROJECT_SOURCES})
target_link_libraries(APP PRIVATE core Qt${QT_VERSION_MAJOR}::Widgets)

# ---------- 3. Тести ----------
include(FetchContent)
FetchContent_Declare(googletest
  URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.zip)
FetchContent_MakeAvailable(googletest)

enable_testing()
add_executable(tests tests/graph_tests.cpp)
target_link_libraries(tests PRIVATE core GTest::gtest_main)

include(GoogleTest)
gtest_discover_tests(tests)
