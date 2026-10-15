cmake_minimum_required(VERSION 3.16)

project(APP VERSION 0.1 LANGUAGES CXX)

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets)

# 1. Збираємо всі файли (код, інтерфейс та налаштування) в одну змінну
set(PROJECT_SOURCES
    src/main.cpp
    src/algorithm/Graph.cpp
    src/algorithm/Graph.h
    src/ui/Graph.ui
    .gitignore
    requirements.md
)

source_group(TREE ${CMAKE_CURRENT_SOURCE_DIR} FILES ${PROJECT_SOURCES})

# 2. Передаємо цю змінну для створення виконуваного файлу
add_executable(APP ${PROJECT_SOURCES})
target_include_directories(APP PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)

# 3. Підключаємо модулі Qt (без цього програма з графікою не збереться)
target_link_libraries(APP PRIVATE Qt${QT_VERSION_MAJOR}::Widgets)
