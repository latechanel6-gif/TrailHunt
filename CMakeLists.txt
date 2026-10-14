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
    main.cpp
    Graph.cpp
    Graph.h
    Graph.ui
    .gitignore
    requirements.md
)

# 2. Передаємо цю змінну для створення виконуваного файлу
add_executable(APP ${PROJECT_SOURCES})

# 3. Підключаємо модулі Qt (без цього програма з графікою не збереться)
target_link_libraries(APP PRIVATE Qt${QT_VERSION_MAJOR}::Widgets)
