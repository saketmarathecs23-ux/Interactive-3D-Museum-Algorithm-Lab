#include "Installations.h"
#include "StrokeText.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>

namespace {

const float PI_F = 3.14159265f;

// Where the pieces stand (x, z). Museum.cpp has matching collision boxes.
const float GASKET_X = -3.5f, GASKET_Z = -18.2f; // beside the garden door
const float BENCH_X = 0.0f, BENCH_Z = 12.0f;
const Vector3 BALL = { 3.2f, 1.45f, -8.0f };
const float BALL_R = 0.42f;

// Soft ball physics: m a = F - k x - c v
const float MASS = 0.4f;       // kg
const float STIFFNESS = 180.0f; // N/m
const float DAMPING = 7.0f;    // N s/m
const float PUSH = 27.0f;      // N applied while the button is held

Vector3 add(const Vector3& a, const Vector3& b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
Vector3 sub(const Vector3& a, const Vector3& b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
Vector3 mul(const Vector3& a, float s) { return {a.x * s, a.y * s, a.z * s}; }
float dot(const Vector3& a, const Vector3& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
Vector3 cross(const Vector3& a, const Vector3& b) {
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}
Vector3 normalise(const Vector3& a) {
    const float length = std::sqrt(dot(a, a));
    return length > 0.0f ? mul(a, 1.0f / length) : a;
}
void vertex(const Vector3& v) { glVertex3f(v.x, v.y, v.z); }

void material(float r, float g, float b, float shine) {
    const GLfloat colour[] = { r, g, b, 1.0f };
    const GLfloat specular[] = { 0.3f, 0.3f, 0.3f, 1.0f };
    glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE, colour);
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, specular);
    glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, shine);
}

void plinth(float x, float z, float width, float depth) {
    material(0.80f, 0.80f, 0.82f, 25.0f);
    glPushMatrix();
    glTranslatef(x, 0.5f, z);
    glScalef(width, 1.0f, depth);
    glutSolidCube(1.0f);
    glPopMatrix();
}

// Flat label floating above a piece, facing the direction rotY.
void sign(float x, float y, float z, float rotY, const char* title, const char* detail) {
    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_LINE_BIT);
    glDisable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);
    glPushMatrix();
    glTranslatef(x, y, z);
    glRotatef(rotY, 0.0f, 1.0f, 0.0f);
    glDisable(GL_CULL_FACE);
    glColor3f(0.07f, 0.08f, 0.11f);
    glBegin(GL_QUADS);
    glVertex3f(-1.25f, -0.10f, 0.0f); glVertex3f(1.25f, -0.10f, 0.0f);
    glVertex3f(1.25f, 0.30f, 0.0f);   glVertex3f(-1.25f, 0.30f, 0.0f);
    glEnd();
    glLineWidth(1.5f);
    for (int side = 0; side < 2; ++side) { // readable from both sides
        glPushMatrix();
        if (side == 1) glRotatef(180.0f, 0.0f, 1.0f, 0.0f);
        glTranslatef(0.0f, 0.0f, 0.004f); // just in front of the backing
        glColor3f(0.95f, 0.76f, 0.32f);
        strokeTextCentred(0.14f, 0.095f, title);
        glColor3f(0.92f, 0.93f, 0.96f);
        strokeTextCentred(-0.03f, 0.07f, detail);
        glPopMatrix();
    }
    glPopMatrix();
    glPopAttrib();
}

// ----- Sierpinski gasket -----------------------------------------------------
const float FACE_COLOURS[4][3] = {
    { 0.90f, 0.25f, 0.22f }, { 0.20f, 0.75f, 0.35f }, { 0.25f, 0.45f, 0.95f }, { 0.95f, 0.78f, 0.20f }
};

void face(const Vector3& a, const Vector3& b, const Vector3& c, int colour) {
    glColor3fv(FACE_COLOURS[colour]);
    vertex(a); vertex(b); vertex(c);
}

void tetrahedron(const Vector3& a, const Vector3& b, const Vector3& c, const Vector3& d) {
    face(a, b, c, 0);
    face(a, c, d, 1);
    face(a, d, b, 2);
    face(b, d, c, 3);
}

