#include "curve_editor.h"

#include <GL/freeglut.h>

#include <array>

namespace {

struct Point2D {
    float x;
    float y;
    float z;
};

constexpr std::array<Point2D, 4> kInitialControlPoints{{
    {-1.05F, -0.45F, 0.0F},
    {-0.62F, 0.68F, 0.0F},
    {0.62F, -0.68F, 0.0F},
    {1.05F, 0.45F, 0.0F},
}};
std::array<Point2D, 4> gControlPoints = kInitialControlPoints;
int gDraggedPointIndex = -1;

constexpr int kCurveSegments = 100;

enum class CurveMethod {
    DeCasteljau,
    OpenGLEvaluator,
};

CurveMethod gCurveMethod = CurveMethod::DeCasteljau;

Point2D interpolate(const Point2D& start, const Point2D& end, float t) {
    // Linear interpolation is the repeated construction step in de Casteljau.
    return {
        (1.0F - t) * start.x + t * end.x,
        (1.0F - t) * start.y + t * end.y,
        (1.0F - t) * start.z + t * end.z,
    };
}

Point2D evaluateDeCasteljau(float t) {
    // Each row contains points one level closer to the final point on the
    // cubic. Copying the controls lets us reduce the array in place.
    std::array<Point2D, 4> work = gControlPoints;
    int remainingPoints = static_cast<int>(work.size());

    while (remainingPoints > 1) {
        for (int index = 0; index < remainingPoints - 1; ++index) {
            work[index] = interpolate(work[index], work[index + 1], t);
        }
        --remainingPoints;
    }

    return work[0];
}

void drawControlPolygon() {
    glLineWidth(2.0F);
    glColor3f(0.45F, 0.50F, 0.59F);
    glBegin(GL_LINE_STRIP);
    for (const Point2D& point : gControlPoints) {
        glVertex2f(point.x, point.y);
    }
    glEnd();
}

void drawDeCasteljauCurve() {
    glLineWidth(4.0F);
    glColor3f(0.10F, 0.78F, 0.78F);
    glBegin(GL_LINE_STRIP);
    for (int segment = 0; segment <= kCurveSegments; ++segment) {
        const float t = static_cast<float>(segment) / kCurveSegments;
        const Point2D point = evaluateDeCasteljau(t);
        glVertex2f(point.x, point.y);
    }
    glEnd();
}

void drawOpenGLEvaluatorCurve() {
    glLineWidth(4.0F);
    glColor3f(0.10F, 0.78F, 0.78F);

    // Each control point is three consecutive floats (x, y, z), so a stride
    // of 3 advances glMap1f to the next point in the four-point cubic.
    glMap1f(GL_MAP1_VERTEX_3, 0.0F, 1.0F, 3, 4, &gControlPoints[0].x);
    glEnable(GL_MAP1_VERTEX_3);
    glBegin(GL_LINE_STRIP);
    for (int segment = 0; segment <= kCurveSegments; ++segment) {
        const float t = static_cast<float>(segment) / kCurveSegments;
        glEvalCoord1f(t);
    }
    glEnd();
    glDisable(GL_MAP1_VERTEX_3);
}

void drawText(float x, float y, const char* text) {
    glRasterPos2f(x, y);
    for (const char* character = text; *character != '\0'; ++character) {
        glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, *character);
    }
}

void drawMethodInstructions() {
    glColor3f(0.90F, 0.92F, 0.96F);
    drawText(-0.95F, 0.90F,
             "C curve | S surface | drag points | R reset | 1 de Casteljau | 2 glMap1f");
}

void drawControlPoints() {
    glPointSize(14.0F);
    glBegin(GL_POINTS);
    for (int index = 0; index < static_cast<int>(gControlPoints.size()); ++index) {
        if (index == gDraggedPointIndex) {
            glColor3f(1.0F, 0.95F, 0.52F);
        } else if (index == 0 || index == static_cast<int>(gControlPoints.size()) - 1) {
            glColor3f(1.0F, 0.67F, 0.24F);
        } else {
            glColor3f(0.94F, 0.36F, 0.40F);
        }
        glVertex2f(gControlPoints[index].x, gControlPoints[index].y);
    }
    glEnd();

    glColor3f(0.96F, 0.96F, 0.98F);
    for (int index = 0; index < static_cast<int>(gControlPoints.size()); ++index) {
        const Point2D& point = gControlPoints[index];
        const char label[] = {'P', static_cast<char>('0' + index), '\0'};
        drawText(point.x + 0.04F, point.y + 0.035F, label);
    }
}

}  // namespace

namespace curve_editor {

void draw() {
    drawControlPolygon();
    if (gCurveMethod == CurveMethod::DeCasteljau) {
        drawDeCasteljauCurve();
    } else {
        drawOpenGLEvaluatorCurve();
    }
    drawControlPoints();
    drawMethodInstructions();
}

bool handleKey(unsigned char key) {
    if (key == 'r' || key == 'R') {
        resetControlPoints();
        return true;
    }
    if (key == '1') {
        gCurveMethod = CurveMethod::DeCasteljau;
        return true;
    }
    if (key == '2') {
        gCurveMethod = CurveMethod::OpenGLEvaluator;
        return true;
    }
    return false;
}

const char* methodName() {
    return gCurveMethod == CurveMethod::DeCasteljau
        ? "de Casteljau"
        : "OpenGL glMap1f";
}

const char* windowTitle() {
    return gCurveMethod == CurveMethod::DeCasteljau
        ? "Bezier Curve and Surface Editor - de Casteljau"
        : "Bezier Curve and Surface Editor - OpenGL glMap1f";
}

bool beginControlPointDrag(float worldX, float worldY) {
    constexpr float kPickRadius = 0.09F;
    constexpr float kPickRadiusSquared = kPickRadius * kPickRadius;
    float closestDistanceSquared = kPickRadiusSquared;
    gDraggedPointIndex = -1;

    for (int index = 0; index < static_cast<int>(gControlPoints.size()); ++index) {
        const float dx = worldX - gControlPoints[index].x;
        const float dy = worldY - gControlPoints[index].y;
        const float distanceSquared = dx * dx + dy * dy;
        if (distanceSquared <= closestDistanceSquared) {
            closestDistanceSquared = distanceSquared;
            gDraggedPointIndex = index;
        }
    }

    return gDraggedPointIndex >= 0;
}

bool moveSelectedControlPoint(float worldX, float worldY) {
    if (gDraggedPointIndex < 0) {
        return false;
    }

    gControlPoints[gDraggedPointIndex].x = worldX;
    gControlPoints[gDraggedPointIndex].y = worldY;
    return true;
}

void endControlPointDrag() {
    gDraggedPointIndex = -1;
}

void resetControlPoints() {
    gControlPoints = kInitialControlPoints;
    gDraggedPointIndex = -1;
}

}  // namespace curve_editor
