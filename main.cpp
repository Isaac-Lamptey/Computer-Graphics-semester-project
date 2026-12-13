#include <GL/freeglut.h>

#include "curve_editor.h"
#include "surface_editor.h"

#include <algorithm>

namespace {

constexpr int kWindowWidth = 1000;
constexpr int kWindowHeight = 700;
int gWindowWidth = kWindowWidth;
int gWindowHeight = kWindowHeight;
float gAspectRatio = static_cast<float>(kWindowWidth) / kWindowHeight;

enum class Workspace { Curve, Surface };
Workspace gWorkspace = Workspace::Curve;

void display() {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    if (gWorkspace == Workspace::Curve) {
        curve_editor::draw();
    } else {
        surface_editor::draw();
    }

    glutSwapBuffers();
}

void reshape(int width, int height) {
    if (height == 0) {
        height = 1;
    }

    glViewport(0, 0, width, height);
    gWindowWidth = width;
    gWindowHeight = height;
    gAspectRatio = static_cast<float>(width) / height;
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    // The surface camera moves geometry back from the viewer, so keep a deeper
    // clipping range than the 2D curve editor needs.
    glOrtho(-gAspectRatio, gAspectRatio, -1.0, 1.0, -10.0, 10.0);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

void keyboard(unsigned char key, int, int) {
    if (key == 'c' || key == 'C') {
        curve_editor::endControlPointDrag();
        surface_editor::endControlPointDrag();
        gWorkspace = Workspace::Curve;
        glutSetWindowTitle(curve_editor::windowTitle());
        glutPostRedisplay();
        return;
    }
    if (key == 's' || key == 'S') {
        curve_editor::endControlPointDrag();
        surface_editor::endControlPointDrag();
        gWorkspace = Workspace::Surface;
        glutSetWindowTitle(surface_editor::windowTitle());
        glutPostRedisplay();
        return;
    }

    const bool changed = gWorkspace == Workspace::Curve
        ? curve_editor::handleKey(key)
        : surface_editor::handleKey(key);
    if (changed) {
        glutSetWindowTitle(gWorkspace == Workspace::Curve
            ? curve_editor::windowTitle()
            : surface_editor::windowTitle());
        glutPostRedisplay();
    }
}

void specialKey(int key, int, int) {
    if (gWorkspace == Workspace::Surface && surface_editor::handleSpecialKey(key)) {
        glutPostRedisplay();
    }
}

void mouse(int button, int state, int x, int y) {
    if (button != GLUT_LEFT_BUTTON) {
        return;
    }

    if (state == GLUT_DOWN) {
        if (gWorkspace == Workspace::Surface) {
            surface_editor::beginControlPointDrag(x, y);
            glutPostRedisplay();
            return;
        }
        const float worldX = (2.0F * x / gWindowWidth - 1.0F) * gAspectRatio;
        const float worldY = 1.0F - 2.0F * y / gWindowHeight;
        curve_editor::beginControlPointDrag(worldX, worldY);
        glutPostRedisplay();
    } else if (state == GLUT_UP) {
        if (gWorkspace == Workspace::Surface) {
            surface_editor::endControlPointDrag();
        } else {
            curve_editor::endControlPointDrag();
        }
        glutPostRedisplay();
    }
}

void motion(int x, int y) {
    if (gWorkspace == Workspace::Surface) {
        if (surface_editor::moveSelectedControlPoint(x, y)) {
            glutPostRedisplay();
        }
        return;
    }

    const float worldX = (2.0F * x / gWindowWidth - 1.0F) * gAspectRatio;
    const float worldY = 1.0F - 2.0F * y / gWindowHeight;
    const float clampedX = std::clamp(worldX, -gAspectRatio + 0.03F,
                                      gAspectRatio - 0.03F);
    const float clampedY = std::clamp(worldY, -0.95F, 0.95F);
    if (curve_editor::moveSelectedControlPoint(clampedX, clampedY)) {
        glutPostRedisplay();
    }
}

}  // namespace

int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
    glutInitWindowSize(kWindowWidth, kWindowHeight);
    glutCreateWindow(curve_editor::windowTitle());

    glClearColor(0.08F, 0.10F, 0.14F, 1.0F);
    glEnable(GL_DEPTH_TEST);
    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutKeyboardFunc(keyboard);
    glutSpecialFunc(specialKey);
    glutMouseFunc(mouse);
    glutMotionFunc(motion);
    glutMainLoop();
    return 0;
}