// Recursive subdivision: keep the four corner tetrahedra, drop the middle.
void divide(const Vector3& a, const Vector3& b, const Vector3& c, const Vector3& d, int depth) {
    if (depth == 0) {
        tetrahedron(a, b, c, d);
        return;
    }
    const Vector3 ab = mul(add(a, b), 0.5f), ac = mul(add(a, c), 0.5f), ad = mul(add(a, d), 0.5f);
    const Vector3 bc = mul(add(b, c), 0.5f), bd = mul(add(b, d), 0.5f), cd = mul(add(c, d), 0.5f);
    divide(a, ab, ac, ad, depth - 1);
    divide(ab, b, bc, bd, depth - 1);
    divide(ac, bc, c, cd, depth - 1);
    divide(ad, bd, cd, d, depth - 1);
}

// ----- hidden-surface bench ---------------------------------------------------
struct Quad {
    Vector3 v[4];
    float colour[3];
    float eyeDepth; // filled in before a depth sort
};

Quad quad(const Vector3& a, const Vector3& b, const Vector3& c, const Vector3& d,
          float r, float g, float bl) {
    Quad q = { { a, b, c, d }, { r, g, bl }, 0.0f };
    return q;
}

// Three strips that each pass over one neighbour and under the other. No
// back-to-front order of whole strips is correct, so a depth sort must fail.
std::vector<Quad> weave() {
    std::vector<Quad> out;
    Vector3 corner[3];
    for (int i = 0; i < 3; ++i) {
        const float a = (90.0f + 120.0f * i) * PI_F / 180.0f;
        corner[i] = { 0.45f * std::cos(a), 0.45f * std::sin(a), 0.0f };
    }
    const float colours[3][3] = { {0.92f, 0.30f, 0.28f}, {0.25f, 0.78f, 0.40f}, {0.28f, 0.52f, 0.95f} };
    for (int i = 0; i < 3; ++i) {
        const Vector3 along = normalise(sub(corner[(i + 1) % 3], corner[i]));
        const Vector3 side = mul(normalise(cross({0, 0, 1}, along)), 0.075f);
        Vector3 start = sub(corner[i], mul(along, 0.18f));
        Vector3 end = add(corner[(i + 1) % 3], mul(along, 0.18f));
        start.z = 0.12f;
        end.z = -0.12f;
        out.push_back(quad(sub(start, side), sub(end, side), add(end, side), add(start, side),
                           colours[i][0], colours[i][1], colours[i][2]));
    }
    return out;
}

// A cube with one face missing. Faces wind counter-clockwise seen from outside.
std::vector<Quad> openBox() {
    const float s = 0.33f;
    const Vector3 p[8] = { {-s,-s,-s}, {s,-s,-s}, {s,s,-s}, {-s,s,-s},
                           {-s,-s, s}, {s,-s, s}, {s,s, s}, {-s,s, s} };
    std::vector<Quad> out;
    // The -z face is left out, so the visitor can look inside. The back face is
    // listed last: without hidden-surface removal it paints over nearer faces.
    out.push_back(quad(p[0], p[4], p[7], p[3], 0.70f, 0.45f, 0.92f)); // -x
    out.push_back(quad(p[5], p[1], p[2], p[6], 0.25f, 0.80f, 0.85f)); // +x
    out.push_back(quad(p[7], p[6], p[2], p[3], 0.92f, 0.52f, 0.30f)); // top
    out.push_back(quad(p[0], p[1], p[5], p[4], 0.55f, 0.60f, 0.68f)); // bottom
    out.push_back(quad(p[4], p[5], p[6], p[7], 0.95f, 0.76f, 0.25f)); // +z (back)
    return out;
}

void emit(const Quad& q) {
    glColor3fv(q.colour);
    glBegin(GL_QUADS);
    for (const Vector3& v : q.v) vertex(v);
    glEnd();
}

} // namespace

Installations::Installations()
    : gasketLists(0), gasketLevel(3), spin(0.0f), visibility(0), culling(false), wireframe(false),
      benchTime(0.0f), pressed(false), contact{0, 0, 1}, dent(0.0f), dentSpeed(0.0f),
      shownForce(0.0f) {}

float Installations::maxForce() const { return PUSH; }

std::string Installations::visibilityName() const {
    const char* names[3] = { "Depth buffer", "No hidden-surface removal", "Painter's depth sort" };
    return names[visibility];
}

