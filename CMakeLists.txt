cmake_minimum_required(VERSION 3.16)
project(BezierCurveSurfaceEditor LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(OpenGL REQUIRED)
find_package(GLUT REQUIRED)

add_executable(bezier_editor
    main.cpp
    src/curve_editor.cpp
    src/surface_editor.cpp
)

target_include_directories(bezier_editor PRIVATE src)
target_link_libraries(bezier_editor PRIVATE OpenGL::GL OpenGL::GLU GLUT::GLUT)
