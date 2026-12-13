# Computer-Graphics-semester-project
Level 200 1st semester project

# Bézier Curve and Surface Editor

An interactive C++ graphics application for exploring cubic Bézier curves and bicubic Bézier surfaces. The project uses legacy OpenGL compatibility features because the curve editor will include the required `glMap1f` evaluator.

## Features

The curve workspace displays four draggable control points, their control polygon, and a cubic Bézier curve. It supports both de Casteljau evaluation and the required legacy OpenGL `glMap1f` evaluator. The surface workspace provides a draggable 4 × 4 bicubic patch in wireframe or shaded mode. Window setup and input callbacks stay in `main.cpp`; curve and surface logic are split into dedicated source files.

## Project structure

```text
CMakeLists.txt
README.md
main.cpp                 Window setup, workspace selection, and input callbacks
src/
  curve_editor.h/.cpp    Cubic curve, de Casteljau, glMap1f, and point dragging
  surface_editor.h/.cpp  Bicubic patch, shading, camera, and point dragging
```

## Technologies

- C++17
- OpenGL compatibility profile and GLU
- FreeGLUT
- CMake

## Dependencies

Required: a C++17 compiler, OpenGL/GLU development libraries, and FreeGLUT development files. On MSYS2 UCRT64, install `mingw-w64-ucrt-x86_64-gcc` and `mingw-w64-ucrt-x86_64-freeglut`.

Optional: CMake 3.16 or newer and Ninja if you prefer the CMake build. On MSYS2 UCRT64 these are provided by `mingw-w64-ucrt-x86_64-cmake` (which installs Ninja as a dependency).

## Build and run

From the project root, compile directly with the installed MSYS2 UCRT64 compiler:

```sh
g++ -std=c++17 -Wall -Wextra -pedantic -Isrc main.cpp src/curve_editor.cpp src/surface_editor.cpp -o main.exe -lfreeglut -lopengl32 -lglu32
./main.exe
```

In PowerShell, launch it with `.\main.exe`.

Alternatively, use the optional CMake build (3.16 or newer):

```sh
cmake -S . -B build -G Ninja
cmake --build build
```

On Windows PowerShell, run `.\build\bezier_editor.exe` for the CMake build.

## Application controls

**Curve workspace (C):** drag points with the left mouse button; **R** resets them; **1** selects de Casteljau; **2** selects `glMap1f`.

**Surface workspace (S):** drag any of the 16 points; **W** selects wireframe; **F** selects shaded rendering; arrow keys rotate the camera; **+/-** zoom; **R** resets the patch, camera, and render mode. Close the window to exit.

## Major algorithms

- **de Casteljau:** repeatedly interpolate adjacent control points. The final point at each parameter value lies on the cubic curve. The application currently samples 101 parameter values from 0 to 1 and joins them into a smooth line strip.
- **OpenGL evaluator (`glMap1f`):** map the four cubic control points into the legacy evaluator, then sample it with `glEvalCoord1f`. Press `2` to select it; press `1` to return to de Casteljau.
- **Bicubic patch:** evaluate the 4 × 4 grid with `P(u,v) = ΣᵢΣⱼ Bᵢ³(u)Bⱼ³(v)Pᵢⱼ`, where `Bᵢ³` are the cubic Bernstein basis functions. Both parameters range from 0 to 1.
- **Shaded surface:** calculate tangent vectors by differentiating the Bernstein basis, then take their cross product to get a normal for lighting. Wireframe mode samples the same patch along rows and columns.
