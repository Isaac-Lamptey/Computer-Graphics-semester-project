#pragma once

namespace curve_editor {

// Draws the control polygon, four control points, and sampled cubic curve.
void draw();

// Selects a curve-generation method from keyboard input. Returns true when the
// key selected a supported method and a redraw is needed.
bool handleKey(unsigned char key);

// Returns the current algorithm name and a descriptive window title.
const char* methodName();
const char* windowTitle();

// Selects, moves, and releases a control point using world-space coordinates.
bool beginControlPointDrag(float worldX, float worldY);
bool moveSelectedControlPoint(float worldX, float worldY);
void endControlPointDrag();
void resetControlPoints();

}  // namespace curve_editor
