#include "AlgoRoom.h"
#include "Picking.h"

#include <GL/freeglut.h>
#include <algorithm>
#include <cmath>

namespace {

const float SCREEN_W = 4.8f;                                    // metres
const float SCALE = SCREEN_W / Exhibit::CANVAS_W;               // metres per canvas unit
const float SCREEN_H = Exhibit::CANVAS_H * SCALE;
const float SCREEN_Y = 2.15f;                                   // height of screen centre

// Visible canvas area of the full-screen view, with a margin around the canvas.
struct View { float left, right, bottom, top; };

View overlayView(int width, int height) {
    const float unitsW = Exhibit::CANVAS_W + 8.0f, unitsH = Exhibit::CANVAS_H + 14.0f;
    const float pixelsPerUnit = std::min(width / unitsW, height / unitsH);
    const float halfW = width / pixelsPerUnit * 0.5f, halfH = height / pixelsPerUnit * 0.5f;
    const float cx = Exhibit::CANVAS_W * 0.5f, cy = Exhibit::CANVAS_H * 0.5f - 3.0f;
    View v = { cx - halfW, cx + halfW, cy - halfH, cy + halfH };
    return v;
}

void strokeCentred(float cx, float y, float height, const char* s) {
    void* font = GLUT_STROKE_ROMAN;
    const float scale = height / 100.0f;
    glPushMatrix();
    glTranslatef(cx - glutStrokeLength(font, (const unsigned char*)s) * scale * 0.5f, y, 0.0f);
    glScalef(scale, scale, 1.0f);
    for (; *s; ++s) glutStrokeCharacter(font, (unsigned char)*s);
    glPopMatrix();
}

// State for flat, unlit drawing; restored by glPopAttrib.
void beginFlat() {
    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_LINE_BIT | GL_COLOR_BUFFER_BIT);
    glDisable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_CULL_FACE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glEnable(GL_LINE_SMOOTH);
}

} // namespace

AlgoRoom::AlgoRoom() : exhibits(createExhibits()), active(-1) {
    // Room spans x -10..10, z 5..19. Visitors enter facing +z, so +x is on their
    // left: the exhibits read left to right in syllabus order.
    stations = {
        {  9.96f,  8.8f, -90.0f }, // left-hand wall
        {  9.96f, 15.2f, -90.0f },
        {  6.5f,  18.96f, 180.0f }, // back wall
        {  0.0f,  18.96f, 180.0f },
        { -6.5f,  18.96f, 180.0f },
        { -9.96f, 15.2f,  90.0f }, // right-hand wall
        { -9.96f,  8.8f,  90.0f }
    };
}

void AlgoRoom::update(float deltaTime) {
    for (auto& e : exhibits) e->update(deltaTime);
}

void AlgoRoom::drawScreens() const {
    beginFlat();
    for (size_t i = 0; i < stations.size() && i < exhibits.size(); ++i) {
        const Station& s = stations[i];
        glPushMatrix();
        glTranslatef(s.x, SCREEN_Y, s.z);
        glRotatef(s.rotY, 0.0f, 1.0f, 0.0f); // local +z now points into the room

        // Dark bezel just behind the picture
        const float bw = SCREEN_W * 0.5f + 0.1f, bh = SCREEN_H * 0.5f + 0.1f;
        glColor3f(0.12f, 0.09f, 0.06f);
        glBegin(GL_QUADS);
        glVertex3f(-bw, -bh, -0.01f); glVertex3f(bw, -bh, -0.01f);
        glVertex3f(bw, bh, -0.01f);   glVertex3f(-bw, bh, -0.01f);
        glEnd();

        // Canvas coordinates -> metres on the wall
        glScalef(SCALE, SCALE, SCALE);
        glTranslatef(-Exhibit::CANVAS_W * 0.5f, -Exhibit::CANVAS_H * 0.5f, 0.0f);
        exhibits[i]->draw();
        glPopMatrix();
    }
    drawSign();
    glPopAttrib();
}

void AlgoRoom::drawSign() const {
    // Above the doorway, readable from the main hall.
    glPushMatrix();
    glTranslatef(0.0f, 3.35f, 4.97f);
    glRotatef(180.0f, 0.0f, 1.0f, 0.0f);
    glColor3f(0.20f, 0.14f, 0.07f);
    glLineWidth(2.5f);
    strokeCentred(0.0f, 0.0f, 0.28f, "ALGORITHM LAB");
    glPopMatrix();
}

int AlgoRoom::pickStation(const Vector3& eye, const Vector3& dir, float range) const {
    if (eye.z <= 5.0f) return -1; // not in the lab
    int best = -1;
    float nearest = range;
    for (size_t i = 0; i < stations.size(); ++i) {
        const Station& s = stations[i];
        float t;
        if (rayHitsPanel(eye, dir, {s.x, SCREEN_Y, s.z}, s.rotY, SCREEN_W, SCREEN_H, t) && t <= nearest) {
            nearest = t;
            best = (int)i;
        }
    }
    return best;
}

void AlgoRoom::drawOverlay(int width, int height) const {
    if (!isOpen()) return;
    const View v = overlayView(width, height);

    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    glOrtho(v.left, v.right, v.bottom, v.top, -10.0, 10.0);
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();

    beginFlat();
    glDisable(GL_DEPTH_TEST);

    glColor3f(0.01f, 0.012f, 0.02f); // backdrop
    glBegin(GL_QUADS);
    glVertex2f(v.left, v.bottom); glVertex2f(v.right, v.bottom);
    glVertex2f(v.right, v.top);   glVertex2f(v.left, v.top);
    glEnd();

    exhibits[active]->draw();

    glLineWidth(1.2f);
    glColor3f(0.93f, 0.94f, 0.96f);
    strokeCentred(Exhibit::CANVAS_W * 0.5f, -4.5f, 2.4f, exhibits[active]->help());
    glColor3f(0.60f, 0.62f, 0.70f);
    strokeCentred(Exhibit::CANVAS_W * 0.5f, -9.0f, 2.2f,
                  "SPACE: pause    N: step    R: restart    E or ESC: back to the museum");

    glPopAttrib();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
    glPopMatrix();
}

void AlgoRoom::keyPressed(unsigned char key) {
    if (!isOpen()) return;
    if (key == ' ') exhibits[active]->togglePause();
    else if (key == 'n' || key == 'N') exhibits[active]->stepOnce();
    else if (key == 'r' || key == 'R') exhibits[active]->restart();
}

void AlgoRoom::specialPressed(int key) {
    if (!isOpen()) return;
    if (key == GLUT_KEY_LEFT) exhibits[active]->cycle(-1);
    else if (key == GLUT_KEY_RIGHT) exhibits[active]->cycle(1);
    else if (key == GLUT_KEY_UP) exhibits[active]->adjust(1);
    else if (key == GLUT_KEY_DOWN) exhibits[active]->adjust(-1);
}

void AlgoRoom::mouseClicked(int x, int y, int width, int height) {
    if (!isOpen() || width <= 0 || height <= 0) return;
    // Window pixels (y down) -> canvas units (y up): a window-to-viewport mapping in reverse.
    const View v = overlayView(width, height);
    const float cx = v.left + (float)x / width * (v.right - v.left);
    const float cy = v.top - (float)y / height * (v.top - v.bottom);
    exhibits[active]->click(cx, cy);
}
