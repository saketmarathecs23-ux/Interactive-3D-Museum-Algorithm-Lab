#ifndef STROKETEXT_H
#define STROKETEXT_H

#include <GL/freeglut.h>

// Text made of line segments, so it can sit in the 3-D world and be scaled.
// Draws centred on x = 0 with the baseline at y, in the current XY plane,
// readable from +z. height is the capital height in the current units.
inline void strokeTextCentred(float y, float height, const char* text) {
    void* font = GLUT_STROKE_ROMAN;
    const float scale = height / 100.0f;
    glPushMatrix();
    glTranslatef(-glutStrokeLength(font, (const unsigned char*)text) * scale * 0.5f, y, 0.0f);
    glScalef(scale, scale, 1.0f);
    for (; *text; ++text) glutStrokeCharacter(font, (unsigned char)*text);
    glPopMatrix();
}

#endif // STROKETEXT_H