void Installations::update(float deltaTime) {
    spin = std::fmod(spin + 20.0f * deltaTime, 360.0f);
    benchTime += deltaTime;

    // Semi-implicit Euler in small steps keeps the stiff spring stable.
    float remaining = std::min(deltaTime, 0.1f);
    while (remaining > 0.0f) {
        const float h = std::min(remaining, 1.0f / 240.0f);
        const float force = (pressed ? PUSH : 0.0f) - STIFFNESS * dent - DAMPING * dentSpeed;
        dentSpeed += force / MASS * h;
        dent += dentSpeed * h;
        remaining -= h;
    }
    // Force smoothing: ease the reported value towards the spring force.
    const float spring = std::max(0.0f, STIFFNESS * dent);
    shownForce += (spring - shownForce) * std::min(1.0f, deltaTime * 15.0f);
}

void Installations::buildGasketLists() {
    gasketLists = glGenLists(LEVELS);
    const Vector3 a = {0.0f, 1.0f, 0.0f}, b = {0.0f, -0.333f, 0.943f};
    const Vector3 c = {-0.816f, -0.333f, -0.471f}, d = {0.816f, -0.333f, -0.471f};
    for (int level = 0; level < LEVELS; ++level) {
        glNewList(gasketLists + level, GL_COMPILE);
        glBegin(GL_TRIANGLES);
        divide(a, b, c, d, level);
        glEnd();
        glEndList();
    }
}

void Installations::drawGasket() {
    if (gasketLists == 0) buildGasketLists();

    plinth(GASKET_X, GASKET_Z, 1.2f, 1.2f);
    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT);
    glDisable(GL_LIGHTING); // one flat colour per face, as primitive attributes
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_CULL_FACE);
    glPushMatrix();
    glTranslatef(GASKET_X, 1.0f + 0.333f * 0.85f, GASKET_Z);
    glRotatef(spin, 0.0f, 1.0f, 0.0f);
    glScalef(0.85f, 0.85f, 0.85f);
    glCallList(gasketLists + gasketLevel);
    glPopMatrix();
    glPopAttrib();

    char detail[64];
    std::snprintf(detail, sizeof(detail), "level %d: %d tetrahedra   (G)", gasketLevel,
                  1 << (2 * gasketLevel));
    sign(GASKET_X, 2.45f, GASKET_Z, 0.0f, "3-D SIERPINSKI GASKET", detail);
}

void Installations::drawBench(bool allowTricks, const Vector3& viewer) const {
    plinth(BENCH_X, BENCH_Z, 3.0f, 1.2f);

    const int method = allowTricks ? visibility : 0;
    const float swing = 32.0f * std::sin(benchTime * 0.7f);
    const std::vector<Quad> objects[2] = { weave(), openBox() };
    const Vector3 places[2] = { {BENCH_X + 0.75f, 1.62f, BENCH_Z}, {BENCH_X - 0.75f, 1.45f, BENCH_Z} };

    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_POLYGON_BIT | GL_LINE_BIT);
    glDisable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);
    if (method == 0) glEnable(GL_DEPTH_TEST);
    else glDisable(GL_DEPTH_TEST);
    if (culling) {
        glEnable(GL_CULL_FACE);
        glCullFace(GL_BACK);
    } else {
        glDisable(GL_CULL_FACE);
    }
    if (wireframe) {
        glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
        glLineWidth(2.0f);
    }

    for (int i = 0; i < 2; ++i) {
        glPushMatrix();
        glTranslatef(places[i].x, places[i].y, places[i].z);
        // Local -z (the box's opening) towards the visitor, then swing.
        const float facing = std::atan2(places[i].x - viewer.x, places[i].z - viewer.z) * 180.0f / PI_F;
        glRotatef(facing + swing, 0.0f, 1.0f, 0.0f);

        std::vector<Quad> faces = objects[i];
        if (method == 2) {
            // Painter's algorithm: farthest face first, by average eye-space depth.
            GLfloat m[16];
            glGetFloatv(GL_MODELVIEW_MATRIX, m);
            for (Quad& q : faces) {
                q.eyeDepth = 0.0f;
                for (const Vector3& v : q.v)
                    q.eyeDepth += 0.25f * (m[2] * v.x + m[6] * v.y + m[10] * v.z + m[14]);
            }
            std::sort(faces.begin(), faces.end(),
                      [](const Quad& a, const Quad& b) { return a.eyeDepth < b.eyeDepth; });
        }
        // The weave is a flat decoration seen from both sides: never cull it.
        if (i == 0) glDisable(GL_CULL_FACE);
        else if (culling) glEnable(GL_CULL_FACE);
        for (const Quad& q : faces) emit(q);
        glPopMatrix();
    }
    glPopAttrib();

    const std::string detail = visibilityName() + "  (Z)";
    const std::string both = std::string("culling ") + (culling ? "ON" : "OFF") +
                             " (C)   wireframe (X)";
    sign(BENCH_X, 2.72f, BENCH_Z, 180.0f, "HIDDEN SURFACE REMOVAL", detail.c_str());
    sign(BENCH_X, 2.28f, BENCH_Z, 180.0f, "BACK-FACE TEST", both.c_str());
}

