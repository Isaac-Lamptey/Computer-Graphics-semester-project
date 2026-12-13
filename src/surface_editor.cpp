#include "surface_editor.h"

#include <GL/freeglut.h>
#include <GL/glu.h>

#include <algorithm>
#include <array>
#include <cmath>

namespace {

struct Point3D {
    float x;
    float y;
    float z;
};

using ControlGrid = std::array<std::array<Point3D, 4>, 4>;

constexpr int kSurfaceSteps = 24;
constexpr float kPi = 3.14159265358979323846F;

enum class RenderMode {
    Wireframe,
    Shaded,
};

ControlGrid makeInitialControlGrid() {
    constexpr std::array<float, 4> coordinates{{-1.2F, -0.4F, 0.4F, 1.2F}};
    ControlGrid points{};
    for (int uIndex = 0; uIndex < 4; ++uIndex) {
        for (int vIndex = 0; vIndex < 4; ++vIndex) {
            const float x = coordinates[uIndex];
            const float y = coordinates[vIndex];
            // The raised center makes the patch shape easy to see immediately.
            const float z = 0.9F - 0.28F * (x * x + y * y);
            points[uIndex][vIndex] = {x, y, z};
        }
    }
    return points;
}

const ControlGrid kInitialControlGrid = makeInitialControlGrid();
ControlGrid gControlPoints = kInitialControlGrid;
RenderMode gRenderMode = RenderMode::Shaded;
constexpr float kDefaultRotationX = 54.0F;
constexpr float kDefaultRotationZ = -18.0F;
constexpr float kDefaultZoom = 0.55F;
float gRotationX = kDefaultRotationX;
float gRotationZ = kDefaultRotationZ;
float gZoom = kDefaultZoom;
int gDraggedU = -1;
int gDraggedV = -1;
GLdouble gModelview[16]{};
GLdouble gProjection[16]{};
GLint gViewport[4]{};
GLdouble gDraggedDepth = 0.0;
bool gMatricesReady = false;

Point3D add(const Point3D& first, const Point3D& second) {
    return {first.x + second.x, first.y + second.y, first.z + second.z};
}

Point3D multiply(const Point3D& point, float scale) {
    return {point.x * scale, point.y * scale, point.z * scale};
}

Point3D cross(const Point3D& first, const Point3D& second) {
    return {
        first.y * second.z - first.z * second.y,
        first.z * second.x - first.x * second.z,
        first.x * second.y - first.y * second.x,
    };
}

Point3D normalized(const Point3D& point) {
    const float length = std::sqrt(point.x * point.x + point.y * point.y + point.z * point.z);
    if (length < 1.0e-6F) {
        return {0.0F, 0.0F, 1.0F};
    }
    return multiply(point, 1.0F / length);
}

float bernstein3(int index, float t) {
    constexpr std::array<float, 4> kBinomial{{1.0F, 3.0F, 3.0F, 1.0F}};
    const float oneMinusT = 1.0F - t;
    return kBinomial[index] * std::pow(t, index) * std::pow(oneMinusT, 3 - index);
}

float bernstein2(int index, float t) {
    if (index < 0 || index > 2) {
        return 0.0F;
    }
    constexpr std::array<float, 3> kBinomial{{1.0F, 2.0F, 1.0F}};
    return kBinomial[index] * std::pow(t, index) * std::pow(1.0F - t, 2 - index);
}

float derivativeBernstein3(int index, float t) {
    // The derivative of a degree-three basis is the difference of two
    // degree-two bases, scaled by the degree (3).
    return 3.0F * (bernstein2(index - 1, t) - bernstein2(index, t));
}

Point3D evaluateSurface(float u, float v) {
    Point3D result{};
    for (int i = 0; i < 4; ++i) {
        for (int j = 0; j < 4; ++j) {
            const float weight = bernstein3(i, u) * bernstein3(j, v);
            result = add(result, multiply(gControlPoints[i][j], weight));
        }
    }
    return result;
}

Point3D evaluateSurfaceNormal(float u, float v) {
    Point3D derivativeU{};
    Point3D derivativeV{};
    for (int i = 0; i < 4; ++i) {
        for (int j = 0; j < 4; ++j) {
            derivativeU = add(derivativeU, multiply(
                gControlPoints[i][j], derivativeBernstein3(i, u) * bernstein3(j, v)));
            derivativeV = add(derivativeV, multiply(
                gControlPoints[i][j], bernstein3(i, u) * derivativeBernstein3(j, v)));
        }
    }
    // Their cross product is perpendicular to both patch directions.
    return normalized(cross(derivativeU, derivativeV));
}

void drawShadedSurface() {
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);
    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);
    glEnable(GL_NORMALIZE);
    glShadeModel(GL_SMOOTH);

    const GLfloat lightPosition[] = {1.5F, 2.0F, 4.0F, 1.0F};
    const GLfloat ambient[] = {0.24F, 0.24F, 0.28F, 1.0F};
    const GLfloat diffuse[] = {0.88F, 0.88F, 0.88F, 1.0F};
    glLightfv(GL_LIGHT0, GL_POSITION, lightPosition);
    glLightfv(GL_LIGHT0, GL_AMBIENT, ambient);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, diffuse);

    for (int uStep = 0; uStep < kSurfaceSteps; ++uStep) {
        const float u0 = static_cast<float>(uStep) / kSurfaceSteps;
        const float u1 = static_cast<float>(uStep + 1) / kSurfaceSteps;
        glBegin(GL_TRIANGLE_STRIP);
        for (int vStep = 0; vStep <= kSurfaceSteps; ++vStep) {
            const float v = static_cast<float>(vStep) / kSurfaceSteps;
            const Point3D first = evaluateSurface(u0, v);
            const Point3D second = evaluateSurface(u1, v);
            const Point3D firstNormal = evaluateSurfaceNormal(u0, v);
            const Point3D secondNormal = evaluateSurfaceNormal(u1, v);

            glColor3f(0.18F, 0.62F, 0.82F);
            glNormal3f(firstNormal.x, firstNormal.y, firstNormal.z);
            glVertex3f(first.x, first.y, first.z);
            glNormal3f(secondNormal.x, secondNormal.y, secondNormal.z);
            glVertex3f(second.x, second.y, second.z);
        }
        glEnd();
    }

    glDisable(GL_LIGHTING);
    glDisable(GL_COLOR_MATERIAL);
    glDisable(GL_NORMALIZE);
}

