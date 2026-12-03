#include "Visibility.h"

#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <functional>

namespace algo {

namespace {

std::string fmt(const char* format, ...) {
    char buffer[160];
    va_list args;
    va_start(args, format);
    std::vsnprintf(buffer, sizeof(buffer), format, args);
    va_end(args);
    return buffer;
}

std::string str(Point3 p) { return fmt("(%.2f, %.2f, %.2f)", p.x, p.y, p.z); }

Point3 lerp(Point3 a, Point3 b, double t) {
    return { a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, a.z + (b.z - a.z) * t };
}

} // namespace

// =================================================================================
// 3-D clipping
// =================================================================================
int outCode3(Point3 p, const Box3& v) {
    int code = 0;
    if (p.x < v.minX) code |= LEFT3;
    else if (p.x > v.maxX) code |= RIGHT3;
    if (p.y < v.minY) code |= BOTTOM3;
    else if (p.y > v.maxY) code |= TOP3;
    if (p.z < v.minZ) code |= NEAR3;
    else if (p.z > v.maxZ) code |= FAR3;
    return code;
}

std::string outCode3Bits(int code) {
    std::string s;
    for (int bit = 5; bit >= 0; --bit) s += (code >> bit) & 1 ? '1' : '0';
    return s;
}

LineClip3 cohenSutherland3D(Point3 a, Point3 b, const Box3& v) {
    LineClip3 result;
    result.accepted = false;
    int codeA = outCode3(a, v), codeB = outCode3(b, v);
    result.steps.push_back({ a, b, { "Outcodes (FNTBRL):", "P0 = " + outCode3Bits(codeA),
                                     "P1 = " + outCode3Bits(codeB) } });

    // Each cut clears one outside bit, so at most six cuts are needed.
    for (int pass = 0; pass < 12; ++pass) {
        if ((codeA | codeB) == 0) {
            result.accepted = true;
            result.steps.push_back({ a, b, { "P0 | P1 = 000000", "Both inside:", "ACCEPT" } });
            break;
        }
        if (codeA & codeB) {
            result.steps.push_back({ a, b, { "P0 & P1 = " + outCode3Bits(codeA & codeB),
                                             "Both outside one face:", "REJECT" } });
            break;
        }
        const int out = codeA ? codeA : codeB;
        Point3 p0 = a, p1 = b;
        double t = 0.0;
        const char* face;
        // Intersection with a face plane, from the parametric line P0 + t (P1 - P0)
        if (out & TOP3)         { t = (v.maxY - p0.y) / (p1.y - p0.y); face = "TOP (y = ymax)"; }
        else if (out & BOTTOM3) { t = (v.minY - p0.y) / (p1.y - p0.y); face = "BOTTOM (y = ymin)"; }
        else if (out & RIGHT3)  { t = (v.maxX - p0.x) / (p1.x - p0.x); face = "RIGHT (x = xmax)"; }
        else if (out & LEFT3)   { t = (v.minX - p0.x) / (p1.x - p0.x); face = "LEFT (x = xmin)"; }
        else if (out & FAR3)    { t = (v.maxZ - p0.z) / (p1.z - p0.z); face = "FAR (z = zmax)"; }
        else                    { t = (v.minZ - p0.z) / (p1.z - p0.z); face = "NEAR (z = zmin)"; }
        Point3 p = lerp(p0, p1, t);
        // Snap the coordinate that lies on the plane, against rounding
        if (out & (TOP3 | BOTTOM3)) p.y = (out & TOP3) ? v.maxY : v.minY;
        else if (out & (RIGHT3 | LEFT3)) p.x = (out & RIGHT3) ? v.maxX : v.minX;
        else p.z = (out & FAR3) ? v.maxZ : v.minZ;

        const bool movedA = out == codeA;
        if (movedA) { a = p; codeA = outCode3(a, v); }
        else        { b = p; codeB = outCode3(b, v); }
        result.steps.push_back({ a, b, { std::string(movedA ? "Move P0" : "Move P1") + " to",
                                         face, fmt("t = %.2f", t), str(p),
                                         "new code " + outCode3Bits(movedA ? codeA : codeB) } });
    }
    result.a = a;
    result.b = b;
    return result;
}

LineClip3 liangBarsky3D(Point3 a, Point3 b, const Box3& v) {
    LineClip3 result;
    result.accepted = false;
    result.a = a;
    result.b = b;
    const double dx = b.x - a.x, dy = b.y - a.y, dz = b.z - a.z;
    // P(u) = P0 + u (P1 - P0) is inside when p_k u <= q_k for all six faces
    const double p[6] = { -dx, dx, -dy, dy, -dz, dz };
    const double q[6] = { a.x - v.minX, v.maxX - a.x, a.y - v.minY, v.maxY - a.y, a.z - v.minZ, v.maxZ - a.z };
    const char* names[6] = { "LEFT", "RIGHT", "BOTTOM", "TOP", "NEAR", "FAR" };
    double u1 = 0.0, u2 = 1.0;
    result.steps.push_back({ a, b, { "P(u) = P0 + u (P1 - P0)", "inside if p u <= q", "for all 6 faces",
                                     "start u1 = 0, u2 = 1" } });
    for (int k = 0; k < 6; ++k) {
        std::vector<std::string> notes = { fmt("%s: p = %.2f", names[k], p[k]), fmt("q = %.2f", q[k]) };
        bool rejected = false;
        if (std::fabs(p[k]) < 1e-12) {
            notes.push_back("p = 0: parallel");
            if (q[k] < 0) { notes.push_back("and outside: REJECT"); rejected = true; }
        } else {
            const double r = q[k] / p[k];
            notes.push_back(fmt("r = q / p = %.2f", r));
            if (p[k] < 0) { // entering
                if (r > u1) u1 = r;
                notes.push_back(fmt("entering: u1 = %.2f", u1));
            } else {        // leaving
                if (r < u2) u2 = r;
                notes.push_back(fmt("leaving: u2 = %.2f", u2));
            }
            if (u1 > u2) { notes.push_back("u1 > u2: REJECT"); rejected = true; }
        }
        const Point3 sa = lerp(a, b, std::min(u1, 1.0)), sb = lerp(a, b, std::max(u2, 0.0));
        result.steps.push_back({ sa, sb, notes });
        if (rejected) return result;
    }
    result.accepted = true;
    result.a = lerp(a, b, u1);
    result.b = lerp(a, b, u2);
    result.steps.push_back({ result.a, result.b, { fmt("u1 = %.2f, u2 = %.2f", u1, u2), "ACCEPT the part",
                                                   "between u1 and u2" } });
    return result;
}

// =================================================================================
// Image-space visible-surface detection
// =================================================================================
bool DepthPolygon::contains(double x, double y) const {
    bool inside = false; // even-odd rule
    for (size_t i = 0, j = pts.size() - 1; i < pts.size(); j = i++) {
        const Point& p = pts[i];
        const Point& q = pts[j];
        if ((p.y > y) != (q.y > y) && x < q.x + (p.x - q.x) * (y - q.y) / (p.y - q.y)) inside = !inside;
    }
    return inside;
}

int nearestAt(const std::vector<DepthPolygon>& polys, double x, double y) {
    int best = -1;
    double nearest = 1e30;
    for (size_t i = 0; i < polys.size(); ++i) {
        if (!polys[i].contains(x, y)) continue;
        const double d = polys[i].depthAt(x, y);
        if (d < nearest) { nearest = d; best = (int)i; }
    }
    return best;
}

std::vector<ScanRow> scanlineVisibility(const std::vector<DepthPolygon>& polys, int size) {
    std::vector<ScanRow> rows(size);
    for (int j = 0; j < size; ++j) {
        ScanRow& row = rows[j];
        const double yc = j + 0.5;
        // Active edges: each polygon edge that crosses this scan line gives one x
        std::vector<std::pair<double, double> > span(polys.size(), { 0.0, -1.0 });
        for (size_t p = 0; p < polys.size(); ++p) {
            std::vector<double> xs;
            const std::vector<Point>& v = polys[p].pts;
            for (size_t i = 0, k = v.size() - 1; i < v.size(); k = i++) {
                const Point& a = v[k];
                const Point& b = v[i];
                if ((a.y <= yc) != (b.y <= yc)) xs.push_back(a.x + (b.x - a.x) * (yc - a.y) / (b.y - a.y));
            }
            if (xs.size() < 2) continue;
            std::sort(xs.begin(), xs.end());
            span[p] = { xs.front(), xs.back() }; // convex: one pair of edges
            row.active.push_back((int)p);
            row.spans.push_back(span[p]);
        }
        // Walk along the line. Depth is compared only where two spans overlap.
        row.owner.assign(size, -1);
        row.depthTests = 0;
        for (int i = 0; i < size; ++i) {
            const double xc = i + 0.5;
            int covering = 0, best = -1;
            double nearest = 1e30;
            for (int p : row.active) {
                if (xc < span[p].first || xc >= span[p].second) continue;
                ++covering;
                const double d = polys[p].depthAt(xc, yc);
                if (d < nearest) { nearest = d; best = p; }
            }
            if (covering > 1) ++row.depthTests;
            row.owner[i] = best;
        }
    }
    return rows;
}

namespace {

enum Relation { DISJOINT, CONTAINED, INTERSECTING, SURROUNDING };

Relation classify(const DepthPolygon& poly, double x0, double y0, double s) {
    const double x1 = x0 + s, y1 = y0 + s;
    const Point corners[4] = { { x0, y0 }, { x1, y0 }, { x1, y1 }, { x0, y1 } };
    int cornersIn = 0;
    for (const Point& c : corners) cornersIn += poly.contains(c.x, c.y) ? 1 : 0;
    if (cornersIn == 4) return SURROUNDING;

    bool allIn = true;
    for (const Point& p : poly.pts)
        if (p.x < x0 || p.x > x1 || p.y < y0 || p.y > y1) allIn = false;
    if (allIn) return CONTAINED;

    // Separating axis test: the area's two axes, then each polygon edge normal
    double minX = 1e30, maxX = -1e30, minY = 1e30, maxY = -1e30;
    for (const Point& p : poly.pts) {
        minX = std::min(minX, p.x); maxX = std::max(maxX, p.x);
        minY = std::min(minY, p.y); maxY = std::max(maxY, p.y);
    }
    if (minX >= x1 || maxX <= x0 || minY >= y1 || maxY <= y0) return DISJOINT;
    const std::vector<Point>& v = poly.pts;
    for (size_t i = 0, k = v.size() - 1; i < v.size(); k = i++) {
        const double nx = -(v[i].y - v[k].y), ny = v[i].x - v[k].x;
        double pMin = 1e30, pMax = -1e30, aMin = 1e30, aMax = -1e30;
        for (const Point& p : v) { const double d = p.x * nx + p.y * ny; pMin = std::min(pMin, d); pMax = std::max(pMax, d); }
        for (const Point& c : corners) { const double d = c.x * nx + c.y * ny; aMin = std::min(aMin, d); aMax = std::max(aMax, d); }
        if (pMax <= aMin || aMax <= pMin) return DISJOINT;
    }
    return INTERSECTING;
}

void subdivide(const std::vector<DepthPolygon>& polys, int x, int y, int s, std::vector<AreaStep>& out) {
    std::vector<int> relevant, surrounding;
    for (size_t p = 0; p < polys.size(); ++p) {
        const Relation r = classify(polys[p], x, y, s);
        if (r == DISJOINT) continue;
        relevant.push_back((int)p);
        if (r == SURROUNDING) surrounding.push_back((int)p);
    }
    AreaStep step = { x, y, s, AREA_SPLIT, -1, {} };
    auto fill = [&](int value) { step.owner.assign(s * s, value); };

    if (relevant.empty()) {
        step.result = AREA_EMPTY;
        fill(-1);
    } else if (s == 1) {
        step.result = AREA_PIXEL;
        step.polygon = nearestAt(polys, x + 0.5, y + 0.5);
        fill(step.polygon);
    } else if (relevant.size() == 1) {
        const int p = relevant[0];
        step.polygon = p;
        if (!surrounding.empty()) {
            step.result = AREA_SURROUND;
            fill(p);
        } else { // one polygon partly inside: scan-convert just that one
            step.result = AREA_ONE;
            step.owner.resize(s * s);
            for (int j = 0; j < s; ++j)
                for (int i = 0; i < s; ++i)
                    step.owner[j * s + i] = polys[p].contains(x + i + 0.5, y + j + 0.5) ? p : -1;
        }
    } else {
        // A surrounding polygon nearer than every other one over the whole area?
        // Planes are linear, so their extremes over the square are at its corners.
        const double cx[4] = { (double)x, (double)x + s, (double)x + s, (double)x };
        const double cy[4] = { (double)y, (double)y, (double)y + s, (double)y + s };
        for (int sp : surrounding) {
            double farthest = -1e30;
            for (int c = 0; c < 4; ++c) farthest = std::max(farthest, polys[sp].depthAt(cx[c], cy[c]));
            bool inFront = true;
            for (int other : relevant) {
                if (other == sp) continue;
                for (int c = 0; c < 4; ++c)
                    if (polys[other].depthAt(cx[c], cy[c]) <= farthest) inFront = false;
            }
            if (inFront) {
                step.result = AREA_SURROUND;
                step.polygon = sp;
                fill(sp);
                break;
            }
        }
    }
    out.push_back(step);
    if (step.result != AREA_SPLIT) return;
    const int h = s / 2;
    subdivide(polys, x, y, h, out);
    subdivide(polys, x + h, y, h, out);
    subdivide(polys, x, y + h, h, out);
    subdivide(polys, x + h, y + h, h, out);
}

} // namespace

std::vector<AreaStep> warnock(const std::vector<DepthPolygon>& polys, int size) {
    std::vector<AreaStep> steps;
    subdivide(polys, 0, 0, size, steps);
    return steps;
}

// =================================================================================
// BSP tree
// =================================================================================
double sideOf(const Segment& s, Point p) {
    return (s.b.x - s.a.x) * (p.y - s.a.y) - (s.b.y - s.a.y) * (p.x - s.a.x);
}

namespace {

int buildNode(Bsp& tree, std::vector<Segment> list) {
    if (list.empty()) return -1;
    const Segment splitter = list[0];
    const int index = (int)tree.nodes.size();
    tree.nodes.push_back({ splitter, -1, -1 });

    std::vector<Segment> front, back;
    const double len = std::hypot(splitter.b.x - splitter.a.x, splitter.b.y - splitter.a.y);
    const double eps = 1e-6 * len;
    for (size_t i = 1; i < list.size(); ++i) {
        const Segment& s = list[i];
        const double sa = sideOf(splitter, s.a), sb = sideOf(splitter, s.b);
        if (sa >= -eps && sb >= -eps) front.push_back(s);
        else if (sa <= eps && sb <= eps) back.push_back(s);
        else { // crosses the splitter's line: cut it in two
            const double t = sa / (sa - sb);
            const Point m = { s.a.x + (s.b.x - s.a.x) * t, s.a.y + (s.b.y - s.a.y) * t };
            Segment first = { s.a, m, s.name + "1" }, second = { m, s.b, s.name + "2" };
            (sa > 0 ? front : back).push_back(first);
            (sb > 0 ? front : back).push_back(second);
            ++tree.splits;
        }
    }
    const int f = buildNode(tree, front);
    tree.nodes[index].front = f;
    const int b = buildNode(tree, back);
    tree.nodes[index].back = b;
    return index;
}

void paint(const Bsp& tree, int node, Point eye, std::vector<int>& order) {
    if (node < 0) return;
    const BspNode& n = tree.nodes[node];
    const bool eyeInFront = sideOf(n.seg, eye) > 0;
    paint(tree, eyeInFront ? n.back : n.front, eye, order); // far side first
    order.push_back(node);
    paint(tree, eyeInFront ? n.front : n.back, eye, order); // then the near side
}

} // namespace

Bsp buildBsp(const std::vector<Segment>& segments) {
    Bsp tree;
    tree.splits = 0;
    buildNode(tree, segments);
    return tree;
}

std::vector<int> bspBackToFront(const Bsp& tree, Point eye) {
    std::vector<int> order;
    paint(tree, tree.nodes.empty() ? -1 : 0, eye, order);
    return order;
}

// =================================================================================
// Octree traversal
// =================================================================================
std::vector<int> octreeBackToFront(const std::vector<OctNode>& tree, double dx, double dy, double dz) {
    std::vector<int> order;
    if (tree.empty()) return order;
    // Children sorted from farthest to nearest along the view direction. The
    // order is the same for every node, so it is worked out once.
    int childOrder[8];
    for (int c = 0; c < 8; ++c) childOrder[c] = c;
    auto towardsViewer = [&](int c) {
        return ((c & 1) - 0.5) * dx + (((c >> 1) & 1) - 0.5) * dy + (((c >> 2) & 1) - 0.5) * dz;
    };
    std::sort(childOrder, childOrder + 8, [&](int a, int b) { return towardsViewer(a) < towardsViewer(b); });

    std::function<void(int)> visit = [&](int n) {
        const OctNode& node = tree[n];
        if (node.leaf) {
            if (node.full) order.push_back(n);
            return;
        }
        for (int c : childOrder) visit(node.child[c]);
    };
    visit(0);
    return order;
}

// =================================================================================
// Gesture recognition
// =================================================================================
namespace {

const int GESTURE_POINTS = 32;

std::vector<Point> resample(const std::vector<Point>& in, int n) {
    double length = 0.0;
    for (size_t i = 1; i < in.size(); ++i) length += std::hypot(in[i].x - in[i - 1].x, in[i].y - in[i - 1].y);
    std::vector<Point> out;
    if (in.empty()) return out;
    out.push_back(in[0]);
    if (length <= 0.0) { out.resize(n, in[0]); return out; }
    const double interval = length / (n - 1);
    double carried = 0.0;
    std::vector<Point> pts = in;
    for (size_t i = 1; i < pts.size(); ++i) {
        const double d = std::hypot(pts[i].x - pts[i - 1].x, pts[i].y - pts[i - 1].y);
        if (carried + d >= interval && d > 0.0) {
            const double t = (interval - carried) / d;
            const Point q = { pts[i - 1].x + t * (pts[i].x - pts[i - 1].x), pts[i - 1].y + t * (pts[i].y - pts[i - 1].y) };
            out.push_back(q);
            pts.insert(pts.begin() + i, q); // q becomes the start of the next piece
            carried = 0.0;
        } else {
            carried += d;
        }
    }
    while ((int)out.size() < n) out.push_back(in.back());
    out.resize(n);
    return out;
}

double pathDistance(const std::vector<Point>& a, const std::vector<Point>& b) {
    double d = 0.0;
    for (size_t i = 0; i < a.size(); ++i) d += std::hypot(a[i].x - b[i].x, a[i].y - b[i].y);
    return d / a.size();
}

} // namespace

std::vector<Point> normaliseStroke(const std::vector<Point>& stroke) {
    std::vector<Point> pts = resample(stroke, GESTURE_POINTS);
    if (pts.empty()) return pts;
    double minX = 1e30, maxX = -1e30, minY = 1e30, maxY = -1e30;
    for (const Point& p : pts) {
        minX = std::min(minX, p.x); maxX = std::max(maxX, p.x);
        minY = std::min(minY, p.y); maxY = std::max(maxY, p.y);
    }
    const double scale = std::max(std::max(maxX - minX, maxY - minY), 1e-9); // uniform: a line stays a line
    double cx = 0.0, cy = 0.0;
    for (Point& p : pts) {
        p.x = (p.x - minX) / scale;
        p.y = (p.y - minY) / scale;
        cx += p.x;
        cy += p.y;
    }
    cx /= pts.size();
    cy /= pts.size();
    for (Point& p : pts) { p.x -= cx; p.y -= cy; }
    return pts;
}

std::vector<std::pair<std::string, std::vector<Point> > > gestureTemplates() {
    std::vector<std::pair<std::string, std::vector<Point> > > raw;
    raw.push_back({ "LINE", { { 0, 0 }, { 1, 0 } } });
    std::vector<Point> circle;
    for (int i = 0; i <= 32; ++i) {
        const double a = 3.14159265 / 2 + i * 2 * 3.14159265 / 32;
        circle.push_back({ std::cos(a), std::sin(a) });
    }
    raw.push_back({ "CIRCLE", circle });
    raw.push_back({ "TICK", { { 0, 0.5 }, { 0.35, 0 }, { 1, 1 } } });
    raw.push_back({ "ZIGZAG", { { 0, 1 }, { 1, 1 }, { 0, 0 }, { 1, 0 } } });
    raw.push_back({ "TRIANGLE", { { 0, 0 }, { 1, 0 }, { 0.5, 0.9 }, { 0, 0 } } });
    raw.push_back({ "CARET", { { 0, 0 }, { 0.5, 1 }, { 1, 0 } } });
    for (auto& t : raw) t.second = normaliseStroke(t.second);
    return raw;
}

std::vector<GestureMatch> recogniseGesture(const std::vector<Point>& stroke) {
    static const auto templates = gestureTemplates();
    std::vector<GestureMatch> result;
    if (stroke.size() < 2) return result;
    const std::vector<Point> s = normaliseStroke(stroke);
    for (const auto& t : templates) {
        std::vector<Point> reversed(t.second.rbegin(), t.second.rend()); // either drawing direction
        const double d = std::min(pathDistance(s, t.second), pathDistance(s, reversed));
        result.push_back({ t.first, std::max(0.0, 1.0 - d / (0.5 * std::sqrt(2.0))) });
    }
    std::sort(result.begin(), result.end(), [](const GestureMatch& a, const GestureMatch& b) { return a.score > b.score; });
    return result;
}

} // namespace algo
