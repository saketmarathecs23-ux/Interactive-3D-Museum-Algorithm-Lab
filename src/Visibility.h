#ifndef VISIBILITY_H
#define VISIBILITY_H

#include <string>
#include <vector>
#include "Algorithms.h" // Point, Rect

// Unit IV algorithms (3-D clipping and visible-surface detection) and the
// gesture recogniser used for Unit II. No OpenGL in here: each function
// returns data that an exhibit draws and animates.
namespace algo {

// ----- 3-D clipping against an axis-aligned view volume ------------------------
struct Point3 {
    double x, y, z;
};

struct Box3 {
    double minX, minY, minZ, maxX, maxY, maxZ;
};

// Six outcode bits: one per face of the view volume.
enum OutCode3 { LEFT3 = 1, RIGHT3 = 2, BOTTOM3 = 4, TOP3 = 8, NEAR3 = 16, FAR3 = 32 };

int outCode3(Point3 p, const Box3& box);
std::string outCode3Bits(int code); // "FNTBRL"

struct ClipStep3 {
    Point3 a, b;
    std::vector<std::string> notes;
};

struct LineClip3 {
    bool accepted;
    Point3 a, b; // clipped segment, valid when accepted
    std::vector<ClipStep3> steps;
};

LineClip3 cohenSutherland3D(Point3 a, Point3 b, const Box3& box);
LineClip3 liangBarsky3D(Point3 a, Point3 b, const Box3& box);

// ----- Image-space visible-surface methods ---------------------------------------
// A flat polygon on a square pixel grid (pixel i covers i..i+1). Its depth at
// (x, y) is a x + b y + c; smaller depth is nearer the viewer.
struct DepthPolygon {
    std::vector<Point> pts; // convex, any winding
    double a, b, c;
    double depthAt(double x, double y) const { return a * x + b * y + c; }
    bool contains(double x, double y) const;
};

// Scan-line method: one entry per pixel row, bottom to top.
struct ScanRow {
    std::vector<int> active;               // polygons crossing this row (the active edge pairs)
    std::vector<std::pair<double, double> > spans; // x extent of each active polygon on the row
    std::vector<int> owner;                // nearest polygon at each pixel, -1 for background
    int depthTests;                        // pixels where two or more spans overlapped
};
std::vector<ScanRow> scanlineVisibility(const std::vector<DepthPolygon>& polys, int size);

// Warnock area subdivision on a size x size grid (size a power of two).
enum AreaCase { AREA_EMPTY, AREA_ONE, AREA_SURROUND, AREA_SPLIT, AREA_PIXEL };
struct AreaStep {
    int x, y, size;
    AreaCase result;
    int polygon;            // the polygon that decided the area, or -1
    std::vector<int> owner; // size x size results (empty when the area is split)
};
std::vector<AreaStep> warnock(const std::vector<DepthPolygon>& polys, int size);

// Nearest polygon at a pixel centre (the depth-buffer answer), -1 for none.
int nearestAt(const std::vector<DepthPolygon>& polys, double x, double y);

// ----- BSP tree of wall segments, in plan view -------------------------------------
struct Segment {
    Point a, b;
    std::string name; // "A", or "C1" / "C2" for the pieces of a split wall
};
struct BspNode {
    Segment seg;
    int front, back; // child node indices, -1 for none
};
struct Bsp {
    std::vector<BspNode> nodes; // nodes[0] is the root, in the order they were added
    int splits;
};
// The first segment of each list becomes the splitter (the usual textbook choice).
Bsp buildBsp(const std::vector<Segment>& segments);
// Painter's order for an eye position: farther side, the node, nearer side.
std::vector<int> bspBackToFront(const Bsp& tree, Point eye);
// > 0 if p is on the front (left-hand) side of the segment a -> b
double sideOf(const Segment& s, Point p);

// ----- Octree of a voxel solid ------------------------------------------------------
struct OctNode {
    int x, y, z, size;
    bool leaf, full;
    int child[8]; // child k covers offset (k & 1, (k >> 1) & 1, (k >> 2) & 1) * size / 2
    int depth;
};
// solid(x, y, z) for each voxel of a size^3 grid (size a power of two)
template <typename F>
std::vector<OctNode> buildOctree(int size, F solid);
// Full leaves in back-to-front order for a parallel view whose direction
// towards the viewer is (dx, dy, dz).
std::vector<int> octreeBackToFront(const std::vector<OctNode>& tree, double dx, double dy, double dz);

// ----- Gesture recognition (a template matcher in the style of the $1 recogniser) ----
struct GestureMatch {
    std::string name;
    double score; // 0..1, 1 = perfect
};
// Normalised copies of the built-in templates, for drawing
std::vector<std::pair<std::string, std::vector<Point> > > gestureTemplates();
// Resample to 32 points, scale into a unit box, centre; compare to each template.
std::vector<GestureMatch> recogniseGesture(const std::vector<Point>& stroke);
std::vector<Point> normaliseStroke(const std::vector<Point>& stroke);

// ---------------------------------------------------------------------------------
template <typename F>
std::vector<OctNode> buildOctree(int size, F solid) {
    std::vector<OctNode> tree;
    struct Builder {
        std::vector<OctNode>& tree;
        F& solid;
        int add(int x, int y, int z, int s, int depth) {
            int count = 0;
            for (int i = x; i < x + s; ++i)
                for (int j = y; j < y + s; ++j)
                    for (int k = z; k < z + s; ++k) count += solid(i, j, k) ? 1 : 0;
            OctNode n = { x, y, z, s, true, count > 0, { -1, -1, -1, -1, -1, -1, -1, -1 }, depth };
            const int index = (int)tree.size();
            tree.push_back(n);
            if (count == 0 || count == s * s * s || s == 1) return index; // uniform: a leaf
            tree[index].leaf = false;
            tree[index].full = false;
            const int h = s / 2;
            for (int c = 0; c < 8; ++c) {
                const int child = add(x + (c & 1) * h, y + ((c >> 1) & 1) * h, z + ((c >> 2) & 1) * h, h, depth + 1);
                tree[index].child[c] = child;
            }
            return index;
        }
    } builder = { tree, solid };
    builder.add(0, 0, 0, size, 0);
    return tree;
}

} // namespace algo

#endif // VISIBILITY_H
