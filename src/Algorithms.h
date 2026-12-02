#ifndef ALGORITHMS_H
#define ALGORITHMS_H

#include <string>
#include <vector>

// Unit III algorithms. No OpenGL in here: each function returns data
// (pixels, steps, clipped shapes) that the exhibits draw and animate.
namespace algo {

struct Pixel {
    int x, y;
    double d; // DDA: exact value on the minor axis. Bresenham / circle: decision parameter.
};

struct Point {
    double x, y;
};

struct Rect {
    double minX, minY, maxX, maxY;
};

// ----- Line and circle drawing ----------------------------------------------
std::vector<Pixel> ddaLine(int x0, int y0, int x1, int y1);
std::vector<Pixel> bresenhamLine(int x0, int y0, int x1, int y1);

// One octant of the circle around (0,0), from (0,r) until x passes y.
std::vector<Pixel> midpointOctant(int r);

// ----- Area filling -----------------------------------------------------------
struct Cell {
    int x, y;
};

// Cells inside the polygon, in the order a scan-line fill visits them.
std::vector<Cell> scanlineFill(const std::vector<Cell>& polygon, int width, int height);

// grid[y * width + x] holds a colour number. Both fills are 4-connected and use
// an explicit stack, so large areas cannot overflow the call stack.
// Boundary fill stops only at boundaryColour.
std::vector<Cell> boundaryFill(std::vector<int> grid, int width, int height,
                               Cell seed, int fillColour, int boundaryColour);
// Flood fill replaces only the colour that the seed started on.
std::vector<Cell> floodFill(std::vector<int> grid, int width, int height,
                            Cell seed, int fillColour);

// ----- Line clipping ----------------------------------------------------------
enum OutCode { LEFT = 1, RIGHT = 2, BOTTOM = 4, TOP = 8 };

int outCode(Point p, const Rect& window);
std::string outCodeBits(int code); // "TBRL"

struct ClipStep {
    Point a, b;                     // segment as it stands after this step
    std::vector<std::string> notes; // explanation shown on screen
};

struct LineClip {
    bool accepted;
    Point a, b; // clipped segment, valid when accepted
    std::vector<ClipStep> steps;
};

LineClip cohenSutherland(Point a, Point b, const Rect& window);
LineClip liangBarsky(Point a, Point b, const Rect& window);

// ----- Polygon clipping -------------------------------------------------------
// Sutherland-Hodgman. Returns five polygons: the input, then the result after
// clipping against the left, right, bottom and top edges in turn.
std::vector<std::vector<Point> > sutherlandHodgman(const std::vector<Point>& polygon,
                                                   const Rect& window);

// ----- 2-D transformations in homogeneous coordinates -------------------------
struct Mat3 {
    double m[3][3];
};

Mat3 identity();
Mat3 translation(double tx, double ty);
Mat3 scaling(double sx, double sy);
Mat3 rotation(double degrees);   // counter-clockwise
Mat3 shearX(double shx);
Mat3 multiply(const Mat3& a, const Mat3& b); // a * b: b is applied first
Point transform(const Mat3& m, Point p);

// ----- Window-to-viewport mapping ---------------------------------------------
Point windowToViewport(Point p, const Rect& window, const Rect& viewport);

} // namespace algo

#endif // ALGORITHMS_H