void drawWireframeSurface() {
    glColor3f(0.18F, 0.72F, 0.86F);
    glLineWidth(1.5F);
    for (int line = 0; line <= kSurfaceSteps; ++line) {
        const float parameter = static_cast<float>(line) / kSurfaceSteps;
        glBegin(GL_LINE_STRIP);
        for (int step = 0; step <= kSurfaceSteps; ++step) {
            const float otherParameter = static_cast<float>(step) / kSurfaceSteps;
            const Point3D point = evaluateSurface(parameter, otherParameter);
            glVertex3f(point.x, point.y, point.z);
        }
        glEnd();

        glBegin(GL_LINE_STRIP);
        for (int step = 0; step <= kSurfaceSteps; ++step) {
            const float otherParameter = static_cast<float>(step) / kSurfaceSteps;
            const Point3D point = evaluateSurface(otherParameter, parameter);
            glVertex3f(point.x, point.y, point.z);
        }
        glEnd();
    }
}

void drawControlNet() {
    glColor3f(0.72F, 0.76F, 0.84F);
    glLineWidth(1.0F);
    for (int i = 0; i < 4; ++i) {
        glBegin(GL_LINE_STRIP);
        for (int j = 0; j < 4; ++j) {
            const Point3D& point = gControlPoints[i][j];
            glVertex3f(point.x, point.y, point.z);
        }
        glEnd();

        glBegin(GL_LINE_STRIP);
        for (int j = 0; j < 4; ++j) {
            const Point3D& point = gControlPoints[j][i];
            glVertex3f(point.x, point.y, point.z);
        }
        glEnd();
    }

    glPointSize(12.0F);
    glBegin(GL_POINTS);
    for (int i = 0; i < 4; ++i) {
        for (int j = 0; j < 4; ++j) {
            const Point3D& point = gControlPoints[i][j];
            if (i == gDraggedU && j == gDraggedV) {
                glColor3f(1.0F, 0.95F, 0.52F);
            } else {
                glColor3f(1.0F, 0.55F, 0.24F);
            }
            glVertex3f(point.x, point.y, point.z);
        }
    }
    glEnd();
}

void drawText(float x, float y, const char* text) {
    glRasterPos2f(x, y);
    for (const char* character = text; *character != '\0'; ++character) {
        glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, *character);
    }
}

void drawOverlay() {
    const float aspect = static_cast<float>(gViewport[2]) / gViewport[3];
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    glOrtho(-aspect, aspect, -1.0, 1.0, -1.0, 1.0);
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();
    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);
    glColor3f(0.94F, 0.96F, 0.99F);
    drawText(-aspect + 0.08F, 0.90F,
             "C curve | S surface | drag points | W wire | F shaded | arrows rotate | +/- zoom | R reset");
    glEnable(GL_DEPTH_TEST);
    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
}

bool projectControlPoint(int u, int v, GLdouble& screenX, GLdouble& screenY,
                         GLdouble& depth) {
    const Point3D& point = gControlPoints[u][v];
    return gluProject(point.x, point.y, point.z, gModelview, gProjection,
                      gViewport, &screenX, &screenY, &depth) == GLU_TRUE;
}

}  // namespace

