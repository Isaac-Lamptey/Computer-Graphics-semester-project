#pragma once

namespace surface_editor {

void draw();
bool handleKey(unsigned char key);
bool handleSpecialKey(int key);
const char* windowTitle();

// Mouse methods use window pixel coordinates and the camera matrices from the
// most recent draw, so picking stays aligned as the camera is rotated.
bool beginControlPointDrag(int windowX, int windowY);
bool moveSelectedControlPoint(int windowX, int windowY);
void endControlPointDrag();

}  // namespace surface_editor
