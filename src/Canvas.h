#ifndef EXHIBIT_CANVAS_H
#define EXHIBIT_CANVAS_H

// Drawing helpers shared by every exhibit canvas (150 x 100 units, y up).
#include <GL/freeglut.h>
#include <cstdarg>
#include <cstdio>
#include <string>
#include <vector>
#include "Algorithms.h"
#include "Exhibits.h"

namespace canvas {

using algo::Point;
using algo::Rect;

struct Colour { float r, g, b; };

static const Colour WHITE  = { 0.93f, 0.94f, 0.96f };
static const Colour GREY   = { 0.45f, 0.48f, 0.56f };
static const Colour GRID   = { 0.17f, 0.19f, 0.25f };
static const Colour GOLD   = { 0.95f, 0.76f, 0.32f };
static const Colour CYAN   = { 0.25f, 0.78f, 0.90f };
static const Colour GREEN  = { 0.35f, 0.85f, 0.48f };
static const Colour RED    = { 0.92f, 0.38f, 0.36f };
static const Colour PURPLE = { 0.66f, 0.52f, 0.95f };

static const float Z_GRID = 0.10f, Z_SHAPE = 0.20f, Z_PIXEL = 0.30f, Z_LINE = 0.40f, Z_TEXT = 0.50f;

inline void use(const Colour& c) { glColor3f(c.r, c.g, c.b); }

inline void fillRect(double x, double y, double w, double h, const Colour& c, float z) {
    use(c);
    glBegin(GL_QUADS);
    glVertex3d(x, y, z);         glVertex3d(x + w, y, z);
    glVertex3d(x + w, y + h, z); glVertex3d(x, y + h, z);
    glEnd();
}

inline void line(double x0, double y0, double x1, double y1, const Colour& c, float width = 1.0f,
          float z = Z_LINE) {
    glLineWidth(width);
    use(c);
    glBegin(GL_LINES);
    glVertex3d(x0, y0, z);
    glVertex3d(x1, y1, z);
    glEnd();
}

inline void outline(const std::vector<Point>& pts, const Colour& c, float width = 1.0f, float z = Z_LINE) {
    if (pts.size() < 2) return;
    glLineWidth(width);
    use(c);
    glBegin(GL_LINE_LOOP);
    for (const Point& p : pts) glVertex3d(p.x, p.y, z);
    glEnd();
}

inline void frame(const Rect& r, const Colour& c, float width = 1.0f, float z = Z_LINE) {
    outline({{r.minX, r.minY}, {r.maxX, r.minY}, {r.maxX, r.maxY}, {r.minX, r.maxY}}, c, width, z);
}

inline void dot(Point p, const Colour& c, double r = 0.9) {
    fillRect(p.x - r, p.y - r, 2 * r, 2 * r, c, Z_LINE + 0.02f);
}

// Stroke-font text of the given capital height; shrinks to fit maxWidth.
inline void text(double x, double y, double height, const std::string& s, const Colour& c,
          double maxWidth = 0.0) {
    void* font = GLUT_STROKE_ROMAN;
    double scale = height / 100.0;
    double width = glutStrokeLength(font, (const unsigned char*)s.c_str()) * scale;
    if (maxWidth > 0.0 && width > maxWidth) scale *= maxWidth / width;

    glLineWidth(1.2f);
    use(c);
    glPushMatrix();
    glTranslated(x, y, Z_TEXT);
    glScaled(scale, scale, 1.0);
    for (char ch : s) glutStrokeCharacter(font, (unsigned char)ch);
    glPopMatrix();
}

inline std::string fmt(const char* format, ...) {
    char buffer[128];
    va_list args;
    va_start(args, format);
    std::vsnprintf(buffer, sizeof(buffer), format, args);
    va_end(args);
    return buffer;
}

// ----- shared layout ----------------------------------------------------------
static const double INFO_X = 104.0, INFO_W = 43.0;

inline void header(const std::string& title, const std::string& subtitle) {
    fillRect(0, 0, Exhibit::CANVAS_W, Exhibit::CANVAS_H, {0.055f, 0.065f, 0.100f}, 0.0f);
    text(4, 91.5, 4.6, title, GOLD, 142);
    text(4, 85.5, 2.7, subtitle, WHITE, 142);
    line(4, 83.7, 146, 83.7, GRID, 1.0f);
}

// Information column on the right-hand side, written top to bottom.
struct Info {
    double y;
    Info() : y(78.0) {}
    void add(const std::string& s, const Colour& c = WHITE) {
        text(INFO_X, y, 2.5, s, c, INFO_W);
        y -= 5.0;
    }
    void gap() { y -= 2.5; }
};

} // namespace canvas

#endif // EXHIBIT_CANVAS_H
