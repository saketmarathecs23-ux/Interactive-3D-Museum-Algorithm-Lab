#include "Views.h"

#include <GL/freeglut.h>
#include <algorithm>
#include <cmath>

namespace {

const float PI_F = 3.14159265f;
const float NEAR_Z = 0.1f, FAR_Z = 100.0f;
const float EYE_SEPARATION = 0.065f; // metres, a typical adult
const float CONVERGENCE = 4.0f;      // distance that appears at screen depth

void ortho(float halfHeight, float aspect, float nearZ, float farZ) {
    glOrtho(-halfHeight * aspect, halfHeight * aspect, -halfHeight, halfHeight, nearZ, farZ);
}

void lookAlong(const Eye& e) {
    gluLookAt(e.pos.x, e.pos.y, e.pos.z, e.pos.x + e.dir.x, e.pos.y + e.dir.y, e.pos.z + e.dir.z,
              0.0, 1.0, 0.0);
}

void setView(const Eye& eye, const Vector3& p, Projection projection, float aspect) {

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    switch (projection) {
        case PERSPECTIVE:  gluPerspective(60.0, aspect, NEAR_Z, FAR_Z); break;
        case ORTHOGRAPHIC: ortho(2.8f, aspect, NEAR_Z, FAR_Z); break;
        case TOP_VIEW:     ortho(12.0f, aspect, 1.0f, 100.0f); break;
        case ISOMETRIC:    ortho(11.0f, aspect, 1.0f, 100.0f); break;
        default:           ortho(11.0f, aspect, 1.0f, 100.0f); break;
    }

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    switch (projection) {
        case PERSPECTIVE:
        case ORTHOGRAPHIC:
            lookAlong(eye);
            break;
        case TOP_VIEW:
            gluLookAt(p.x, 30.0, p.z, p.x, 0.0, p.z, 0.0, 0.0, -1.0);
            break;
        case ISOMETRIC:
            // Equal angles to all three axes.
            gluLookAt(p.x + 20.0, 20.0, p.z + 20.0, p.x, 0.0, p.z, 0.0, 1.0, 0.0);
            break;
        default: {
            // Cabinet oblique: a top view sheared so that height shows at 45
            // degrees and half length. Composite of a shear and the view matrix.
            const float s = 0.5f * std::cos(PI_F / 4.0f);
            const GLfloat shear[16] = { 1, 0, 0, 0,
                                        0, 1, 0, 0,
                                        s, s, 1, 0,
                                        30.0f * s, 30.0f * s, 0, 1 }; // column-major
            glMultMatrixf(shear);
            gluLookAt(p.x, 30.0, p.z, p.x, 0.0, p.z, 0.0, 0.0, -1.0);
            break;
        }
    }
}

// Off-axis stereo: both eyes look straight ahead, with skewed frusta that
// meet at the convergence distance. eye is -1 for left, +1 for right.
void setEyeView(const Eye& view, float aspect, float eye) {
    const float top = NEAR_Z * std::tan(30.0f * PI_F / 180.0f);
    const float right = top * aspect;
    const float shift = -eye * EYE_SEPARATION * 0.5f * NEAR_Z / CONVERGENCE;

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glFrustum(-right + shift, right + shift, -top, top, NEAR_Z, FAR_Z);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glTranslatef(-eye * EYE_SEPARATION * 0.5f, 0.0f, 0.0f);
    lookAlong(view);
}

} // namespace

const char* projectionName(Projection p) {
    static const char* names[PROJECTION_COUNT] = {
        "PERSPECTIVE", "ORTHOGRAPHIC (PARALLEL)", "TOP VIEW (MULTIVIEW)", "ISOMETRIC", "OBLIQUE (CABINET)"
    };
    return names[p];
}

const char* stereoName(Stereo s) {
    static const char* names[STEREO_COUNT] = { "MONO", "STEREO: SIDE BY SIDE", "STEREO: RED-CYAN ANAGLYPH" };
    return names[s];
}

bool isOverhead(Projection p) { return p == TOP_VIEW || p == ISOMETRIC || p == OBLIQUE; }