void Installations::drawBall() const {
    plinth(BALL.x, BALL.z, 1.0f, 1.0f);

    // Deform a latitude-longitude sphere: push vertices near the contact inwards
    // with a smooth (Gaussian) falloff.
    const int RINGS = 36, SEGMENTS = 48;
    std::vector<Vector3> points((RINGS + 1) * (SEGMENTS + 1));
    std::vector<float> pressure(points.size()); // 0..1, shown as colour
    for (int i = 0; i <= RINGS; ++i) {
        const float theta = PI_F * i / RINGS;
        for (int j = 0; j <= SEGMENTS; ++j) {
            const float phi = 2.0f * PI_F * j / SEGMENTS;
            const Vector3 u = { std::sin(theta) * std::cos(phi), std::cos(theta),
                                std::sin(theta) * std::sin(phi) };
            const float angle = std::acos(std::max(-1.0f, std::min(1.0f, dot(u, contact))));
            const float falloff = std::exp(-(angle / 0.55f) * (angle / 0.55f));
            pressure[i * (SEGMENTS + 1) + j] = falloff * std::max(0.0f, std::min(1.0f, dent / 0.15f));
            points[i * (SEGMENTS + 1) + j] = mul(u, BALL_R - dent * falloff);
        }
    }
    // Surface normals from neighbouring points, so lighting follows the dent.
    auto normalAt = [&](int i, int j) {
        if (i == 0) return Vector3{0.0f, 1.0f, 0.0f};
        if (i == RINGS) return Vector3{0.0f, -1.0f, 0.0f};
        const int left = (j + SEGMENTS - 1) % SEGMENTS, right = (j + 1) % SEGMENTS;
        const Vector3 around = sub(points[i * (SEGMENTS + 1) + right], points[i * (SEGMENTS + 1) + left]);
        const Vector3 down = sub(points[(i + 1) * (SEGMENTS + 1) + j], points[(i - 1) * (SEGMENTS + 1) + j]);
        return normalise(cross(around, down));
    };

    material(0.92f, 0.38f, 0.50f, 40.0f);
    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_LINE_BIT);
    glDisable(GL_CULL_FACE);
    glDisable(GL_TEXTURE_2D);
    glPushMatrix();
    glTranslatef(BALL.x, BALL.y, BALL.z);
    for (int i = 0; i < RINGS; ++i) {
        glBegin(GL_QUAD_STRIP);
        for (int j = 0; j <= SEGMENTS; ++j) {
            for (int k = 0; k < 2; ++k) {
                // Pressure map: pink at rest, yellow where it is pushed hardest
                const float load = pressure[(i + k) * (SEGMENTS + 1) + j];
                material(0.92f + 0.06f * load, 0.38f + 0.48f * load, 0.50f - 0.35f * load, 40.0f);
                const Vector3 n = normalAt(i + k, j % SEGMENTS);
                glNormal3f(n.x, n.y, n.z);
                vertex(points[(i + k) * (SEGMENTS + 1) + j]);
            }
        }
        glEnd();
    }

    // Grid lines ride just above the surface, so the dent's shape is visible.
    glDisable(GL_LIGHTING);
    glColor3f(0.45f, 0.08f, 0.18f);
    glLineWidth(1.2f);
    for (int i = 3; i < RINGS; i += 3) {
        glBegin(GL_LINE_STRIP);
        for (int j = 0; j <= SEGMENTS; ++j) vertex(mul(points[i * (SEGMENTS + 1) + j], 1.006f));
        glEnd();
    }
    for (int j = 0; j < SEGMENTS; j += 4) {
        glBegin(GL_LINE_STRIP);
        for (int i = 0; i <= RINGS; ++i) vertex(mul(points[i * (SEGMENTS + 1) + j], 1.006f));
        glEnd();
    }
    glPopMatrix();
    glPopAttrib();

    sign(BALL.x, 2.35f, BALL.z, 0.0f, "SOFT TOUCH", "aim and hold the mouse button");
}

