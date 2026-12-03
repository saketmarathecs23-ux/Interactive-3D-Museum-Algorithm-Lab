#include "GuideRobot.h"

#include <GL/freeglut.h>
#include <algorithm>
#include <cmath>
#include <vector>

namespace {

const float PI_F = 3.14159265f;
const float HOME_X = 1.8f, HOME_Z = -1.8f;
const float SPEED = 1.7f; // metres per second

struct Leg {
    const char* name;                      // where this leg goes
    const char* speech;                    // said on arrival ("" on the way home)
    std::vector<std::pair<float, float> > path; // (x, z) waypoints through the doorways
};

const std::vector<Leg>& tour() {
    static const std::vector<Leg> legs = {
        { "the Modern Art Gallery",
          "Modern art. Click a painting to read about it. Press 3 to see yourself.",
          { {0, 0}, {-3, 0}, {-7, 0}, {-9, 0} } },
        { "the Classical Gallery",
          "Classical works. The floor, walls and frames are all texture mapped.",
          { {-7, 0}, {-3, 0}, {3, 0}, {7, 0}, {9, 1} } },
        { "the Renaissance Gallery",
          "Renaissance. Press P to see this room in other projections.",
          { {12.5f, 0}, {12.5f, -3}, {12.5f, -7}, {12.5f, -10} } },
        { "the Sculpture Gallery",
          "Press G to subdivide the Sierpinski gasket, and poke the soft ball.",
          { {12.5f, -12.5f}, {7, -12.5f}, {3, -12.5f}, {0, -12.8f} } },
        { "the Sculpture Garden",
          "Open sky, a particle fountain and an orrery. Press 2 to face yourself.",
          { {0, -16.5f}, {0, -21}, {0, -25} } },
        { "the Impressionist Gallery",
          "Impressionism. Press V for side-by-side or red-cyan stereo.",
          { {0, -21}, {0, -16.5f}, {0, -12.8f}, {-3, -12.5f}, {-7, -12.5f}, {-12.5f, -12.5f} } },
        { "the Algorithm Lab",
          "The Algorithm Lab. Click a screen; Z, C and X change the bench.",
          { {-12.5f, -7}, {-12.5f, -3}, {-9, 0}, {-3, 0}, {0, 0}, {0, 4}, {0, 7}, {2.6f, 9} } },
        { "my post", "",
          { {0, 7}, {0, 4}, {HOME_X, HOME_Z} } }
    };
    return legs;
}

float headingTo(float dx, float dz) { return std::atan2(dx, dz) * 180.0f / PI_F; }

float wrapAngle(float a) {
    while (a > 180.0f) a -= 360.0f;
    while (a < -180.0f) a += 360.0f;
    return a;
}

void material(float r, float g, float b, float glow = 0.0f) {
    const GLfloat colour[] = { r, g, b, 1.0f };
    const GLfloat specular[] = { 0.6f, 0.6f, 0.65f, 1.0f };
    const GLfloat emission[] = { r * glow, g * glow, b * glow, 1.0f };
    glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE, colour);
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, specular);
    glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION, emission);
    glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, 50.0f);
}

void box(float w, float h, float d) {
    glPushMatrix();
    glScalef(w, h, d);
    glutSolidCube(1.0f);
    glPopMatrix();
}

// One arm. Each joint's transform is applied inside its parent's, so turning
// the shoulder carries the elbow and hand with it (forward kinematics).
void arm(float side, float shoulderRaise, float elbowBend) {
    glPushMatrix();
    glTranslatef(side * 0.30f, 0.38f, 0.0f);        // shoulder joint, relative to torso
    glRotatef(side * shoulderRaise, 0.0f, 0.0f, 1.0f);
    material(0.30f, 0.34f, 0.42f);
    glutSolidSphere(0.07, 16, 12);
    material(0.62f, 0.66f, 0.74f);
    glTranslatef(0.0f, -0.16f, 0.0f);
    box(0.09f, 0.26f, 0.09f);                       // upper arm

    glTranslatef(0.0f, -0.16f, 0.0f);               // elbow joint, relative to upper arm
    glRotatef(side * elbowBend, 0.0f, 0.0f, 1.0f);
    material(0.30f, 0.34f, 0.42f);
    glutSolidSphere(0.055, 12, 10);
    material(0.62f, 0.66f, 0.74f);
    glTranslatef(0.0f, -0.14f, 0.0f);
    box(0.08f, 0.22f, 0.08f);                       // forearm

    glTranslatef(0.0f, -0.15f, 0.0f);               // hand, relative to forearm
    material(0.95f, 0.70f, 0.25f);
    glutSolidSphere(0.065, 12, 10);
    glPopMatrix();
}

} // namespace

