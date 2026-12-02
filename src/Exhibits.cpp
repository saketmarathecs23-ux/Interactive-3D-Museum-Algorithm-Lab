#include "Exhibits.h"
#include "Algorithms.h"

#include <GL/freeglut.h>
#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <string>

using algo::Cell;
using algo::Pixel;
using algo::Point;
using algo::Rect;

// ---------------------------------------------------------------------------
// Exhibit animation clock
// ---------------------------------------------------------------------------
void Exhibit::update(float deltaTime) {
    if (paused) return;
    clock += deltaTime * stepsPerSecond();
    // Hold the finished picture for 3 seconds, then loop.
    if (clock > stepCount() + 3.0f * stepsPerSecond()) clock = 0.0f;
}

int Exhibit::step() const {
    return std::min((int)clock, stepCount());
}

void Exhibit::stepOnce() {
    const int next = step() >= stepCount() ? 0 : step() + 1;
    clock = (float)next;
    paused = true;
}

namespace {

// ---------------------------------------------------------------------------
// Canvas drawing helpers. z separates layers so that nothing z-fights on the
// wall screen (draw order alone decides it in the full-screen view).
// ---------------------------------------------------------------------------
struct Colour { float r, g, b; };

const Colour WHITE  = { 0.93f, 0.94f, 0.96f };
const Colour GREY   = { 0.45f, 0.48f, 0.56f };
const Colour GRID   = { 0.17f, 0.19f, 0.25f };
const Colour GOLD   = { 0.95f, 0.76f, 0.32f };
const Colour CYAN   = { 0.25f, 0.78f, 0.90f };
const Colour GREEN  = { 0.35f, 0.85f, 0.48f };
const Colour RED    = { 0.92f, 0.38f, 0.36f };
const Colour PURPLE = { 0.66f, 0.52f, 0.95f };

const float Z_GRID = 0.10f, Z_SHAPE = 0.20f, Z_PIXEL = 0.30f, Z_LINE = 0.40f, Z_TEXT = 0.50f;

void use(const Colour& c) { glColor3f(c.r, c.g, c.b); }

void fillRect(double x, double y, double w, double h, const Colour& c, float z) {
    use(c);
    glBegin(GL_QUADS);
    glVertex3d(x, y, z);         glVertex3d(x + w, y, z);
    glVertex3d(x + w, y + h, z); glVertex3d(x, y + h, z);
    glEnd();
}

void line(double x0, double y0, double x1, double y1, const Colour& c, float width = 1.0f,
          float z = Z_LINE) {
    glLineWidth(width);
    use(c);
    glBegin(GL_LINES);
    glVertex3d(x0, y0, z);
    glVertex3d(x1, y1, z);
    glEnd();
}

void outline(const std::vector<Point>& pts, const Colour& c, float width = 1.0f, float z = Z_LINE) {
    if (pts.size() < 2) return;
    glLineWidth(width);
    use(c);
    glBegin(GL_LINE_LOOP);
    for (const Point& p : pts) glVertex3d(p.x, p.y, z);
    glEnd();
}

void frame(const Rect& r, const Colour& c, float width = 1.0f, float z = Z_LINE) {
    outline({{r.minX, r.minY}, {r.maxX, r.minY}, {r.maxX, r.maxY}, {r.minX, r.maxY}}, c, width, z);
}

void dot(Point p, const Colour& c, double r = 0.9) {
    fillRect(p.x - r, p.y - r, 2 * r, 2 * r, c, Z_LINE + 0.02f);
}

// Stroke-font text of the given capital height; shrinks to fit maxWidth.
void text(double x, double y, double height, const std::string& s, const Colour& c,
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

std::string fmt(const char* format, ...) {
    char buffer[128];
    va_list args;
    va_start(args, format);
    std::vsnprintf(buffer, sizeof(buffer), format, args);
    va_end(args);
    return buffer;
}

// ----- shared layout ----------------------------------------------------------
const double INFO_X = 104.0, INFO_W = 43.0;

void header(const std::string& title, const std::string& subtitle) {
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

// ----- pixel grid used by the raster exhibits ---------------------------------
const int GRID_W = 40, GRID_H = 30;
const double CELL = 2.4, GX = 4.0, GY = 9.0;

void drawGrid() {
    for (int i = 0; i <= GRID_W; ++i)
        line(GX + i * CELL, GY, GX + i * CELL, GY + GRID_H * CELL, GRID, 1.0f, Z_GRID);
    for (int j = 0; j <= GRID_H; ++j)
        line(GX, GY + j * CELL, GX + GRID_W * CELL, GY + j * CELL, GRID, 1.0f, Z_GRID);
}

void cell(int x, int y, const Colour& c, float z = Z_PIXEL) {
    if (x < 0 || y < 0 || x >= GRID_W || y >= GRID_H) return;
    fillRect(GX + x * CELL + 0.15, GY + y * CELL + 0.15, CELL - 0.3, CELL - 0.3, c, z);
}

Point cellCentre(int x, int y) {
    Point p = { GX + (x + 0.5) * CELL, GY + (y + 0.5) * CELL };
    return p;
}

bool toCell(float x, float y, Cell& out) {
    out.x = (int)std::floor((x - GX) / CELL);
    out.y = (int)std::floor((y - GY) / CELL);
    return out.x >= 0 && out.y >= 0 && out.x < GRID_W && out.y < GRID_H;
}

// ===========================================================================
// 1. Line drawing
// ===========================================================================
class LineExhibit : public Exhibit {
public:
    LineExhibit() : a{3, 4}, b{36, 23}, bresenham(true), nextIsA(true) { rebuild(); }

    void draw() const override {
        header("LINE DRAWING", bresenham ? "Bresenham: integer decision parameter"
                                         : "DDA: add a fixed increment, then round");
        drawGrid();
        const int shown = step();
        for (int i = 0; i < shown; ++i)
            cell(pixels[i].x, pixels[i].y, i == shown - 1 ? GOLD : CYAN);
        const Point p0 = cellCentre(a.x, a.y), p1 = cellCentre(b.x, b.y);
        line(p0.x, p0.y, p1.x, p1.y, WHITE, 1.5f);

        Info info;
        info.add(fmt("P0 (%d, %d)", a.x, a.y), GREEN);
        info.add(fmt("P1 (%d, %d)", b.x, b.y), GREEN);
        info.add(fmt("dx = %d  dy = %d", b.x - a.x, b.y - a.y));
        info.gap();
        info.add(fmt("pixel %d of %d", shown, (int)pixels.size()), GOLD);
        if (shown > 0) {
            const Pixel& p = pixels[shown - 1];
            info.add(fmt("plot (%d, %d)", p.x, p.y), GOLD);
            if (bresenham) {
                info.add(fmt("p = %.0f", p.d), GOLD);
                info.add(p.d >= 0 ? "p >= 0: step both axes" : "p < 0: step major axis");
            } else {
                info.add(fmt("exact value = %.2f", p.d), GOLD);
                info.add("round to nearest pixel");
            }
        }
    }

    const char* help() const override {
        return "CLICK: set P0, then P1    LEFT/RIGHT: DDA or Bresenham";
    }
    void cycle(int) override { bresenham = !bresenham; rebuild(); }
    void click(float x, float y) override {
        Cell c;
        if (!toCell(x, y, c)) return;
        (nextIsA ? a : b) = c;
        nextIsA = !nextIsA;
        rebuild();
    }

protected:
    int stepCount() const override { return (int)pixels.size(); }
    float stepsPerSecond() const override { return 8.0f; }

private:
    void rebuild() {
        pixels = bresenham ? algo::bresenhamLine(a.x, a.y, b.x, b.y)
                           : algo::ddaLine(a.x, a.y, b.x, b.y);
        restart();
    }
    Cell a, b;
    bool bresenham, nextIsA;
    std::vector<Pixel> pixels;
};

// ===========================================================================
// 2. Mid-point circle
// ===========================================================================
class CircleExhibit : public Exhibit {
public:
    CircleExhibit() : centre{20, 15}, radius(12) { rebuild(); }

    void draw() const override {
        header("MID-POINT CIRCLE", "Compute one octant, mirror it eight ways");
        drawGrid();
        const int shown = step();
        for (int i = 0; i < shown; ++i) {
            const int x = octant[i].x, y = octant[i].y;
            const Colour& c = i == shown - 1 ? GOLD : CYAN;
            const int sym[8][2] = {{x, y}, {-x, y}, {x, -y}, {-x, -y},
                                   {y, x}, {-y, x}, {y, -x}, {-y, -x}};
            for (int k = 0; k < 8; ++k)
                cell(centre.x + sym[k][0], centre.y + sym[k][1], k == 0 ? c : PURPLE,
                     k == 0 ? Z_PIXEL + 0.02f : Z_PIXEL);
        }
        cell(centre.x, centre.y, GREEN);

        Info info;
        info.add(fmt("centre (%d, %d)", centre.x, centre.y), GREEN);
        info.add(fmt("radius r = %d", radius), GREEN);
        info.add(fmt("start p = 1 - r = %d", 1 - radius));
        info.gap();
        info.add(fmt("step %d of %d", shown, (int)octant.size()), GOLD);
        if (shown > 0) {
            const Pixel& p = octant[shown - 1];
            info.add(fmt("(x, y) = (%d, %d)", p.x, p.y), GOLD);
            info.add(fmt("p = %.0f", p.d), GOLD);
            info.add(p.d < 0 ? "p < 0: keep y" : "p >= 0: y = y - 1");
        }
    }

    const char* help() const override { return "CLICK: move centre    UP/DOWN: radius"; }
    void adjust(int dir) override {
        radius = std::max(2, std::min(14, radius + dir));
        rebuild();
    }
    void click(float x, float y) override {
        Cell c;
        if (!toCell(x, y, c)) return;
        centre = c;
        restart();
    }

protected:
    int stepCount() const override { return (int)octant.size(); }
    float stepsPerSecond() const override { return 3.0f; }

private:
    void rebuild() { octant = algo::midpointOctant(radius); restart(); }
    Cell centre;
    int radius;
    std::vector<Pixel> octant;
};

// ===========================================================================
// 3. Polygon filling
// ===========================================================================
class FillExhibit : public Exhibit {
    enum { EMPTY = 0, OUTLINE = 1, BAR = 2, FILLED = 3 };
    enum Mode { SCANLINE, BOUNDARY, FLOOD };

public:
    FillExhibit() : mode(SCANLINE), seed{12, 9}, grid(GRID_W * GRID_H, EMPTY) {
        polygon = {{6, 3}, {33, 6}, {30, 26}, {20, 17}, {8, 25}};
        for (size_t i = 0; i < polygon.size(); ++i)
            paint(polygon[i], polygon[(i + 1) % polygon.size()], OUTLINE);
        // A second colour inside the shape shows how the two seed fills differ.
        paint({18, 9}, {26, 13}, BAR);
        rebuild();
    }

    void draw() const override {
        const char* names[3] = { "Scan-line fill: pair up edge crossings",
                                 "Boundary fill: stop only at the boundary colour",
                                 "Flood fill: replace the seed's old colour" };
        header("FILLED AREA PRIMITIVES", names[mode]);
        drawGrid();

        for (int y = 0; y < GRID_H; ++y)
            for (int x = 0; x < GRID_W; ++x) {
                const int c = grid[y * GRID_W + x];
                if (c == OUTLINE) cell(x, y, WHITE);
                if (c == BAR && mode != SCANLINE) cell(x, y, RED);
            }

        const int shown = step();
        for (int i = 0; i < shown; ++i)
            cell(order[i].x, order[i].y, i == shown - 1 ? GOLD : CYAN, Z_PIXEL + 0.03f);

        Info info;
        if (mode == SCANLINE) {
            info.add("for each row y:");
            info.add(" find edge crossings");
            info.add(" sort them by x");
            info.add(" fill between pairs");
            info.gap();
            if (shown > 0) {
                const int y = order[shown - 1].y;
                const double sy = GY + (y + 0.5) * CELL;
                line(GX, sy, GX + GRID_W * CELL, sy, GOLD, 1.5f);
                info.add(fmt("scan line y = %d", y), GOLD);
            }
        } else {
            cell(seed.x, seed.y, GREEN, Z_PIXEL + 0.06f);
            info.add(fmt("seed (%d, %d)", seed.x, seed.y), GREEN);
            info.add("4-connected, using a stack");
            info.gap();
            info.add("white: boundary colour");
            info.add("red: a different colour", RED);
            info.add(mode == BOUNDARY ? "red gets painted over" : "red is left alone", GOLD);
        }
        info.gap();
        info.add(fmt("filled %d of %d", shown, (int)order.size()), CYAN);
    }

    const char* help() const override {
        return "LEFT/RIGHT: method    CLICK: set seed (seed fills)";
    }
    void cycle(int dir) override { mode = (Mode)((mode + dir + 3) % 3); rebuild(); }
    void click(float x, float y) override {
        Cell c;
        if (mode == SCANLINE || !toCell(x, y, c) || grid[c.y * GRID_W + c.x] != EMPTY) return;
        seed = c;
        rebuild();
    }

protected:
    int stepCount() const override { return (int)order.size(); }
    float stepsPerSecond() const override { return 70.0f; }

private:
    void paint(Cell a, Cell b, int colour) {
        for (const Pixel& p : algo::bresenhamLine(a.x, a.y, b.x, b.y))
            grid[p.y * GRID_W + p.x] = colour;
    }
    void rebuild() {
        if (mode == SCANLINE)      order = algo::scanlineFill(polygon, GRID_W, GRID_H);
        else if (mode == BOUNDARY) order = algo::boundaryFill(grid, GRID_W, GRID_H, seed, FILLED, OUTLINE);
        else                       order = algo::floodFill(grid, GRID_W, GRID_H, seed, FILLED);
        restart();
    }
    Mode mode;
    Cell seed;
    std::vector<int> grid;
    std::vector<Cell> polygon, order;
};

// ----- shared by the clipping exhibits ---------------------------------------
const Rect CLIP_WINDOW = { 28.0, 27.0, 76.0, 63.0 };
const Rect DRAW_AREA   = { 4.0, 9.0, 100.0, 81.0 };

bool insideArea(float x, float y) {
    return x >= DRAW_AREA.minX && x <= DRAW_AREA.maxX && y >= DRAW_AREA.minY && y <= DRAW_AREA.maxY;
}

void drawClipRegions() {
    const Rect& w = CLIP_WINDOW;
    frame(DRAW_AREA, GRID, 1.0f, Z_GRID);
    line(w.minX, DRAW_AREA.minY, w.minX, DRAW_AREA.maxY, GRID, 1.0f, Z_GRID);
    line(w.maxX, DRAW_AREA.minY, w.maxX, DRAW_AREA.maxY, GRID, 1.0f, Z_GRID);
    line(DRAW_AREA.minX, w.minY, DRAW_AREA.maxX, w.minY, GRID, 1.0f, Z_GRID);
    line(DRAW_AREA.minX, w.maxY, DRAW_AREA.maxX, w.maxY, GRID, 1.0f, Z_GRID);
    frame(w, WHITE, 2.0f, Z_SHAPE);
}

// ===========================================================================
// 4. Line clipping
// ===========================================================================
class LineClipExhibit : public Exhibit {
public:
    LineClipExhibit() : a{10, 18}, b{94, 74}, liang(false), nextIsA(true) { rebuild(); }

    void draw() const override {
        header("LINE CLIPPING", liang ? "Liang-Barsky: narrow the parameter range u1..u2"
                                      : "Cohen-Sutherland: 4-bit region outcodes");
        drawClipRegions();
        if (!liang) {
            const double xs[3] = { 12.0, 48.0, 84.0 }, ys[3] = { 17.0, 44.0, 71.0 };
            const int col[3] = { algo::LEFT, 0, algo::RIGHT };
            const int row[3] = { algo::BOTTOM, 0, algo::TOP };
            for (int i = 0; i < 3; ++i)
                for (int j = 0; j < 3; ++j)
                    text(xs[i], ys[j], 2.4, algo::outCodeBits(col[i] | row[j]), GREY);
        }

        const int shown = std::min(step(), (int)clip.steps.size() - 1);
        const algo::ClipStep& s = clip.steps[shown];
        const bool done = shown == (int)clip.steps.size() - 1;

        line(a.x, a.y, b.x, b.y, RED, 1.5f, Z_PIXEL);
        const Colour& c = done ? (clip.accepted ? GREEN : RED) : GOLD;
        if (!done || clip.accepted) {
            line(s.a.x, s.a.y, s.b.x, s.b.y, c, 4.0f);
            dot(s.a, c);
            dot(s.b, c);
        }
        dot(a, WHITE, 0.7);
        dot(b, WHITE, 0.7);
        text(a.x + 1.5, a.y - 3.5, 2.6, "P0", WHITE);
        text(b.x + 1.5, b.y + 1.5, 2.6, "P1", WHITE);

        Info info;
        info.add(fmt("step %d of %d", shown + 1, (int)clip.steps.size()), CYAN);
        info.gap();
        for (const std::string& note : s.notes) info.add(note, GOLD);
    }

    const char* help() const override {
        return "CLICK: set P0, then P1    LEFT/RIGHT: algorithm";
    }
    void cycle(int) override { liang = !liang; rebuild(); }
    void click(float x, float y) override {
        if (!insideArea(x, y)) return;
        Point& p = nextIsA ? a : b;
        p.x = x;
        p.y = y;
        nextIsA = !nextIsA;
        rebuild();
    }

protected:
    int stepCount() const override { return (int)clip.steps.size() - 1; }
    float stepsPerSecond() const override { return 0.8f; }

private:
    void rebuild() {
        clip = liang ? algo::liangBarsky(a, b, CLIP_WINDOW)
                     : algo::cohenSutherland(a, b, CLIP_WINDOW);
        restart();
    }
    Point a, b;
    bool liang, nextIsA;
    algo::LineClip clip;
};

// ===========================================================================
// 5. Polygon clipping
// ===========================================================================
class PolygonClipExhibit : public Exhibit {
public:
    PolygonClipExhibit() : centre{34, 50}, shape(0) { rebuild(); }

    void draw() const override {
        header("POLYGON CLIPPING", "Sutherland-Hodgman: clip against one edge at a time");
        drawClipRegions();

        const int shown = step();
        outline(stages[0], RED, 1.0f, Z_PIXEL);
        if (shown > 1) outline(stages[shown - 1], GREY, 1.5f, Z_PIXEL + 0.03f);
        if (shown > 0) {
            outline(stages[shown], shown == 4 ? GREEN : GOLD, 3.5f);
            for (const Point& p : stages[shown]) dot(p, WHITE, 0.6);

            const Rect& w = CLIP_WINDOW;
            const int e = shown - 1; // edge used for this stage
            if (e < 2) {
                const double x = e == 0 ? w.minX : w.maxX;
                line(x, DRAW_AREA.minY, x, DRAW_AREA.maxY, CYAN, 2.0f, Z_SHAPE + 0.03f);
            } else {
                const double y = e == 2 ? w.minY : w.maxY;
                line(DRAW_AREA.minX, y, DRAW_AREA.maxX, y, CYAN, 2.0f, Z_SHAPE + 0.03f);
            }
        }

        const char* names[5] = { "input polygon", "after LEFT edge", "after RIGHT edge",
                                 "after BOTTOM edge", "after TOP edge" };
        Info info;
        info.add(names[shown], GOLD);
        info.add(fmt("vertices: %d", (int)stages[shown].size()), GOLD);
        info.gap();
        info.add("each edge S -> E:");
        info.add("in  -> in : keep E");
        info.add("in  -> out: keep I");
        info.add("out -> in : keep I, E");
        info.add("out -> out: keep none");
        info.add("(I = intersection)", GREY);
    }

    const char* help() const override { return "CLICK: move polygon    LEFT/RIGHT: shape"; }
    void cycle(int dir) override { shape = (shape + dir + 3) % 3; rebuild(); }
    void click(float x, float y) override {
        if (!insideArea(x, y)) return;
        centre.x = x;
        centre.y = y;
        rebuild();
    }

protected:
    int stepCount() const override { return 4; }
    float stepsPerSecond() const override { return 0.7f; }

private:
    void rebuild() {
        static const std::vector<Point> shapes[3] = {
            { {-22, -16}, {20, -10}, {2, 24} },                                 // triangle
            { {-24, 0}, {-6, 6}, {0, 24}, {7, 6}, {24, 0}, {7, -6}, {0, -24}, {-6, -6} }, // star
            { {-20, -20}, {22, -18}, {22, 20}, {4, -2}, {-20, 20} }             // concave
        };
        std::vector<Point> poly = shapes[shape];
        for (Point& p : poly) { p.x += centre.x; p.y += centre.y; }
        stages = algo::sutherlandHodgman(poly, CLIP_WINDOW);
        restart();
    }
    Point centre;
    int shape;
    std::vector<std::vector<Point> > stages;
};

// ===========================================================================
// 6. 2-D transformations
// ===========================================================================
class TransformExhibit : public Exhibit {
    enum { TRANSLATE, SCALE, ROTATE, REFLECT, SHEAR, COMPOSITE, COUNT };
    static const int FRAMES = 60;

public:
    TransformExhibit() : mode(TRANSLATE), pivot{2.5, 2.5} {}

    void draw() const override {
        const char* names[COUNT] = { "Translation by (-7, 2)", "Scaling by (1.6, 1.5)",
                                     "Rotation by 90 degrees", "Reflection about the x axis",
                                     "Shear along x, shx = 1",
                                     "Composite: rotate 90 degrees about a pivot" };
        header("2-D TRANSFORMATIONS", names[mode]);

        // Coordinate plane: 1 unit = UNIT canvas units, origin at (OX, OY).
        for (int i = -9; i <= 9; ++i)
            line(OX + i * UNIT, DRAW_AREA.minY, OX + i * UNIT, DRAW_AREA.maxY,
                 i == 0 ? GREY : GRID, 1.0f, Z_GRID);
        for (int j = -7; j <= 7; ++j)
            line(DRAW_AREA.minX, OY + j * UNIT, DRAW_AREA.maxX, OY + j * UNIT,
                 j == 0 ? GREY : GRID, 1.0f, Z_GRID);

        const std::vector<Point> house = { {1, 1}, {4, 1}, {4, 3}, {2.5, 4.5}, {1, 3} };
        const double t = (double)step() / FRAMES;
        const algo::Mat3 m = matrix(t);

        std::vector<Point> before, after;
        for (const Point& p : house) {
            before.push_back(toCanvas(p));
            after.push_back(toCanvas(algo::transform(m, p)));
        }
        outline(before, GREY, 1.5f, Z_PIXEL);
        outline(after, GOLD, 3.5f);
        for (const Point& p : after) dot(p, WHITE, 0.6);
        if (mode == COMPOSITE) {
            dot(toCanvas(pivot), GREEN, 1.2);
            text(toCanvas(pivot).x + 2, toCanvas(pivot).y - 1, 2.6, "pivot", GREEN);
        }

        Info info;
        info.add("P' = M P", CYAN);
        info.add("homogeneous matrix M:");
        for (int r = 0; r < 3; ++r)
            info.add(fmt("%6.2f %6.2f %6.2f", clean(m.m[r][0]), clean(m.m[r][1]),
                         clean(m.m[r][2])), GOLD);
        info.gap();
        const algo::Point q = algo::transform(m, house[0]);
        info.add("vertex (1, 1) maps to");
        info.add(fmt("(%.2f, %.2f)", clean(q.x), clean(q.y)), GOLD);
        if (mode == COMPOSITE) {
            info.gap();
            info.add("M = T(p) R T(-p)", CYAN);
            info.add(fmt("p = (%.1f, %.1f)", pivot.x, pivot.y), GREEN);
        }
    }

    const char* help() const override {
        return "LEFT/RIGHT: transformation    CLICK: set pivot (composite)";
    }
    void cycle(int dir) override { mode = (mode + dir + COUNT) % COUNT; restart(); }
    void click(float x, float y) override {
        if (mode != COMPOSITE || !insideArea(x, y)) return;
        pivot.x = std::floor((x - OX) / UNIT * 2.0 + 0.5) / 2.0; // snap to half units
        pivot.y = std::floor((y - OY) / UNIT * 2.0 + 0.5) / 2.0;
        restart();
    }

protected:
    int stepCount() const override { return FRAMES; }
    float stepsPerSecond() const override { return 30.0f; }

private:
    static constexpr double UNIT = 5.0, OX = 52.0, OY = 45.0;

    static Point toCanvas(Point p) {
        Point r = { OX + p.x * UNIT, OY + p.y * UNIT };
        return r;
    }
    static double clean(double v) { return std::fabs(v) < 0.005 ? 0.0 : v; } // no "-0.00"

    // t runs 0 -> 1, going from the identity to the full transformation.
    algo::Mat3 matrix(double t) const {
        switch (mode) {
            case TRANSLATE: return algo::translation(-7 * t, 2 * t);
            case SCALE:     return algo::scaling(1 + 0.6 * t, 1 + 0.5 * t);
            case ROTATE:    return algo::rotation(90 * t);
            case REFLECT:   return algo::scaling(1, 1 - 2 * t);
            case SHEAR:     return algo::shearX(t);
            default:
                return algo::multiply(algo::translation(pivot.x, pivot.y),
                       algo::multiply(algo::rotation(90 * t),
                                      algo::translation(-pivot.x, -pivot.y)));
        }
    }

    int mode;
    Point pivot;
};
constexpr double TransformExhibit::UNIT;
constexpr double TransformExhibit::OX;
constexpr double TransformExhibit::OY;

// ===========================================================================
// 7. Window-to-viewport mapping
// ===========================================================================
class ViewportExhibit : public Exhibit {
public:
    ViewportExhibit() : centre{26, 40}, halfW(14) {}

    void draw() const override {
        header("2-D VIEWING PIPELINE", "Map a window in the world onto a viewport");

        const Rect world = { 4, 14, 52, 74 };
        const Rect view  = { 57, 22, 99, 66 };
        const Rect window = currentWindow();
        text(world.minX, 77, 2.6, "WORLD COORDINATES", GREY);
        text(view.minX, 69, 2.6, "VIEWPORT", GREY);
        frame(world, GRID, 1.0f, Z_GRID);
        frame(view, CYAN, 2.0f, Z_SHAPE);
        frame(window, GREEN, 2.0f, Z_LINE + 0.03f);

        // Scene made of line segments: a house, a tree and a sun.
        static const double scene[][4] = {
            {12, 22, 32, 22}, {32, 22, 32, 40}, {32, 40, 12, 40}, {12, 40, 12, 22},
            {10, 40, 22, 52}, {22, 52, 34, 40}, {19, 22, 19, 31}, {19, 31, 25, 31},
            {25, 31, 25, 22}, {42, 22, 42, 32}, {36, 32, 48, 32}, {48, 32, 42, 46},
            {42, 46, 36, 32}, {40, 60, 46, 60}, {46, 60, 46, 66}, {46, 66, 40, 66},
            {40, 66, 40, 60}, {6, 18, 50, 18}
        };
        for (const auto& s : scene) {
            const Point a = { s[0], s[1] }, b = { s[2], s[3] };
            line(a.x, a.y, b.x, b.y, WHITE, 1.5f, Z_PIXEL);
            // Clip to the window first, then map what is left into the viewport.
            const algo::LineClip c = algo::cohenSutherland(a, b, window);
            if (!c.accepted) continue;
            const Point va = algo::windowToViewport(c.a, window, view);
            const Point vb = algo::windowToViewport(c.b, window, view);
            line(va.x, va.y, vb.x, vb.y, GOLD, 2.5f);
        }

        const double sx = (view.maxX - view.minX) / (window.maxX - window.minX);
        const double sy = (view.maxY - view.minY) / (window.maxY - window.minY);
        Info info;
        info.add("1. clip to window", GREEN);
        info.add("2. translate and scale", CYAN);
        info.gap();
        info.add("xv = xvmin +");
        info.add("  (xw - xwmin) * sx");
        info.add("yv = yvmin +");
        info.add("  (yw - ywmin) * sy");
        info.gap();
        info.add(fmt("sx = %.2f", sx), GOLD);
        info.add(fmt("sy = %.2f", sy), GOLD);
        info.add("smaller window", GREY);
        info.add("= zoom in", GREY);
    }

    const char* help() const override { return "CLICK: move window    UP/DOWN: zoom"; }
    void adjust(int dir) override { halfW = std::max(6.0, std::min(22.0, halfW - 2.0 * dir)); }
    void click(float x, float y) override {
        if (x < 4 || x > 52 || y < 14 || y > 74) return;
        centre.x = x;
        centre.y = y;
    }

protected:
    int stepCount() const override { return 1; }
    float stepsPerSecond() const override { return 1.0f; }

private:
    Rect currentWindow() const {
        const double halfH = halfW * 44.0 / 42.0; // same aspect ratio as the viewport
        Rect r = { centre.x - halfW, centre.y - halfH, centre.x + halfW, centre.y + halfH };
        return r;
    }
    Point centre;
    double halfW;
};

} // namespace

std::vector<std::unique_ptr<Exhibit> > createExhibits() {
    std::vector<std::unique_ptr<Exhibit> > v;
    v.emplace_back(new LineExhibit());
    v.emplace_back(new CircleExhibit());
    v.emplace_back(new FillExhibit());
    v.emplace_back(new LineClipExhibit());
    v.emplace_back(new PolygonClipExhibit());
    v.emplace_back(new TransformExhibit());
    v.emplace_back(new ViewportExhibit());
    return v;
}
