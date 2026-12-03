#include "Overlay.h"

#include <GL/freeglut.h>
#include <algorithm>
#include <cstdio>

namespace {

// Pixel coordinates, origin top-left.
void begin(int width, int height) {
    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_COLOR_BUFFER_BIT | GL_LINE_BIT);
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    gluOrtho2D(0, width, height, 0);
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_CULL_FACE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
}

void end() {
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
    glPopMatrix();
    glPopAttrib();
}

void rect(float x, float y, float w, float h, float r, float g, float b, float a) {
    glColor4f(r, g, b, a);
    glRectf(x, y, x + w, y + h);
}

int textWidth(void* font, const std::string& s) {
    return glutBitmapLength(font, (const unsigned char*)s.c_str());
}

void text(void* font, float x, float y, const std::string& s, float r, float g, float b) {
    glColor3f(r, g, b);
    glRasterPos2f(x, y);
    for (char c : s) glutBitmapCharacter(font, (unsigned char)c);
}

void panel(float x, float y, float w, float h) {
    rect(x, y, w, h, 0.04f, 0.05f, 0.08f, 0.88f);
    glColor4f(0.85f, 0.68f, 0.35f, 0.8f);
    glLineWidth(1.0f);
    glBegin(GL_LINE_LOOP);
    glVertex2f(x, y); glVertex2f(x + w, y); glVertex2f(x + w, y + h); glVertex2f(x, y + h);
    glEnd();
}

} // namespace

namespace overlay {

void help(int width, int height) {
    static const char* rows[][2] = {
        { "W A S D / mouse", "Walk and look around" },
        { "E or left click", "Open a painting or lab screen, talk to the guide" },
        { "Hold left button", "Poke the soft ball" },
        { "Right click", "Menu: rooms, exhibits, views, demos" },
        { "1 / 2 / 3", "First, second or third person view" },
        { "R", "Floor reflections on / off" },
        { "N", "Garden: day, sunset, night" },
        { "T", "Guided tour on / off" },
        { "P", "Next projection" },
        { "V", "Stereo: off, side by side, red-cyan" },
        { "M", "Minimap on / off" },
        { "G", "Sierpinski gasket subdivision level" },
        { "Z / C / X", "Lab bench: visibility method, culling, wireframe" },
        { "L / F", "Lights, floor style" },
        { "K", "Sound on / off" },
        { "H", "Show or hide this help" },
        { "ESC", "Close, or quit the museum" }
    };
    const int count = (int)(sizeof(rows) / sizeof(rows[0]));
    const float w = 640.0f, h = 70.0f + count * 26.0f;
    const float x = (width - w) * 0.5f, y = (height - h) * 0.5f;

    begin(width, height);
    panel(x, y, w, h);
    text(GLUT_BITMAP_TIMES_ROMAN_24, x + 28, y + 38, "CONTROLS", 0.95f, 0.76f, 0.32f);
    for (int i = 0; i < count; ++i) {
        const float rowY = y + 74 + i * 26.0f;
        text(GLUT_BITMAP_HELVETICA_18, x + 28, rowY, rows[i][0], 0.95f, 0.76f, 0.32f);
        text(GLUT_BITMAP_HELVETICA_18, x + 210, rowY, rows[i][1], 0.93f, 0.94f, 0.96f);
    }
    end();
}

void subtitle(int width, int height, const std::string& s) {
    if (s.empty()) return;
    const float w = textWidth(GLUT_BITMAP_HELVETICA_18, s) + 40.0f;
    const float x = (width - w) * 0.5f, y = height - 130.0f;
    begin(width, height);
    panel(x, y, w, 38.0f);
    text(GLUT_BITMAP_HELVETICA_18, x + 20, y + 25, s, 0.93f, 0.94f, 0.96f);
    end();
}

void modeBanner(int width, int height, const std::string& s) {
    if (s.empty()) return;
    const float w = textWidth(GLUT_BITMAP_HELVETICA_18, s) + 32.0f;
    const float x = (width - w) * 0.5f, y = 76.0f;
    begin(width, height);
    panel(x, y, w, 32.0f);
    text(GLUT_BITMAP_HELVETICA_18, x + 16, y + 22, s, 0.95f, 0.76f, 0.32f);
    end();
}

void forceMeter(int width, int height, float newtons, float maxNewtons, float dentMetres) {
    const float w = 260.0f, x = width - w - 24.0f, y = height - 170.0f;
    char line[80];
    begin(width, height);
    panel(x, y, w, 84.0f);
    text(GLUT_BITMAP_HELVETICA_18, x + 14, y + 24, "CONTACT FORCE", 0.95f, 0.76f, 0.32f);
    rect(x + 14, y + 36, w - 28, 12, 0.2f, 0.22f, 0.28f, 1.0f);
    const float fraction = std::max(0.0f, std::min(1.0f, newtons / maxNewtons));
    rect(x + 14, y + 36, (w - 28) * fraction, 12, 0.92f, 0.38f, 0.50f, 1.0f);
    std::snprintf(line, sizeof(line), "F = k x = %.1f N   x = %.1f cm", newtons,
                  std::max(0.0f, dentMetres) * 100.0f);
    text(GLUT_BITMAP_HELVETICA_12, x + 14, y + 70, line, 0.93f, 0.94f, 0.96f);
    end();
}

void bumpFlash(int width, int height, float strength) {
    if (strength <= 0.0f) return;
    const float edge = 46.0f, a = 0.55f * strength;
    begin(width, height);
    // Red border fading towards the centre
    const float outer[4][2] = { {0, 0}, {(float)width, 0}, {(float)width, (float)height}, {0, (float)height} };
    const float inner[4][2] = { {edge, edge}, {width - edge, edge}, {width - edge, height - edge}, {edge, height - edge} };
    glBegin(GL_QUAD_STRIP);
    for (int i = 0; i <= 4; ++i) {
        glColor4f(0.9f, 0.2f, 0.15f, a);
        glVertex2fv(outer[i % 4]);
        glColor4f(0.9f, 0.2f, 0.15f, 0.0f);
        glVertex2fv(inner[i % 4]);
    }
    glEnd();
    end();
}

void stereoCrosshairs(int width, int height) {
    begin(width, height);
    glLineWidth(2.0f);
    glColor3f(0.95f, 0.76f, 0.32f);
    glBegin(GL_LINES);
    for (float cx : { width * 0.25f, width * 0.75f }) {
        glVertex2f(cx - 7, height * 0.5f); glVertex2f(cx + 7, height * 0.5f);
        glVertex2f(cx, height * 0.5f - 7); glVertex2f(cx, height * 0.5f + 7);
    }
    glEnd();
    glColor3f(0.0f, 0.0f, 0.0f); // divider between the two eyes
    glRectf(width * 0.5f - 2, 0.0f, width * 0.5f + 2, (float)height);
    end();
}

} // namespace overlay