int GuideRobot::stopCount() { return (int)tour().size() - 1; }

GuideRobot::GuideRobot()
    : state(IDLE), touring(false), waiting(false), blocked(false), arrived(false), stop(0),
      waypoint(0), x(HOME_X), z(HOME_Z), heading(0.0f), headTurn(0.0f), clock(0.0f),
      talkTime(0.0f), walkPhase(0.0f), wave(0.0f) {}

void GuideRobot::startTour() {
    endTour();
    touring = true;
    state = WALKING;
}

void GuideRobot::endTour() {
    touring = waiting = blocked = arrived = false;
    state = IDLE;
    stop = waypoint = 0;
    x = HOME_X;
    z = HOME_Z;
    talkTime = 0.0f;
}

void GuideRobot::turnTowards(float target, float deltaTime) {
    const float difference = wrapAngle(target - heading);
    const float limit = 240.0f * deltaTime;
    heading = wrapAngle(heading + std::max(-limit, std::min(limit, difference)));
}

void GuideRobot::arrive() {
    waypoint = 0;
    if (stop >= stopCount()) { // that was the way home
        endTour();
        return;
    }
    state = TALKING;
    talkTime = 0.0f;
    arrived = true;
}

void GuideRobot::update(float deltaTime, const Vector3& visitor) {
    clock += deltaTime;
    const float dx = visitor.x - x, dz = visitor.z - z;
    const float distance = std::sqrt(dx * dx + dz * dz);
    const float towardsVisitor = headingTo(dx, dz);
    float raise = 0.0f; // how much the greeting arm should be up

    blocked = false;
    switch (state) {
    case IDLE:
        if (distance < 5.0f) turnTowards(towardsVisitor, deltaTime);
        if (distance < 3.5f) raise = 1.0f; // greet
        break;

    case WALKING: {
        // Wait for a visitor who falls behind; resume once they catch up.
        if (distance > 6.5f) waiting = true;
        else if (distance < 4.5f) waiting = false;
        if (waiting) {
            turnTowards(towardsVisitor, deltaTime);
            raise = 1.0f;
            break;
        }
        const Leg& leg = tour()[stop];
        const float tx = leg.path[waypoint].first - x, tz = leg.path[waypoint].second - z;
        const float left = std::sqrt(tx * tx + tz * tz);
        // Never walk into the visitor.
        if (left > 0.0f && distance < 1.0f && (dx * tx + dz * tz) > 0.5f * distance * left) {
            blocked = true;
            break;
        }
        turnTowards(headingTo(tx, tz), deltaTime);
        const float step = SPEED * deltaTime;
        walkPhase += step * 6.0f;
        if (left <= step) {
            x = leg.path[waypoint].first;
            z = leg.path[waypoint].second;
            if (++waypoint >= (int)leg.path.size()) arrive();
        } else {
            x += tx / left * step;
            z += tz / left * step;
        }
        break;
    }

    case TALKING:
        turnTowards(towardsVisitor, deltaTime);
        if (distance < 6.0f) talkTime += deltaTime; // only count while someone listens
        if (talkTime > 7.0f) {
            ++stop;
            waypoint = 0;
            state = WALKING;
        }
        break;
    }

    // The head leads the body: look at the visitor within the neck's limits.
    const float wanted = distance < 8.0f ? std::max(-70.0f, std::min(70.0f, wrapAngle(towardsVisitor - heading))) : 0.0f;
    headTurn += (wanted - headTurn) * std::min(1.0f, deltaTime * 6.0f);
    wave += (raise - wave) * std::min(1.0f, deltaTime * 5.0f);
}