namespace surface_editor {

void draw() {
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glTranslatef(0.0F, 0.0F, -4.2F);
    glRotatef(gRotationX, 1.0F, 0.0F, 0.0F);
    glRotatef(gRotationZ, 0.0F, 0.0F, 1.0F);
    glScalef(gZoom, gZoom, gZoom);

    // Save the exact view used to draw the points so mouse picking and dragging
    // can project/unproject with the same camera and viewport.
    glGetDoublev(GL_MODELVIEW_MATRIX, gModelview);
    glGetDoublev(GL_PROJECTION_MATRIX, gProjection);
    glGetIntegerv(GL_VIEWPORT, gViewport);
    gMatricesReady = gViewport[2] > 0 && gViewport[3] > 0;

    if (gRenderMode == RenderMode::Shaded) {
        drawShadedSurface();
    } else {
        drawWireframeSurface();
    }
    drawControlNet();
    drawOverlay();
}

bool handleKey(unsigned char key) {
    switch (key) {
        case 'w':
        case 'W':
            gRenderMode = RenderMode::Wireframe;
            return true;
        case 'f':
        case 'F':
            gRenderMode = RenderMode::Shaded;
            return true;
        case '+':
        case '=':
            gZoom = std::min(1.3F, gZoom + 0.05F);
            return true;
        case '-':
        case '_':
            gZoom = std::max(0.4F, gZoom - 0.05F);
            return true;
        case 'r':
        case 'R':
            gControlPoints = kInitialControlGrid;
            gRotationX = kDefaultRotationX;
            gRotationZ = kDefaultRotationZ;
            gZoom = kDefaultZoom;
            gRenderMode = RenderMode::Shaded;
            gDraggedU = -1;
            gDraggedV = -1;
            return true;
        default:
            return false;
    }
}

bool handleSpecialKey(int key) {
    constexpr float kRotationStep = 5.0F;
    switch (key) {
        case GLUT_KEY_LEFT:
            gRotationZ -= kRotationStep;
            return true;
        case GLUT_KEY_RIGHT:
            gRotationZ += kRotationStep;
            return true;
        case GLUT_KEY_UP:
            gRotationX = std::min(85.0F, gRotationX + kRotationStep);
            return true;
        case GLUT_KEY_DOWN:
            gRotationX = std::max(15.0F, gRotationX - kRotationStep);
            return true;
        default:
            return false;
    }
}

const char* windowTitle() {
    return gRenderMode == RenderMode::Wireframe
        ? "Bezier Curve and Surface Editor - Surface Wireframe"
        : "Bezier Curve and Surface Editor - Shaded Surface";
}

bool beginControlPointDrag(int windowX, int windowY) {
    if (!gMatricesReady) {
        return false;
    }

    constexpr GLdouble kPickRadiusSquared = 18.0 * 18.0;
    GLdouble nearestDistanceSquared = kPickRadiusSquared;
    const GLdouble screenY = gViewport[1] + gViewport[3] - windowY;
    gDraggedU = -1;
    gDraggedV = -1;

    for (int u = 0; u < 4; ++u) {
        for (int v = 0; v < 4; ++v) {
            GLdouble pointX = 0.0;
            GLdouble pointY = 0.0;
            GLdouble depth = 0.0;
            if (!projectControlPoint(u, v, pointX, pointY, depth)) {
                continue;
            }
            const GLdouble dx = pointX - windowX;
            const GLdouble dy = pointY - screenY;
            const GLdouble distanceSquared = dx * dx + dy * dy;
            if (distanceSquared <= nearestDistanceSquared) {
                nearestDistanceSquared = distanceSquared;
                gDraggedU = u;
                gDraggedV = v;
                gDraggedDepth = depth;
            }
        }
    }

    return gDraggedU >= 0;
}

bool moveSelectedControlPoint(int windowX, int windowY) {
    if (!gMatricesReady || gDraggedU < 0) {
        return false;
    }

    GLdouble worldX = 0.0;
    GLdouble worldY = 0.0;
    GLdouble worldZ = 0.0;
    const GLdouble screenY = gViewport[1] + gViewport[3] - windowY;
    if (gluUnProject(windowX, screenY, gDraggedDepth, gModelview, gProjection,
                     gViewport, &worldX, &worldY, &worldZ) != GLU_TRUE) {
        return false;
    }

    Point3D& point = gControlPoints[gDraggedU][gDraggedV];
    point.x = static_cast<float>(std::clamp(worldX, -1.8, 1.8));
    point.y = static_cast<float>(std::clamp(worldY, -1.8, 1.8));
    point.z = static_cast<float>(std::clamp(worldZ, -0.8, 1.8));
    return true;
}

void endControlPointDrag() {
    gDraggedU = -1;
    gDraggedV = -1;
}

}  // namespace surface_editor
