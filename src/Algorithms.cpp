#include "Algorithms.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>

namespace algo {

namespace {
const double DEG_TO_RAD = 3.14159265358979323846 / 180.0;

std::string format(const char* fmt, double a, double b = 0.0, double c = 0.0) {
    char buffer[96];
    std::snprintf(buffer, sizeof(buffer), fmt, a, b, c);
    return buffer;
}
} // namespace

// ---------------------------------------------------------------------------
// Line and circle drawing
// ---------------------------------------------------------------------------
std::vector<Pixel> ddaLine(int x0, int y0, int x1, int y1) {
    std::vector<Pixel> out;
    const int dx = x1 - x0, dy = y1 - y0;
    const int steps = std::max(std::abs(dx), std::abs(dy));
    if (steps == 0) {
        out.push_back({x0, y0, (double)y0});
        return out;
    }
    // Move one pixel along the longer axis and a fraction along the other.
    const double xInc = (double)dx / steps, yInc = (double)dy / steps;
    const bool steep = std::abs(dy) > std::abs(dx);
    for (int i = 0; i <= steps; ++i) {
        const double x = x0 + xInc * i, y = y0 + yInc * i;
        out.push_back({(int)std::floor(x + 0.5), (int)std::floor(y + 0.5), steep ? x : y});
    }
    return out;
}

std::vector<Pixel> bresenhamLine(int x0, int y0, int x1, int y1) {
    std::vector<Pixel> out;
    int dx = std::abs(x1 - x0), dy = std::abs(y1 - y0);
    const int sx = x1 >= x0 ? 1 : -1, sy = y1 >= y0 ? 1 : -1;
    const bool steep = dy > dx;
    if (steep) std::swap(dx, dy); // dx is now the major axis in every octant

    int p = 2 * dy - dx; // initial decision parameter
    int x = x0, y = y0;
    for (int i = 0; i <= dx; ++i) {
        out.push_back({x, y, (double)p});
        if (p >= 0) { // step along the minor axis too
            if (steep) x += sx; else y += sy;
            p -= 2 * dx;
        }
        if (steep) y += sy; else x += sx;
        p += 2 * dy;
    }
    return out;
}

std::vector<Pixel> midpointOctant(int r) {
    std::vector<Pixel> out;
    int x = 0, y = r;
    int p = 1 - r; // decision parameter at the first midpoint
    while (x <= y) {
        out.push_back({x, y, (double)p});
        ++x;
        if (p < 0) {
            p += 2 * x + 1;           // midpoint inside the circle: keep y
        } else {
            --y;
            p += 2 * x + 1 - 2 * y;   // midpoint outside: step y inwards
        }
    }
    return out;
}

// ---------------------------------------------------------------------------
// Area filling
// ---------------------------------------------------------------------------
std::vector<Cell> scanlineFill(const std::vector<Cell>& polygon, int width, int height) {
    std::vector<Cell> out;
    const size_t n = polygon.size();
    if (n < 3) return out;

    for (int y = 0; y < height; ++y) {
        std::vector<double> xs;
        for (size_t i = 0; i < n; ++i) {
            const Cell a = polygon[i], b = polygon[(i + 1) % n];
            // Half-open rule: an edge owns its lower end but not its upper end,
            // so a shared vertex is counted correctly. Horizontal edges never match.
            if ((a.y <= y && y < b.y) || (b.y <= y && y < a.y))
                xs.push_back(a.x + (double)(y - a.y) * (b.x - a.x) / (b.y - a.y));
        }
        std::sort(xs.begin(), xs.end());
        for (size_t i = 0; i + 1 < xs.size(); i += 2) {
            const int from = std::max(0, (int)std::ceil(xs[i]));
            const int to = std::min(width - 1, (int)std::floor(xs[i + 1]));
            for (int x = from; x <= to; ++x) out.push_back({x, y});
        }
    }
    return out;
}

namespace {
template <typename ShouldFill>
std::vector<Cell> stackFill(std::vector<int>& grid, int width, int height,
                            Cell seed, int fillColour, ShouldFill shouldFill) {
    std::vector<Cell> out;
    std::vector<Cell> stack(1, seed);
    while (!stack.empty()) {
        const Cell c = stack.back();
        stack.pop_back();
        if (c.x < 0 || c.y < 0 || c.x >= width || c.y >= height) continue;
        int& colour = grid[c.y * width + c.x];
        if (!shouldFill(colour)) continue;
        colour = fillColour;
        out.push_back(c);
        stack.push_back({c.x, c.y - 1});
        stack.push_back({c.x - 1, c.y});
        stack.push_back({c.x, c.y + 1});
        stack.push_back({c.x + 1, c.y});
    }
    return out;
}
} // namespace

std::vector<Cell> boundaryFill(std::vector<int> grid, int width, int height,
                               Cell seed, int fillColour, int boundaryColour) {
    return stackFill(grid, width, height, seed, fillColour,
                     [=](int c) { return c != boundaryColour && c != fillColour; });
}

std::vector<Cell> floodFill(std::vector<int> grid, int width, int height,
                            Cell seed, int fillColour) {
    if (seed.x < 0 || seed.y < 0 || seed.x >= width || seed.y >= height)
        return std::vector<Cell>();
    const int oldColour = grid[seed.y * width + seed.x];
    if (oldColour == fillColour) return std::vector<Cell>();
    return stackFill(grid, width, height, seed, fillColour,
                     [=](int c) { return c == oldColour; });
}

// ---------------------------------------------------------------------------
// Line clipping
// ---------------------------------------------------------------------------
int outCode(Point p, const Rect& w) {
    int code = 0;
    if (p.x < w.minX) code |= LEFT;
    else if (p.x > w.maxX) code |= RIGHT;
    if (p.y < w.minY) code |= BOTTOM;
    else if (p.y > w.maxY) code |= TOP;
    return code;
}

std::string outCodeBits(int code) {
    std::string s = "0000";
    if (code & TOP) s[0] = '1';
    if (code & BOTTOM) s[1] = '1';
    if (code & RIGHT) s[2] = '1';
    if (code & LEFT) s[3] = '1';
    return s;
}

LineClip cohenSutherland(Point a, Point b, const Rect& w) {
    LineClip result;
    result.accepted = false;

    int codeA = outCode(a, w), codeB = outCode(b, w);
    result.steps.push_back({a, b, {"Outcodes (TBRL):", "P0 = " + outCodeBits(codeA),
                                   "P1 = " + outCodeBits(codeB)}});

    // Each pass removes one outside bit, so this ends after at most 4 cuts.
    for (int pass = 0; pass < 8; ++pass) {
        if ((codeA | codeB) == 0) {
            result.accepted = true;
            result.steps.push_back({a, b, {"P0 | P1 = 0000", "Both inside:", "ACCEPT"}});
            break;
        }
        if (codeA & codeB) {
            result.steps.push_back({a, b, {"P0 & P1 = " + outCodeBits(codeA & codeB),
                                           "Same outside region:", "REJECT"}});
            break;
        }

        const int out = codeA ? codeA : codeB;
        Point p;
        const char* edge;
        if (out & TOP) {
            p.x = a.x + (b.x - a.x) * (w.maxY - a.y) / (b.y - a.y);
            p.y = w.maxY;
            edge = "TOP";
        } else if (out & BOTTOM) {
            p.x = a.x + (b.x - a.x) * (w.minY - a.y) / (b.y - a.y);
            p.y = w.minY;
            edge = "BOTTOM";
        } else if (out & RIGHT) {
            p.y = a.y + (b.y - a.y) * (w.maxX - a.x) / (b.x - a.x);
            p.x = w.maxX;
            edge = "RIGHT";
        } else {
            p.y = a.y + (b.y - a.y) * (w.minX - a.x) / (b.x - a.x);
            p.x = w.minX;
            edge = "LEFT";
        }

        const bool movedA = (out == codeA);
        if (movedA) { a = p; codeA = outCode(a, w); }
        else        { b = p; codeB = outCode(b, w); }

        result.steps.push_back({a, b, {std::string(movedA ? "Move P0" : "Move P1") + " to " + edge,
                                       format("new point (%.1f, %.1f)", p.x, p.y),
                                       "new code " + outCodeBits(movedA ? codeA : codeB)}});
    }

    result.a = a;
    result.b = b;
    return result;
}

LineClip liangBarsky(Point a, Point b, const Rect& w) {
    LineClip result;
    result.accepted = false;
    result.a = a;
    result.b = b;

    const double dx = b.x - a.x, dy = b.y - a.y;
    const double p[4] = { -dx, dx, -dy, dy };
    const double q[4] = { a.x - w.minX, w.maxX - a.x, a.y - w.minY, w.maxY - a.y };
    const char* edge[4] = { "LEFT", "RIGHT", "BOTTOM", "TOP" };
    double u1 = 0.0, u2 = 1.0; // visible part of the parameter range

    auto at = [&](double u) { Point r = { a.x + u * dx, a.y + u * dy }; return r; };

    result.steps.push_back({a, b, {"P(u) = P0 + u (P1 - P0)", "start: u1 = 0, u2 = 1"}});

    for (int k = 0; k < 4; ++k) {
        bool reject = false;
        std::vector<std::string> notes;
        notes.push_back(std::string(edge[k]) + " edge");
        notes.push_back(format("p = %.1f  q = %.1f", p[k], q[k]));

        if (p[k] == 0.0) {
            reject = q[k] < 0.0; // parallel to this edge and outside it
            notes.push_back("parallel to edge");
        } else {
            const double r = q[k] / p[k];
            notes.push_back(format("r = q / p = %.3f", r));
            if (p[k] < 0.0) u1 = std::max(u1, r); // entering
            else            u2 = std::min(u2, r); // leaving
            reject = u1 > u2;
        }
        notes.push_back(format("u1 = %.3f  u2 = %.3f", u1, u2));

        if (reject) {
            notes.push_back("REJECT");
            result.steps.push_back({a, b, notes});
            return result;
        }
        result.steps.push_back({at(u1), at(u2), notes});
    }

    result.accepted = true;
    result.a = at(u1);
    result.b = at(u2);
    result.steps.push_back({result.a, result.b, {"u1 <= u2:", "ACCEPT"}});
    return result;
}

// ---------------------------------------------------------------------------
// Polygon clipping
// ---------------------------------------------------------------------------
std::vector<std::vector<Point> > sutherlandHodgman(const std::vector<Point>& polygon,
                                                   const Rect& w) {
    std::vector<std::vector<Point> > stages(1, polygon);

    for (int edge = 0; edge < 4; ++edge) { // left, right, bottom, top
        const std::vector<Point>& in = stages.back();
        std::vector<Point> out;

        auto inside = [&](Point p) {
            switch (edge) {
                case 0:  return p.x >= w.minX;
                case 1:  return p.x <= w.maxX;
                case 2:  return p.y >= w.minY;
                default: return p.y <= w.maxY;
            }
        };
        auto cross = [&](Point s, Point e) {
            Point r;
            if (edge < 2) {
                r.x = edge == 0 ? w.minX : w.maxX;
                r.y = s.y + (e.y - s.y) * (r.x - s.x) / (e.x - s.x);
            } else {
                r.y = edge == 2 ? w.minY : w.maxY;
                r.x = s.x + (e.x - s.x) * (r.y - s.y) / (e.y - s.y);
            }
            return r;
        };

        for (size_t i = 0; i < in.size(); ++i) {
            const Point s = in[(i + in.size() - 1) % in.size()], e = in[i];
            if (inside(e)) {
                if (!inside(s)) out.push_back(cross(s, e)); // out -> in
                out.push_back(e);
            } else if (inside(s)) {
                out.push_back(cross(s, e));                 // in -> out
            }
        }
        stages.push_back(out);
    }
    return stages;
}

// ---------------------------------------------------------------------------
// 2-D transformations
// ---------------------------------------------------------------------------
Mat3 identity() {
    Mat3 r = {{{1, 0, 0}, {0, 1, 0}, {0, 0, 1}}};
    return r;
}

Mat3 translation(double tx, double ty) {
    Mat3 r = identity();
    r.m[0][2] = tx;
    r.m[1][2] = ty;
    return r;
}

Mat3 scaling(double sx, double sy) {
    Mat3 r = identity();
    r.m[0][0] = sx;
    r.m[1][1] = sy;
    return r;
}

Mat3 rotation(double degrees) {
    const double c = std::cos(degrees * DEG_TO_RAD), s = std::sin(degrees * DEG_TO_RAD);
    Mat3 r = identity();
    r.m[0][0] = c; r.m[0][1] = -s;
    r.m[1][0] = s; r.m[1][1] = c;
    return r;
}

Mat3 shearX(double shx) {
    Mat3 r = identity();
    r.m[0][1] = shx;
    return r;
}

Mat3 multiply(const Mat3& a, const Mat3& b) {
    Mat3 r;
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j)
            r.m[i][j] = a.m[i][0] * b.m[0][j] + a.m[i][1] * b.m[1][j] + a.m[i][2] * b.m[2][j];
    return r;
}

Point transform(const Mat3& m, Point p) {
    Point r = { m.m[0][0] * p.x + m.m[0][1] * p.y + m.m[0][2],
                m.m[1][0] * p.x + m.m[1][1] * p.y + m.m[1][2] };
    return r;
}

// ---------------------------------------------------------------------------
// Window-to-viewport mapping
// ---------------------------------------------------------------------------
Point windowToViewport(Point p, const Rect& w, const Rect& v) {
    const double sx = (v.maxX - v.minX) / (w.maxX - w.minX);
    const double sy = (v.maxY - v.minY) / (w.maxY - w.minY);
    Point r = { v.minX + (p.x - w.minX) * sx, v.minY + (p.y - w.minY) * sy };
    return r;
}

} // namespace algo