void Installations::draw(bool allowTricks, const Vector3& viewer, bool sculptureRoom, bool lab, bool lab2) {
    if (sculptureRoom) {
        drawGasket();
        drawBall();
    }
    if (lab) drawBench(allowTricks, viewer);
    if (lab2) drawClipVolume();
}

// 3-D clipping, live: the view volume is a box; OpenGL's six user clip planes
// keep only the part of the moving solid inside it. The whole solid is also
// drawn faintly, so the part that was clipped away can still be seen.
void Installations::drawClipVolume() const {
    const float X = 16.5f, Z = 12.5f, Y = 2.05f, H = 0.55f; // centre and half-size of the volume
    plinth(X, Z, 2.2f, 2.2f);

    glPushMatrix();
    glTranslatef(X, Y, Z);
    // Plane (a, b, c, d) keeps points with a x + b y + c z + d >= 0, in these local axes
    const GLdouble planes[6][4] = { { 1, 0, 0, H }, { -1, 0, 0, H }, { 0, 1, 0, H },
                                    { 0, -1, 0, H }, { 0, 0, 1, H }, { 0, 0, -1, H } };
    for (int i = 0; i < 6; ++i) glClipPlane(GL_CLIP_PLANE0 + i, planes[i]);

    // The solid drifts through the volume and tumbles
    const float t = benchTime;
    auto solid = [&]() {
        glPushMatrix();
        glTranslatef(0.62f * std::sin(t * 0.55f), 0.18f * std::sin(t * 0.9f), 0.35f * std::cos(t * 0.4f));
        glRotatef(t * 40.0f, 0.3f, 1.0f, 0.2f);
        glutSolidTorus(0.13, 0.36, 24, 40);
        glPopMatrix();
    };

    glPushAttrib(GL_ENABLE_BIT | GL_DEPTH_BUFFER_BIT | GL_COLOR_BUFFER_BIT | GL_CURRENT_BIT | GL_LINE_BIT);
    glDisable(GL_CULL_FACE); // the cut leaves the inside of the torus open
    for (int i = 0; i < 6; ++i) glEnable(GL_CLIP_PLANE0 + i);
    material(0.95f, 0.55f, 0.20f, 40.0f);
    solid();
    for (int i = 0; i < 6; ++i) glDisable(GL_CLIP_PLANE0 + i);

    // Ghost of the whole solid; GL_LESS leaves the solid part untinted
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    glDepthFunc(GL_LESS);
    const GLfloat ghost[] = { 0.55f, 0.75f, 1.0f, 0.22f };
    glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE, ghost);
    solid();

    // The view volume's edges
    glDisable(GL_LIGHTING);
    glLineWidth(2.0f);
    glColor3f(0.30f, 0.85f, 0.95f);
    glutWireCube(2.0 * H);
    glPopAttrib();
    glPopMatrix();

    sign(X, 3.05f, Z, 180.0f, "3-D CLIPPING", "glClipPlane x 6: solid only inside the volume");
}

bool Installations::pickBall(const Vector3& eye, const Vector3& dir, float range) const {
    // Ray-sphere intersection: solve |eye + t dir - centre| = radius
    const Vector3 m = sub(eye, BALL);
    const float b = dot(m, dir), c = dot(m, m) - BALL_R * BALL_R;
    const float disc = b * b - c;
    if (disc < 0.0f) return false;
    const float t = -b - std::sqrt(disc);
    return t > 0.0f && t <= range;
}

void Installations::press(const Vector3& eye, const Vector3& dir) {
    const Vector3 m = sub(eye, BALL);
    const float b = dot(m, dir), c = dot(m, m) - BALL_R * BALL_R;
    const float disc = b * b - c;
    if (disc < 0.0f) return;
    contact = normalise(add(m, mul(dir, -b - std::sqrt(disc))));
    pressed = true;
}