void GuideRobot::draw() const {
    glPushAttrib(GL_ENABLE_BIT | GL_LIGHTING_BIT);
    glDisable(GL_TEXTURE_2D);
    glPushMatrix();
    glTranslatef(x, 0.0f, z);
    glRotatef(heading, 0.0f, 1.0f, 0.0f); // the model faces +z

    // Base and wheels
    material(0.18f, 0.20f, 0.26f);
    glPushMatrix();
    glTranslatef(0.0f, 0.16f, 0.0f);
    box(0.42f, 0.14f, 0.40f);
    for (float side : { -0.24f, 0.24f }) {
        glPushMatrix();
        glTranslatef(side, -0.04f, 0.0f);
        glRotatef(90.0f, 0.0f, 1.0f, 0.0f);
        glRotatef(walkPhase * 60.0f, 0.0f, 0.0f, 1.0f);
        glutSolidTorus(0.045, 0.085, 10, 18);
        glPopMatrix();
    }
    glPopMatrix();

    // Neck column up to the torso
    material(0.30f, 0.34f, 0.42f);
    glPushMatrix();
    glTranslatef(0.0f, 0.42f, 0.0f);
    box(0.10f, 0.42f, 0.10f);
    glPopMatrix();

    // Torso: parent of the head and both arms
    glTranslatef(0.0f, 0.62f + 0.012f * std::sin(clock * 2.2f), 0.0f);
    material(0.62f, 0.66f, 0.74f);
    glPushMatrix();
    glTranslatef(0.0f, 0.24f, 0.0f);
    box(0.46f, 0.48f, 0.28f);
    glPopMatrix();
    material(0.25f, 0.85f, 0.95f, state == TALKING ? 0.5f + 0.5f * std::fabs(std::sin(clock * 6.0f)) : 0.5f);
    glPushMatrix();
    glTranslatef(0.0f, 0.28f, 0.15f);
    glutSolidSphere(0.07, 16, 12);
    glPopMatrix();

    // Arms: the right arm waves hello or gestures while talking
    const float gesture = state == TALKING ? 35.0f + 20.0f * std::sin(clock * 3.0f) : 0.0f;
    const float swing = state == WALKING ? 6.0f * std::sin(walkPhase) : 0.0f;
    arm(-1.0f, 8.0f + swing + wave * 130.0f, wave * (35.0f + 30.0f * std::sin(clock * 9.0f)));
    arm(1.0f, 8.0f - swing + gesture, gesture * 0.8f);

    // Head
    glPushMatrix();
    glTranslatef(0.0f, 0.66f, 0.0f);
    glRotatef(headTurn, 0.0f, 1.0f, 0.0f);
    material(0.62f, 0.66f, 0.74f);
    box(0.34f, 0.26f, 0.26f);
    material(0.06f, 0.07f, 0.10f);
    glPushMatrix();
    glTranslatef(0.0f, 0.01f, 0.131f);
    box(0.28f, 0.14f, 0.01f); // face plate
    glPopMatrix();
    material(0.25f, 0.85f, 0.95f, 1.0f);
    for (float side : { -0.065f, 0.065f }) {
        glPushMatrix();
        glTranslatef(side, 0.015f, 0.14f);
        glutSolidSphere(0.028, 10, 8);
        glPopMatrix();
    }
    material(0.30f, 0.34f, 0.42f);
    glPushMatrix();
    glTranslatef(0.0f, 0.19f, 0.0f);
    box(0.02f, 0.12f, 0.02f); // antenna
    glTranslatef(0.0f, 0.08f, 0.0f);
    material(0.95f, 0.35f, 0.30f, 0.8f);
    glutSolidSphere(0.035, 10, 8);
    glPopMatrix();
    glPopMatrix();

    material(0.0f, 0.0f, 0.0f); // leave emission off for whatever draws next
    glPopMatrix();
    glPopAttrib();
}

bool GuideRobot::isHitBy(const Vector3& eye, const Vector3& dir, float range) const {
    // A sphere around the torso and head is close enough for picking.
    const float mx = eye.x - x, my = eye.y - 1.05f, mz = eye.z - z;
    const float b = mx * dir.x + my * dir.y + mz * dir.z;
    const float c = mx * mx + my * my + mz * mz - 0.55f * 0.55f;
    const float disc = b * b - c;
    if (disc < 0.0f) return false;
    const float t = -b - std::sqrt(disc);
    return t > 0.0f && t <= range;
}

std::string GuideRobot::subtitle() const {
    if (!touring) return "";
    if (state == TALKING) return tour()[stop].speech;
    if (waiting) return "Over here! I'll wait for you.";
    if (blocked) return "Excuse me, may I get past?";
    return std::string("Follow me to ") + tour()[stop].name + ".";
}

bool GuideRobot::consumeArrival() {
    const bool result = arrived;
    arrived = false;
    return result;
}
