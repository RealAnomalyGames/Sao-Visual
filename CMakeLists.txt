cmake_minimum_required(VERSION 3.21)

project(SaoVisual VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_AUTOMOC ON)

set(CMAKE_AUTORCC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets)

qt_add_executable(SaoVisual WIN32
    src/main.cpp
    src/mainwindow.h
    src/mainwindow.cpp
    src/project.h
    src/project.cpp
    src/scenecanvas.h
    src/scenecanvas.cpp
    src/visualprogrammingwindow.h
    src/visualprogrammingwindow.cpp
    resources.qrc
)

target_link_libraries(SaoVisual PRIVATE Qt6::Widgets)

target_include_directories(SaoVisual PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

if(MSVC)
    target_compile_options(SaoVisual PRIVATE /W4)
endif()