void renderViews(const Eye& view, const Vector3& visitor, int width, int height, Projection projection, Stereo stereo,
                 float shake, const std::function<void()>& drawWorld) {
    auto shaken = [&]() {
        if (shake == 0.0f) return;
        // Shift in eye space, ahead of the view transform already on the stack.
        GLfloat m[16];
        glGetFloatv(GL_MODELVIEW_MATRIX, m);
        glLoadIdentity();
        glTranslatef(shake, 0.0f, 0.0f);
        glMultMatrixf(m);
    };

    if (stereo == MONO || projection != PERSPECTIVE) {
        glViewport(0, 0, width, height);
        setView(view, visitor, projection, (float)width / height);
        shaken();
        drawWorld();
        return;
    }

    for (int i = 0; i < 2; ++i) {
        const float eye = i == 0 ? -1.0f : 1.0f;
        if (stereo == SIDE_BY_SIDE) {
            glViewport(i * width / 2, 0, width / 2, height);
            setEyeView(view, (width / 2.0f) / height, eye);
        } else {
            glViewport(0, 0, width, height);
            if (i == 0) glColorMask(GL_TRUE, GL_FALSE, GL_FALSE, GL_TRUE); // red: left eye
            else        glColorMask(GL_FALSE, GL_TRUE, GL_TRUE, GL_TRUE);  // cyan: right eye
            glClear(GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);
            setEyeView(view, (float)width / height, eye);
        }
        shaken();
        drawWorld();
    }
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    glViewport(0, 0, width, height);
}

void drawWallTops(const std::vector<BoundingBox>& walls) {
    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT);
    glDisable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_CULL_FACE);
    glColor3f(0.22f, 0.16f, 0.11f);
    glBegin(GL_QUADS);
    for (const BoundingBox& w : walls) {
        const float dx = w.maxX - w.minX, dz = w.maxZ - w.minZ;
        // Walls are long and at most 1 m thick; plinths and benches are not.
        if (std::max(dx, dz) < 2.0f || std::min(dx, dz) > 1.01f) continue;
        if (w.minZ < -21.0f) continue; // garden hedges are low: no roof-height strip
        const float cx = (w.minX + w.maxX) * 0.5f, cz = (w.minZ + w.maxZ) * 0.5f;
        const float hx = dx > dz ? dx * 0.5f : 0.12f, hz = dx > dz ? 0.12f : dz * 0.5f;
        glVertex3f(cx - hx, 4.02f, cz - hz);
        glVertex3f(cx + hx, 4.02f, cz - hz);
        glVertex3f(cx + hx, 4.02f, cz + hz);
        glVertex3f(cx - hx, 4.02f, cz + hz);
    }
    glEnd();
    glPopAttrib();
}

void drawMinimap(int width, int height, const std::vector<BoundingBox>& walls,
                 const Vector3& visitor, const Vector3& forward, const Vector3& guide) {
    // World window: the building and garden, x -23..23 and z -45..20.
    const float worldW = 46.0f, worldH = 65.0f;
    const int mapW = std::max(130, width / 7);
    const int mapH = (int)(mapW * worldH / worldW);
    const int left = width - mapW - 16, bottom = height - mapH - 16;

    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_COLOR_BUFFER_BIT | GL_VIEWPORT_BIT | GL_POINT_BIT |
                 GL_LINE_BIT);
    glViewport(left, bottom, mapW, mapH);
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    gluOrtho2D(-23.0, 23.0, 20.0, -45.0); // z grows downwards on the map
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();

    glDisable(GL_DEPTH_TEST);
    glDisable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_CULL_FACE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glColor4f(0.04f, 0.05f, 0.08f, 0.82f);
    glRectf(-23.0f, -45.0f, 23.0f, 20.0f);
    glColor4f(0.88f, 0.84f, 0.72f, 1.0f);
    for (const BoundingBox& w : walls) {
        // Collision boxes are padded to 1 m thick; draw them slimmer.
        const float padX = (w.maxX - w.minX) > (w.maxZ - w.minZ) ? 0.0f : 0.3f;
        const float padZ = (w.maxX - w.minX) > (w.maxZ - w.minZ) ? 0.3f : 0.0f;
        glRectf(w.minX + padX, w.minZ + padZ, w.maxX - padX, w.maxZ - padZ);
    }

    // Guide robot
    glPointSize(7.0f);
    glColor3f(0.25f, 0.85f, 0.95f);
    glBegin(GL_POINTS);
    glVertex2f(guide.x, guide.z);
    glEnd();

    // Visitor arrow
    const float rx = -forward.z, rz = forward.x;
    glColor3f(1.0f, 0.5f, 0.15f);
    glBegin(GL_TRIANGLES);
    glVertex2f(visitor.x + forward.x * 1.9f, visitor.z + forward.z * 1.9f);
    glVertex2f(visitor.x - forward.x * 0.9f + rx * 1.1f, visitor.z - forward.z * 0.9f + rz * 1.1f);
    glVertex2f(visitor.x - forward.x * 0.9f - rx * 1.1f, visitor.z - forward.z * 0.9f - rz * 1.1f);
    glEnd();

    glColor3f(0.95f, 0.76f, 0.32f);
    glLineWidth(1.5f);
    glBegin(GL_LINE_LOOP);
    glVertex2f(-22.9f, -44.9f); glVertex2f(22.9f, -44.9f); glVertex2f(22.9f, 19.9f); glVertex2f(-22.9f, 19.9f);
    glEnd();

    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
    glPopMatrix();
    glPopAttrib();
}
