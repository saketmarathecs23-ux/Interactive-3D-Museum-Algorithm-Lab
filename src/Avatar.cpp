#include "Avatar.h"

#include <GL/freeglut.h>
#include <algorithm>
#include <cmath>

namespace {

const float PI_F = 3.14159265f;

void material(float r, float g, float b, float shine = 20.0f) {
    const GLfloat colour[] = { r, g, b, 1.0f };
    const GLfloat specular[] = { 0.25f, 0.25f, 0.25f, 1.0f };
    const GLfloat none[] = { 0.0f, 0.0f, 0.0f, 1.0f };
    glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE, colour);
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, specular);
    glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION, none);
    glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, shine);
    glColor3f(r, g, b); // used when lighting is switched off
}

void box(float w, float h, float d) {
    glPushMatrix();
    glScalef(w, h, d);
    glutSolidCube(1.0f);
    glPopMatrix();
}

// Model space: the figure faces +z, feet at y = 0.
void leg(float side, float swing, float knee) {
    glPushMatrix();
    glTranslatef(side * 0.1f, 0.92f, 0.0f);       // hip joint
    glRotatef(swing, 1.0f, 0.0f, 0.0f);
    material(0.16f, 0.19f, 0.32f);
    glPushMatrix();
    glTranslatef(0.0f, -0.22f, 0.0f);
    box(0.15f, 0.45f, 0.16f);                      // thigh
    glPopMatrix();

    glTranslatef(0.0f, -0.45f, 0.0f);              // knee joint
    glRotatef(knee, 1.0f, 0.0f, 0.0f);
    glPushMatrix();
    glTranslatef(0.0f, -0.2f, 0.0f);
    box(0.13f, 0.4f, 0.14f);                       // shin
    glPopMatrix();

    material(0.10f, 0.10f, 0.11f);
    glTranslatef(0.0f, -0.42f, 0.05f);             // foot
    box(0.13f, 0.07f, 0.27f);
    glPopMatrix();
}

void arm(float side, float swing, float bend) {
    glPushMatrix();
    glTranslatef(side * 0.25f, 1.42f, 0.0f);      // shoulder joint
    glRotatef(swing, 1.0f, 0.0f, 0.0f);
    glRotatef(side * 6.0f, 0.0f, 0.0f, 1.0f);     // arms hang slightly out
    material(0.92f, 0.45f, 0.15f);
    glPushMatrix();
    glTranslatef(0.0f, -0.15f, 0.0f);
    box(0.11f, 0.3f, 0.12f);                       // upper arm (sleeve)
    glPopMatrix();

    glTranslatef(0.0f, -0.3f, 0.0f);               // elbow joint
    glRotatef(-bend, 1.0f, 0.0f, 0.0f);
    glPushMatrix();
    glTranslatef(0.0f, -0.13f, 0.0f);
    box(0.1f, 0.26f, 0.11f);                       // forearm
    glPopMatrix();

    material(0.86f, 0.68f, 0.55f);
    glTranslatef(0.0f, -0.3f, 0.0f);
    glutSolidSphere(0.055, 10, 8);                 // hand
    glPopMatrix();
}

} // namespace

void Avatar::update(float deltaTime, float distanceMoved) {
    clock += deltaTime;
    phase += distanceMoved * 3.4f; // about one stride per 1.8 m
    const float target = distanceMoved > 0.0005f ? 1.0f : 0.0f;
    stride += (target - stride) * std::min(1.0f, deltaTime * 8.0f);
}

void Avatar::draw(const Vector3& p, const Vector3& forward, float lookUp) const {
    const float swing = 28.0f * stride * std::sin(phase);
    const float bob = 0.03f * stride * std::fabs(std::sin(phase)) + 0.006f * std::sin(clock * 1.8f);
    const float heading = std::atan2(forward.x, forward.z) * 180.0f / PI_F;

    glPushAttrib(GL_ENABLE_BIT | GL_LIGHTING_BIT | GL_CURRENT_BIT);
    glDisable(GL_TEXTURE_2D);
    glPushMatrix();
    glTranslatef(p.x, bob, p.z);
    glRotatef(heading, 0.0f, 1.0f, 0.0f);

    // Legs swing opposite each other; the trailing knee bends.
    leg(-1.0f, -swing, std::max(0.0f, swing) * 1.3f);
    leg(1.0f, swing, std::max(0.0f, -swing) * 1.3f);

    // Hips and torso (jacket)
    material(0.16f, 0.19f, 0.32f);
    glPushMatrix();
    glTranslatef(0.0f, 0.95f, 0.0f);
    box(0.36f, 0.14f, 0.2f);
    glPopMatrix();
    material(0.92f, 0.45f, 0.15f);
    glPushMatrix();
    glTranslatef(0.0f, 1.2f, 0.0f);
    box(0.42f, 0.46f, 0.24f);
    glPopMatrix();
    material(0.95f, 0.93f, 0.88f); // collar
    glPushMatrix();
    glTranslatef(0.0f, 1.45f, 0.02f);
    box(0.2f, 0.05f, 0.18f);
    glPopMatrix();

    // Arms swing against the legs
    arm(-1.0f, swing, 12.0f + 10.0f * stride);
    arm(1.0f, -swing, 12.0f + 10.0f * stride);

    // Neck and head; the head tilts with the view
    material(0.86f, 0.68f, 0.55f);
    glPushMatrix();
    glTranslatef(0.0f, 1.5f, 0.0f);
    box(0.09f, 0.08f, 0.09f);
    glTranslatef(0.0f, 0.15f, 0.0f);
    const float tilt = std::asin(std::max(-0.7f, std::min(0.7f, lookUp))) * 180.0f / PI_F;
    glRotatef(-tilt, 1.0f, 0.0f, 0.0f);
    glPushMatrix();
    glScalef(1.0f, 1.12f, 1.0f);
    glutSolidSphere(0.12, 18, 14);
    glPopMatrix();
    material(0.16f, 0.11f, 0.08f); // hair
    glPushMatrix();
    glTranslatef(0.0f, 0.045f, -0.02f);
    glScalef(1.05f, 0.85f, 1.05f);
    glutSolidSphere(0.12, 18, 14);
    glPopMatrix();
    material(0.08f, 0.08f, 0.1f); // eyes
    for (float side : { -0.045f, 0.045f }) {
        glPushMatrix();
        glTranslatef(side, 0.02f, 0.11f);
        glutSolidSphere(0.016, 8, 6);
        glPopMatrix();
    }
    glPopMatrix();

    glPopMatrix();
    glPopAttrib();
}
