cmake_minimum_required(VERSION 3.16)
project(qt_shape_editor LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Qt5 5.12 REQUIRED COMPONENTS Widgets Sql)

add_executable(shape-editor
    src/main.cpp
    src/editorwindow.cpp
    src/editorwindow.h
    src/countdelegate.cpp
    src/countdelegate.h
    src/polygon.h
)
target_link_libraries(shape-editor PRIVATE Qt5::Widgets Qt5::Sql)
