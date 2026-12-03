#include "Garden.h"
#include "StrokeText.h"

#include <GL/freeglut.h>
#include <algorithm>
#include <cmath>

namespace {

const float PI_F = 3.14159265f;

// Layout (world x, z)
const float FOUNTAIN_X = 0.0f, FOUNTAIN_Z = -32.0f;
const float ORRERY_X = 8.5f, ORRERY_Z = -37.0f;
const float BASIN_R = 2.6f, WATER_R = 2.35f, WATER_Y = 0.42f;
const int DROPS = 700;

struct Tree { float x, z; int kind; };
const Tree TREES[] = {
    { -11.0f, -24.0f, 1 }, { 11.0f, -24.0f, 1 }, { -11.5f, -31.0f, 0 }, { 11.5f, -30.0f, 0 },
    { -10.5f, -40.5f, 1 }, { 11.0f, -41.0f, 0 }, { -4.5f, -41.5f, 0 }, { 3.5f, -41.5f, 1 }
};
struct Bench { float x, z, rotY; };
const Bench BENCHES[] = { { -5.2f, -32.0f, 90.0f }, { 5.2f, -32.0f, -90.0f }, { 0.0f, -38.2f, 0.0f } };
const float LAMPS[][2] = { { -3.0f, -24.5f }, { 3.0f, -24.5f }, { -4.0f, -38.8f }, { 4.0f, -38.8f } };

// Stencil bits used for the cast shadows (the floor reflections use bit 0)
const GLuint GROUND_BIT = 0x40, SHADOW_BIT = 0x80;

// One look per time of day; the garden blends between neighbouring ones.
struct Preset {
    float sunDir[3], sunColour[3], ambient[3];   // light towards the sun (or moon)
    float haze[3], zenith[3], glow[3], cloud[3]; // sky
    float discColour[3], discSize, haloColour[3], haloSize, haloAlpha;
    float cloudAlpha, starAlpha, lampLevel, shadowStrength, fogEnd;
};
const Preset PRESETS[3] = {
    { // day: high sun, blue sky
      { 0.55f, 0.75f, -0.37f }, { 1.0f, 0.95f, 0.85f }, { 0.30f, 0.32f, 0.36f },
      { 0.80f, 0.86f, 0.90f }, { 0.20f, 0.38f, 0.78f }, { 0.20f, 0.18f, 0.10f }, { 0.98f, 0.98f, 1.0f },
      { 1.0f, 1.0f, 0.93f }, 2.4f, { 1.0f, 0.88f, 0.65f }, 11.0f, 0.45f,
      0.75f, 0.0f, 0.0f, 0.42f, 95.0f },
    { // sunset: low orange sun ahead as you walk out, long shadows
      { 0.30f, 0.24f, -0.92f }, { 1.0f, 0.58f, 0.32f }, { 0.26f, 0.20f, 0.24f },
      { 0.96f, 0.62f, 0.42f }, { 0.22f, 0.24f, 0.50f }, { 1.0f, 0.42f, 0.12f }, { 1.0f, 0.68f, 0.55f },
      { 1.0f, 0.80f, 0.50f }, 3.4f, { 1.0f, 0.50f, 0.18f }, 18.0f, 0.55f,
      0.80f, 0.0f, 0.35f, 0.34f, 85.0f },
    { // night: pale moon, stars, lamps on
      { -0.42f, 0.40f, -0.81f }, { 0.24f, 0.28f, 0.42f }, { 0.07f, 0.08f, 0.13f },
      { 0.07f, 0.09f, 0.15f }, { 0.01f, 0.02f, 0.06f }, { 0.08f, 0.09f, 0.14f }, { 0.16f, 0.18f, 0.25f },
      { 0.92f, 0.94f, 1.0f }, 1.7f, { 0.55f, 0.62f, 0.85f }, 7.0f, 0.25f,
      0.55f, 1.0f, 1.0f, 0.20f, 60.0f }
};

void material(float r, float g, float b, float shine = 10.0f, float spec = 0.1f, float glow = 0.0f) {
    const GLfloat colour[] = { r, g, b, 1.0f };
    const GLfloat specular[] = { spec, spec, spec, 1.0f };
    const GLfloat emission[] = { r * glow, g * glow, b * glow, 1.0f };
    glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE, colour);
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, specular);
    glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION, emission);
    glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, shine);
    glColor3f(r, g, b); // used when lighting is switched off
}

void box(float w, float h, float d) {
    glPushMatrix();
    glScalef(w, h, d);
    glutSolidCube(1.0f);
    glPopMatrix();
}

// Axis-aligned box with texture coordinates in metres / scale on every face.
void texturedBox(float x0, float y0, float z0, float x1, float y1, float z1, float scale) {
    const float u0 = x0 / scale, u1 = x1 / scale, v0 = y0 / scale, v1 = y1 / scale;
    const float w0 = z0 / scale, w1 = z1 / scale;
    glBegin(GL_QUADS);
    glNormal3f(0, 0, 1);  glTexCoord2f(u0, v0); glVertex3f(x0, y0, z1); glTexCoord2f(u1, v0); glVertex3f(x1, y0, z1);
                          glTexCoord2f(u1, v1); glVertex3f(x1, y1, z1); glTexCoord2f(u0, v1); glVertex3f(x0, y1, z1);
    glNormal3f(0, 0, -1); glTexCoord2f(u1, v0); glVertex3f(x1, y0, z0); glTexCoord2f(u0, v0); glVertex3f(x0, y0, z0);
                          glTexCoord2f(u0, v1); glVertex3f(x0, y1, z0); glTexCoord2f(u1, v1); glVertex3f(x1, y1, z0);
    glNormal3f(1, 0, 0);  glTexCoord2f(w1, v0); glVertex3f(x1, y0, z1); glTexCoord2f(w0, v0); glVertex3f(x1, y0, z0);
                          glTexCoord2f(w0, v1); glVertex3f(x1, y1, z0); glTexCoord2f(w1, v1); glVertex3f(x1, y1, z1);
    glNormal3f(-1, 0, 0); glTexCoord2f(w0, v0); glVertex3f(x0, y0, z0); glTexCoord2f(w1, v0); glVertex3f(x0, y0, z1);
                          glTexCoord2f(w1, v1); glVertex3f(x0, y1, z1); glTexCoord2f(w0, v1); glVertex3f(x0, y1, z0);
    glNormal3f(0, 1, 0);  glTexCoord2f(u0, w0); glVertex3f(x0, y1, z0); glTexCoord2f(u0, w1); glVertex3f(x0, y1, z1);
                          glTexCoord2f(u1, w1); glVertex3f(x1, y1, z1); glTexCoord2f(u1, w0); glVertex3f(x1, y1, z0);
    glEnd();
}

void cylinder(void* quadric, float r0, float r1, float height, int slices = 16) {
    glPushMatrix();
    glRotatef(-90.0f, 1.0f, 0.0f, 0.0f); // GLU cylinders run along +z; stand them up
    gluCylinder((GLUquadric*)quadric, r0, r1, height, slices, 1);
    glPopMatrix();
}

void disk(void* quadric, float inner, float outer, int slices = 32) {
    glPushMatrix();
    glRotatef(-90.0f, 1.0f, 0.0f, 0.0f); // face up
    gluDisk((GLUquadric*)quadric, inner, outer, slices, 1);
    glPopMatrix();
}

// Flat unlit label, readable from +z after rotY.
void sign(float x, float y, float z, float rotY, const char* title, const char* detail) {
    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_LINE_BIT);
    glDisable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_CULL_FACE);
    glDisable(GL_FOG);
    glPushMatrix();
    glTranslatef(x, y, z);
    glRotatef(rotY, 0.0f, 1.0f, 0.0f);
    glColor3f(0.07f, 0.08f, 0.11f);
    glBegin(GL_QUADS);
    glVertex3f(-1.4f, -0.10f, 0.0f); glVertex3f(1.4f, -0.10f, 0.0f);
    glVertex3f(1.4f, 0.30f, 0.0f);   glVertex3f(-1.4f, 0.30f, 0.0f);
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

unsigned int makeTexture(const std::vector<unsigned char>& rgb, int size) {
    GLuint id;
    glGenTextures(1, &id);
    glBindTexture(GL_TEXTURE_2D, id);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    gluBuild2DMipmaps(GL_TEXTURE_2D, GL_RGB, size, size, GL_RGB, GL_UNSIGNED_BYTE, rgb.data());
    return id;
}

unsigned char byte(float v) { return (unsigned char)(std::max(0.0f, std::min(1.0f, v)) * 255.0f); }

float clamp01(float v) { return std::max(0.0f, std::min(1.0f, v)); }

void mix3(const float a[3], const float b[3], float t, float out[3]) {
    for (int i = 0; i < 3; ++i) out[i] = a[i] + (b[i] - a[i]) * t;
}

// Shadow matrix for a directional light onto the plane y = h: every point is
// moved along the light direction L until it meets the plane,
// P' = P - L (P.y - h) / L.y. Column-major for glMultMatrixf.
void shadowMatrix(float m[16], const float L[3], float h) {
    const float plane[4] = { 0.0f, 1.0f, 0.0f, -h };
    const float light[4] = { L[0], L[1], L[2], 0.0f };
    const float dot = L[1]; // plane . light
    for (int col = 0; col < 4; ++col)
        for (int row = 0; row < 4; ++row)
            m[col * 4 + row] = (row == col ? dot : 0.0f) - light[row] * plane[col];
}

// Soft elliptical puff (cloud, glow) facing the centre of the sky dome.
void puff(const float centre[3], const float right[3], const float up[3], float rx, float ry,
          const float colour[3], float alpha) {
    glBegin(GL_TRIANGLE_FAN);
    glColor4f(colour[0], colour[1], colour[2], alpha);
    glVertex3fv(centre);
    for (int i = 0; i <= 24; ++i) {
        const float a = i * 2.0f * PI_F / 24.0f, cx = std::cos(a) * rx, cy = std::sin(a) * ry;
        glColor4f(colour[0], colour[1], colour[2], 0.0f);
        glVertex3f(centre[0] + right[0] * cx + up[0] * cy, centre[1] + right[1] * cx + up[1] * cy,
                   centre[2] + right[2] * cx + up[2] * cy);
    }
    glEnd();
}

} // namespace

Garden::Garden()
    : grassTex(0), paveTex(0), stoneTex(0), quadric(nullptr), time(0.0f), seed(12345u), target(DAY),
      phase(0.0f), sunDepth(0) {
    buildCollision();
    updateEnvironment();
}

const char* Garden::timeName(TimeOfDay t) {
    static const char* names[TIME_COUNT] = { "DAY", "SUNSET", "NIGHT" };
    return names[t];
}

// Blend the two presets either side of the current phase.
void Garden::updateEnvironment() {
    const int i = phase < 1.0f ? 0 : 1;
    const float t = phase - i;
    const Preset& a = PRESETS[i];
    const Preset& b = PRESETS[i + 1];
    mix3(a.sunDir, b.sunDir, t, env.sunDir);
    const float len = std::sqrt(env.sunDir[0] * env.sunDir[0] + env.sunDir[1] * env.sunDir[1] +
                                env.sunDir[2] * env.sunDir[2]);
    for (float& v : env.sunDir) v /= len;
    mix3(a.sunColour, b.sunColour, t, env.sunColour);
    mix3(a.ambient, b.ambient, t, env.ambient);
    mix3(a.haze, b.haze, t, env.haze);
    mix3(a.zenith, b.zenith, t, env.zenith);
    mix3(a.glow, b.glow, t, env.glow);
    mix3(a.cloud, b.cloud, t, env.cloud);
    mix3(a.discColour, b.discColour, t, env.discColour);
    mix3(a.haloColour, b.haloColour, t, env.haloColour);
    auto mix = [t](float p, float q) { return p + (q - p) * t; };
    env.discSize = mix(a.discSize, b.discSize);
    env.haloSize = mix(a.haloSize, b.haloSize);
    env.haloAlpha = mix(a.haloAlpha, b.haloAlpha);
    env.cloudAlpha = mix(a.cloudAlpha, b.cloudAlpha);
    env.starAlpha = mix(a.starAlpha, b.starAlpha);
    env.lampLevel = mix(a.lampLevel, b.lampLevel);
    env.shadowStrength = mix(a.shadowStrength, b.shadowStrength);
    env.fogEnd = mix(a.fogEnd, b.fogEnd);
}

// Sky colour in a direction: haze at the horizon fading to the zenith colour,
// plus a glow round the sun (strongest low down, which makes the sunset).
void Garden::skyColour(const float dir[3], float c[3]) const {
    const float elevation = dir[1];
    if (elevation >= 0.0f) {
        mix3(env.haze, env.zenith, std::sqrt(elevation), c);
    } else {
        const float ground[3] = { env.haze[0] * 0.75f, env.haze[1] * 0.78f, env.haze[2] * 0.72f };
        mix3(env.haze, ground, std::min(1.0f, -elevation * 3.0f), c);
    }
    const float g = std::max(0.0f, dir[0] * env.sunDir[0] + dir[1] * env.sunDir[1] + dir[2] * env.sunDir[2]);
    const float g2 = g * g, g8 = g2 * g2 * g2 * g2;
    const float amount = (0.9f * g8 + 0.3f * g2) * (1.0f - 0.6f * std::max(0.0f, elevation));
    for (int i = 0; i < 3; ++i) c[i] = clamp01(c[i] + env.glow[i] * amount);
}

float Garden::random() {
    seed = seed * 1664525u + 1013904223u;
    return (seed >> 8) / 16777216.0f;
}

void Garden::buildCollision() {
    boxes.clear();
    // Hedges round three sides; the building closes the fourth.
    boxes.push_back(BoundingBox(-14.4f, -44.4f, -13.6f, -20.5f));
    boxes.push_back(BoundingBox(13.6f, -44.4f, 14.4f, -20.5f));
    boxes.push_back(BoundingBox(-14.4f, -44.4f, 14.4f, -43.6f));
    boxes.push_back(BoundingBox(FOUNTAIN_X - BASIN_R, FOUNTAIN_Z - BASIN_R, FOUNTAIN_X + BASIN_R, FOUNTAIN_Z + BASIN_R));
    boxes.push_back(BoundingBox(ORRERY_X - 1.0f, ORRERY_Z - 1.0f, ORRERY_X + 1.0f, ORRERY_Z + 1.0f));
    for (const Tree& t : TREES) boxes.push_back(BoundingBox(t.x - 0.3f, t.z - 0.3f, t.x + 0.3f, t.z + 0.3f));
    for (const Bench& b : BENCHES) {
        const bool turned = std::fabs(b.rotY) > 45.0f;
        const float hx = turned ? 0.3f : 0.85f, hz = turned ? 0.85f : 0.3f;
        boxes.push_back(BoundingBox(b.x - hx, b.z - hz, b.x + hx, b.z + hz));
    }
    for (const auto& l : LAMPS) boxes.push_back(BoundingBox(l[0] - 0.15f, l[1] - 0.15f, l[0] + 0.15f, l[1] + 0.15f));
}

void Garden::init() {
    const int N = 128;
    std::vector<unsigned char> img(N * N * 3);

    // Grass: green noise with a few bright blades
    for (int i = 0; i < N * N; ++i) {
        float shade = 0.8f + 0.4f * random();
        if (random() < 0.08f) shade *= 1.25f;
        img[i * 3 + 0] = byte(0.28f * shade);
        img[i * 3 + 1] = byte(0.52f * shade);
        img[i * 3 + 2] = byte(0.18f * shade);
    }
    grassTex = makeTexture(img, N);

    // Paving: 4 x 4 stone slabs with mortar joints
    float slab[16];
    for (float& s : slab) s = 0.8f + 0.2f * random();
    for (int y = 0; y < N; ++y)
        for (int x = 0; x < N; ++x) {
            unsigned char* p = &img[(y * N + x) * 3];
            if (x % 32 < 2 || y % 32 < 2) { p[0] = byte(0.35f); p[1] = byte(0.33f); p[2] = byte(0.30f); continue; }
            const float s = slab[(y / 32) * 4 + x / 32] * (0.92f + 0.16f * random());
            p[0] = byte(0.74f * s); p[1] = byte(0.70f * s); p[2] = byte(0.62f * s);
        }
    paveTex = makeTexture(img, N);

    // Sandstone blocks in running bond, for the outside of the building
    float block[8];
    for (float& s : block) s = 0.85f + 0.15f * random();
    for (int y = 0; y < N; ++y)
        for (int x = 0; x < N; ++x) {
            unsigned char* p = &img[(y * N + x) * 3];
            const int row = y / 32, shifted = (x + (row % 2) * 32) % N;
            if (y % 32 < 2 || shifted % 64 < 2) { p[0] = byte(0.55f); p[1] = byte(0.50f); p[2] = byte(0.43f); continue; }
            const float s = block[(row * 2 + shifted / 64) % 8] * (0.94f + 0.12f * random());
            p[0] = byte(0.88f * s); p[1] = byte(0.79f * s); p[2] = byte(0.64f * s);
        }
    stoneTex = makeTexture(img, N);

    GLUquadric* q = gluNewQuadric();
    gluQuadricNormals(q, GLU_SMOOTH);
    quadric = q;

    glDisable(GL_LIGHT7); // the sun: set up afresh by each beginSunlight

    // Stars: random directions above the horizon, a few much brighter
    for (int i = 0; i < 420; ++i) {
        const float az = random() * 2.0f * PI_F, el = std::asin(0.06f + 0.94f * random());
        const float b = random();
        stars.push_back({ std::cos(el) * std::cos(az), std::sin(el), std::cos(el) * std::sin(az),
                          0.35f + 0.65f * b * b * b });
    }
    // Fireflies: a home position each, near the hedges and trees
    for (int i = 0; i < 46; ++i) {
        const float side = random();
        float x, z;
        if (side < 0.3f)      { x = -12.8f + random() * 1.5f; z = -43.0f + random() * 22.0f; }
        else if (side < 0.6f) { x = 11.3f + random() * 1.5f;  z = -43.0f + random() * 22.0f; }
        else                  { x = -12.0f + random() * 24.0f; z = -42.8f + random() * 3.0f; }
        fireflies.insert(fireflies.end(), { x, 0.4f + random() * 1.6f, z, random() * 6.28f });
    }

    // Fountain drops, spread along their paths so the jet starts full
    drops.resize(DROPS);
    for (Drop& d : drops) {
        spawn(d);
        const float t = random() * 1.0f;
        d.x += d.vx * t;
        d.z += d.vz * t;
        d.y += d.vy * t - 4.9f * t * t;
        d.vy -= 9.8f * t;
        if (d.y < WATER_Y) spawn(d);
    }
}

void Garden::spawn(Drop& d) {
    const float a = random() * 2.0f * PI_F, s = 0.55f + 0.75f * random();
    d.x = 0.0f;
    d.y = 1.6f;
    d.z = 0.0f;
    d.vx = std::cos(a) * s;
    d.vz = std::sin(a) * s;
    d.vy = 3.9f + 0.7f * random();
}

void Garden::update(float deltaTime) {
    time += deltaTime;
    // Particle system: each drop falls under gravity, then is re-emitted.
    for (Drop& d : drops) {
        d.vy -= 9.8f * deltaTime;
        d.x += d.vx * deltaTime;
        d.y += d.vy * deltaTime;
        d.z += d.vz * deltaTime;
        if (d.y < WATER_Y) spawn(d);
    }
    // Move the time of day towards the one asked for (about 2 s per step)
    const float goal = (float)target;
    if (phase != goal) {
        const float stepSize = 0.55f * deltaTime;
        phase = std::fabs(goal - phase) <= stepSize ? goal : phase + (goal > phase ? stepSize : -stepSize);
        updateEnvironment();
    }
}

// The gallery lights (0-6) are saved with all their settings, then lights 0-3
// become the four garden lamps (point lights, fading in towards night) and
// light 7 the sun or moon (a directional light, w = 0).
void Garden::beginSunlight() const {
    glPushAttrib(GL_LIGHTING_BIT);
    ++sunDepth;
    if (!glIsEnabled(GL_LIGHTING)) return;
    for (int i = 0; i < 7; ++i) glDisable(GL_LIGHT0 + i);

    const GLfloat black[] = { 0.0f, 0.0f, 0.0f, 1.0f };
    const GLfloat sunPos[] = { env.sunDir[0], env.sunDir[1], env.sunDir[2], 0.0f };
    const GLfloat sunDiffuse[] = { env.sunColour[0], env.sunColour[1], env.sunColour[2], 1.0f };
    const GLfloat sunSpecular[] = { env.sunColour[0] * 0.7f, env.sunColour[1] * 0.7f, env.sunColour[2] * 0.7f, 1.0f };
    const GLfloat sunAmbient[] = { env.ambient[0], env.ambient[1], env.ambient[2], 1.0f };
    glLightfv(GL_LIGHT7, GL_DIFFUSE, sunDiffuse);
    glLightfv(GL_LIGHT7, GL_SPECULAR, sunSpecular);
    glLightfv(GL_LIGHT7, GL_AMBIENT, sunAmbient);
    glLightfv(GL_LIGHT7, GL_POSITION, sunPos); // follows the current view matrix
    glEnable(GL_LIGHT7);
    // The scene-wide ambient light (0.22 in the galleries) fades out at night
    const float a = 0.22f * (1.0f - 0.8f * env.starAlpha);
    const GLfloat globalAmbient[] = { a, a, a * (1.0f + 0.4f * env.starAlpha), 1.0f };
    glLightModelfv(GL_LIGHT_MODEL_AMBIENT, globalAmbient);

    if (env.lampLevel < 0.02f) return;
    const float k = env.lampLevel * 1.3f;
    const GLfloat lampDiffuse[] = { 1.0f * k, 0.78f * k, 0.48f * k, 1.0f };
    for (int i = 0; i < 4; ++i) {
        const GLenum light = GL_LIGHT0 + i;
        const GLfloat position[] = { LAMPS[i][0], 2.75f, LAMPS[i][1], 1.0f };
        glLightfv(light, GL_POSITION, position);
        glLightfv(light, GL_DIFFUSE, lampDiffuse);
        glLightfv(light, GL_SPECULAR, lampDiffuse);
        glLightfv(light, GL_AMBIENT, black);
        glLightf(light, GL_SPOT_CUTOFF, 180.0f); // shine all round
        glLightf(light, GL_SPOT_EXPONENT, 0.0f);
        glLightf(light, GL_CONSTANT_ATTENUATION, 1.0f);
        glLightf(light, GL_LINEAR_ATTENUATION, 0.0f);
        glLightf(light, GL_QUADRATIC_ATTENUATION, 0.10f);
        glEnable(light);
    }
}

void Garden::endSunlight() const {
    if (sunDepth == 0) return;
    --sunDepth;
    glPopAttrib(); // the gallery lights come back exactly as they were
}

void Garden::castShadow(const std::function<void()>& drawCaster) const {
    float m[16];
    shadowMatrix(m, env.sunDir, 0.02f);
    glPushAttrib(GL_ENABLE_BIT | GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT |
                 GL_POLYGON_BIT | GL_LIGHTING_BIT | GL_CURRENT_BIT | GL_TEXTURE_BIT);
    glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
    glDepthMask(GL_FALSE);
    glDisable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_CULL_FACE); // flattening can turn polygons round
    glEnable(GL_POLYGON_OFFSET_FILL);
    glPolygonOffset(-3.0f, -3.0f);
    // Only on visible garden ground; set the shadow bit there
    glEnable(GL_STENCIL_TEST);
    glStencilFunc(GL_EQUAL, GROUND_BIT | SHADOW_BIT, GROUND_BIT);
    glStencilOp(GL_KEEP, GL_KEEP, GL_REPLACE);
    glStencilMask(SHADOW_BIT);
    glPushMatrix();
    glMultMatrixf(m); // squash onto the ground along the light
    drawCaster();
    glPopMatrix();
    glPopAttrib();
}

void Garden::drawShadows() const {
    glPushAttrib(GL_ENABLE_BIT | GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT |
                 GL_POLYGON_BIT | GL_CURRENT_BIT);
    glDisable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_CULL_FACE);
    glDisable(GL_FOG);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    glEnable(GL_POLYGON_OFFSET_FILL); // depth-tested, so nothing standing in front is darkened
    glPolygonOffset(-3.0f, -3.0f);
    glEnable(GL_STENCIL_TEST);
    glStencilFunc(GL_EQUAL, SHADOW_BIT, SHADOW_BIT);
    glStencilOp(GL_KEEP, GL_KEEP, GL_ZERO); // each pixel darkened once only
    glStencilMask(SHADOW_BIT);
    glColor4f(0.02f, 0.02f, 0.06f, env.shadowStrength);
    glBegin(GL_QUADS);
    glVertex3f(-70.0f, 0.02f, -120.0f); glVertex3f(-70.0f, 0.02f, -20.0f);
    glVertex3f(70.0f, 0.02f, -20.0f);   glVertex3f(70.0f, 0.02f, -120.0f);
    glEnd();
    glPopAttrib();
}

void Garden::blobShadow(float x, float z, float radius, float strength) {
    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_POLYGON_BIT);
    glDisable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_CULL_FACE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    glEnable(GL_POLYGON_OFFSET_FILL);
    glPolygonOffset(-2.0f, -2.0f);
    glBegin(GL_TRIANGLE_FAN);
    glColor4f(0.02f, 0.02f, 0.04f, strength);
    glVertex3f(x, 0.015f, z);
    glColor4f(0.02f, 0.02f, 0.04f, 0.0f);
    for (int i = 0; i <= 24; ++i) {
        const float a = i * 2.0f * PI_F / 24.0f;
        glVertex3f(x + std::cos(a) * radius, 0.015f, z + std::sin(a) * radius);
    }
    glEnd();
    glPopAttrib();
}

// ----- sky --------------------------------------------------------------------
void Garden::drawSky(const Vector3& eye) const {
    glPushAttrib(GL_ENABLE_BIT | GL_DEPTH_BUFFER_BIT | GL_CURRENT_BIT | GL_COLOR_BUFFER_BIT);
    glDisable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_CULL_FACE);
    glDisable(GL_FOG);
    glDisable(GL_DEPTH_TEST);
    glDepthMask(GL_FALSE);
    glPushMatrix();
    glTranslatef(eye.x, eye.y, eye.z); // the sky moves with the viewer: it is "at infinity"

    // Dome: a colour for every vertex from its direction (Gouraud-blended between)
    const float R = 60.0f;
    for (int e = -90; e < 90; e += 5) {
        const float a0 = e * PI_F / 180.0f, a1 = (e + 5) * PI_F / 180.0f;
        glBegin(GL_QUAD_STRIP);
        for (int az = 0; az <= 360; az += 10) {
            const float b = az * PI_F / 180.0f;
            for (float a : { a1, a0 }) {
                const float dir[3] = { std::cos(a) * std::cos(b), std::sin(a), std::cos(a) * std::sin(b) };
                float c[3];
                skyColour(dir, c);
                glColor3fv(c);
                glVertex3f(R * dir[0], R * dir[1], R * dir[2]);
            }
        }
        glEnd();
    }

    glEnable(GL_BLEND);
    // Stars, twinkling, fading in as the sky darkens
    if (env.starAlpha > 0.01f) {
        glBlendFunc(GL_SRC_ALPHA, GL_ONE);
        glEnable(GL_POINT_SMOOTH);
        for (int pass = 0; pass < 2; ++pass) { // faint ones small, bright ones bigger
            glPointSize(pass == 0 ? 1.5f : 2.6f);
            glBegin(GL_POINTS);
            for (size_t i = 0; i < stars.size(); ++i) {
                const Star& s = stars[i];
                if ((s.brightness > 0.7f) != (pass == 1)) continue;
                const float twinkle = 0.75f + 0.25f * std::sin(time * (2.0f + (i % 5)) + i);
                glColor4f(0.85f, 0.9f, 1.0f, env.starAlpha * s.brightness * twinkle);
                glVertex3f(s.x * 58.0f, s.y * 58.0f, s.z * 58.0f);
            }
            glEnd();
        }
        glDisable(GL_POINT_SMOOTH);
    }

    // Two rings of distant hills; the far ring is bluer (aerial perspective).
    // Their colour is scaled by the light of the time of day.
    const float light[3] = { std::min(1.0f, env.ambient[0] * 1.2f + env.sunColour[0] * 0.75f),
                             std::min(1.0f, env.ambient[1] * 1.2f + env.sunColour[1] * 0.75f),
                             std::min(1.0f, env.ambient[2] * 1.2f + env.sunColour[2] * 0.75f) };
    for (int ring = 0; ring < 2; ++ring) {
        const float r = ring == 0 ? 56.0f : 50.0f;
        const float base[3] = { ring == 0 ? 0.55f : 0.40f, ring == 0 ? 0.64f : 0.54f, ring == 0 ? 0.68f : 0.45f };
        float top[3];
        mix3(env.haze, base, 0.35f + 0.65f * light[1], top);
        for (int i = 0; i < 3; ++i) top[i] *= 0.1f + 0.9f * light[i] * light[i];
        glBegin(GL_QUAD_STRIP);
        for (int az = 0; az <= 360; az += 4) {
            const float b = az * PI_F / 180.0f;
            const float h = (ring == 0 ? 5.0f : 2.6f) + 2.2f * std::sin(3.0f * b + ring) +
                            1.4f * std::sin(7.0f * b + 1.0f + ring * 2.0f) + 0.7f * std::sin(13.0f * b + 2.0f);
            glColor3fv(top);
            glVertex3f(r * std::cos(b), h - eye.y, r * std::sin(b));
            glColor3fv(env.haze);
            glVertex3f(r * std::cos(b), -eye.y - 3.0f, r * std::sin(b));
        }
        glEnd();
    }

    // Sun or moon: additive halo, then the disc. Drawn after the hills so a
    // low sunset sun glows over them.
    const float* s = env.sunDir;
    const float centre[3] = { s[0] * 57.0f, s[1] * 57.0f, s[2] * 57.0f };
    float right[3] = { -s[2], 0.0f, s[0] };
    const float rl = std::sqrt(right[0] * right[0] + right[2] * right[2]);
    right[0] /= rl; right[2] /= rl;
    const float up[3] = { right[1] * s[2] - right[2] * s[1], right[2] * s[0] - right[0] * s[2],
                          right[0] * s[1] - right[1] * s[0] };
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    puff(centre, right, up, env.haloSize, env.haloSize, env.haloColour, env.haloAlpha);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    puff(centre, right, up, env.discSize, env.discSize, env.discColour, 1.0f);
    puff(centre, right, up, env.discSize * 0.66f, env.discSize * 0.66f, env.discColour, 1.0f);

    // Clouds drifting slowly round the sky, lit by the time of day
    const float* cloud = env.cloud;
    for (int i = 0; i < 9; ++i) {
        const float az = (i * 40.0f + 17.0f + time * 0.4f) * PI_F / 180.0f;
        const float el = (13.0f + (i * 37) % 20) * PI_F / 180.0f;
        const float dir[3] = { std::cos(el) * std::cos(az), std::sin(el), std::cos(el) * std::sin(az) };
        const float side[3] = { -std::sin(az), 0.0f, std::cos(az) };
        const float lift[3] = { 0.0f, 1.0f, 0.0f };
        for (int j = 0; j < 3; ++j) {
            const float offset = (j - 1) * 3.6f, rise = (j == 1) ? 1.0f : 0.0f;
            const float c[3] = { dir[0] * 55.0f + side[0] * offset, dir[1] * 55.0f + rise,
                                 dir[2] * 55.0f + side[2] * offset };
            puff(c, side, lift, j == 1 ? 6.0f : 4.6f, j == 1 ? 2.3f : 1.7f, cloud, env.cloudAlpha);
        }
    }

    glPopMatrix();
    glPopAttrib();
}

// ----- ground, hedges, building facade ------------------------------------------
void Garden::drawGround() const {
    // Mark the visible ground in the stencil buffer: shadows may fall only there
    glStencilMask(0xFF);
    glClear(GL_STENCIL_BUFFER_BIT); // the floor reflections are already finished
    glEnable(GL_STENCIL_TEST);
    glStencilFunc(GL_ALWAYS, GROUND_BIT, GROUND_BIT);
    glStencilOp(GL_KEEP, GL_KEEP, GL_REPLACE);
    glStencilMask(GROUND_BIT);

    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, grassTex);
    material(0.85f, 0.95f, 0.8f, 5.0f, 0.02f);
    glBegin(GL_QUADS);
    glNormal3f(0.0f, 1.0f, 0.0f);
    for (float x = -70.0f; x < 70.0f; x += 5.0f)
        for (float z = -120.0f; z < -20.0f; z += 5.0f) {
            glTexCoord2f(x / 2.5f, z / 2.5f);                 glVertex3f(x, 0.0f, z);
            glTexCoord2f(x / 2.5f, (z + 5.0f) / 2.5f);        glVertex3f(x, 0.0f, z + 5.0f);
            glTexCoord2f((x + 5.0f) / 2.5f, (z + 5.0f) / 2.5f); glVertex3f(x + 5.0f, 0.0f, z + 5.0f);
            glTexCoord2f((x + 5.0f) / 2.5f, z / 2.5f);        glVertex3f(x + 5.0f, 0.0f, z);
        }
    glEnd();

    // Paving sits just above the grass
    glEnable(GL_POLYGON_OFFSET_FILL);
    glPolygonOffset(-1.0f, -1.0f);
    glBindTexture(GL_TEXTURE_2D, paveTex);
    material(0.95f, 0.95f, 0.95f, 15.0f, 0.15f);
    auto slab = [](float x0, float z0, float x1, float z1) {
        glTexCoord2f(x0 / 2.0f, z0 / 2.0f); glVertex3f(x0, 0.005f, z0);
        glTexCoord2f(x0 / 2.0f, z1 / 2.0f); glVertex3f(x0, 0.005f, z1);
        glTexCoord2f(x1 / 2.0f, z1 / 2.0f); glVertex3f(x1, 0.005f, z1);
        glTexCoord2f(x1 / 2.0f, z0 / 2.0f); glVertex3f(x1, 0.005f, z0);
    };
    glBegin(GL_QUADS);
    glNormal3f(0.0f, 1.0f, 0.0f);
    slab(-1.5f, -28.8f, 1.5f, -20.0f);   // from the door to the fountain
    slab(7.0f, -38.6f, 10.0f, -35.4f);   // round the orrery
    glEnd();
    glBegin(GL_QUADS);                   // fountain to orrery
    glTexCoord2f(1.0f, -17.0f); glVertex3f(2.0f, 0.005f, -34.2f);
    glTexCoord2f(1.0f, -17.6f); glVertex3f(2.6f, 0.005f, -35.3f);
    glTexCoord2f(3.6f, -18.6f); glVertex3f(7.2f, 0.005f, -37.6f);
    glTexCoord2f(3.6f, -18.0f); glVertex3f(7.2f, 0.005f, -36.3f);
    glEnd();
    // Ring round the fountain
    glBegin(GL_QUAD_STRIP);
    for (int i = 0; i <= 48; ++i) {
        const float a = i * 2.0f * PI_F / 48.0f, c = std::cos(a), s = std::sin(a);
        glTexCoord2f(a * 2.0f, 0.0f); glVertex3f(FOUNTAIN_X + c * 3.7f, 0.005f, FOUNTAIN_Z + s * 3.7f);
        glTexCoord2f(a * 2.0f, 0.6f); glVertex3f(FOUNTAIN_X + c * 2.5f, 0.005f, FOUNTAIN_Z + s * 2.5f);
    }
    glEnd();
    glDisable(GL_POLYGON_OFFSET_FILL);
    glDisable(GL_TEXTURE_2D);
    glStencilMask(0xFF);
    glDisable(GL_STENCIL_TEST);
}

void Garden::drawHedges() const {
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, grassTex);
    material(0.45f, 0.62f, 0.40f, 5.0f, 0.03f);
    texturedBox(-14.4f, 0.0f, -44.4f, -13.6f, 2.2f, -20.04f, 0.8f);
    texturedBox(13.6f, 0.0f, -44.4f, 14.4f, 2.2f, -20.04f, 0.8f);
    texturedBox(-13.6f, 0.0f, -44.4f, 13.6f, 2.2f, -43.6f, 0.8f);
    glDisable(GL_TEXTURE_2D);
}

void Garden::drawFacade() const {
    // Outside face of the back wall, with the garden door at x -2..2, y 0..3
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, stoneTex);
    material(1.0f, 1.0f, 1.0f, 8.0f, 0.05f);
    const float z = -20.04f;
    auto wall = [z](float x0, float y0, float x1, float y1) {
        glTexCoord2f(x0 / 2.0f, y0 / 2.0f); glVertex3f(x0, y0, z);
        glTexCoord2f(x1 / 2.0f, y0 / 2.0f); glVertex3f(x1, y0, z);
        glTexCoord2f(x1 / 2.0f, y1 / 2.0f); glVertex3f(x1, y1, z);
        glTexCoord2f(x0 / 2.0f, y1 / 2.0f); glVertex3f(x0, y1, z);
    };
    glBegin(GL_QUADS);
    glNormal3f(0.0f, 0.0f, -1.0f);
    wall(-20.0f, 0.0f, -2.0f, 4.0f);
    wall(2.0f, 0.0f, 20.0f, 4.0f);
    wall(-2.0f, 3.0f, 2.0f, 4.0f);
    glEnd();

    // Cornice along the top and a frame round the door
    material(0.78f, 0.72f, 0.62f, 8.0f, 0.05f);
    texturedBox(-20.0f, 3.95f, -20.4f, 20.0f, 4.25f, -20.0f, 2.0f);
    material(0.55f, 0.50f, 0.44f, 8.0f, 0.05f);
    texturedBox(-2.35f, 0.0f, -20.25f, -2.0f, 3.3f, -20.0f, 1.0f);
    texturedBox(2.0f, 0.0f, -20.25f, 2.35f, 3.3f, -20.0f, 1.0f);
    texturedBox(-2.35f, 3.0f, -20.25f, 2.35f, 3.3f, -20.0f, 1.0f);
    glDisable(GL_TEXTURE_2D);
}

// ----- fountain ------------------------------------------------------------------
void Garden::drawFountain(bool shadowOnly) const {
    glPushMatrix();
    glTranslatef(FOUNTAIN_X, 0.0f, FOUNTAIN_Z);

    material(0.86f, 0.83f, 0.77f, 20.0f, 0.15f);
    cylinder(quadric, BASIN_R, BASIN_R, 0.55f, 48);                  // outer wall
    if (shadowOnly) { // the basin's outline, pedestal and bowl are enough
        glPushMatrix();
        glTranslatef(0.0f, 0.55f, 0.0f);
        disk(quadric, 0.0f, BASIN_R, 48);
        glPopMatrix();
        cylinder(quadric, 0.22f, 0.18f, 1.3f);
        glTranslatef(0.0f, 1.28f, 0.0f);
        cylinder(quadric, 0.22f, 0.95f, 0.25f, 32);
        glPopMatrix();
        return;
    }
    gluQuadricOrientation((GLUquadric*)quadric, GLU_INSIDE);
    cylinder(quadric, WATER_R, WATER_R, 0.55f, 48);                  // inner wall
    gluQuadricOrientation((GLUquadric*)quadric, GLU_OUTSIDE);
    glPushMatrix();
    glTranslatef(0.0f, 0.55f, 0.0f);
    disk(quadric, WATER_R, BASIN_R, 48);                             // rim
    glPopMatrix();
    material(0.30f, 0.34f, 0.36f);
    glPushMatrix();
    glTranslatef(0.0f, 0.08f, 0.0f);
    disk(quadric, 0.0f, WATER_R, 48);                                // basin floor
    glPopMatrix();

    // Pedestal and upper bowl
    material(0.86f, 0.83f, 0.77f, 20.0f, 0.15f);
    cylinder(quadric, 0.22f, 0.18f, 1.3f);
    glPushMatrix();
    glTranslatef(0.0f, 1.28f, 0.0f);
    cylinder(quadric, 0.22f, 0.95f, 0.25f, 32);
    glPopMatrix();
    glPushMatrix();
    glTranslatef(0.0f, 1.53f, 0.0f);
    disk(quadric, 0.88f, 0.95f, 32);
    glPopMatrix();

    // Water with travelling ripples; normals from the slope of the surface
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    const GLfloat water[] = { 0.22f, 0.48f, 0.70f, 0.78f };
    const GLfloat shine[] = { 0.9f, 0.9f, 0.9f, 1.0f };
    glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE, water);
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, shine);
    glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, 90.0f);
    glColor4fv(water);
    auto ripple = [this](float radius, float y, int rings) {
        for (int i = 0; i < rings; ++i) {
            const float r0 = radius * i / rings, r1 = radius * (i + 1) / rings;
            glBegin(GL_QUAD_STRIP);
            for (int j = 0; j <= 40; ++j) {
                const float a = j * 2.0f * PI_F / 40.0f, c = std::cos(a), s = std::sin(a);
                for (float r : { r1, r0 }) {
                    const float h = 0.012f * std::sin(r * 9.0f - time * 4.0f);
                    const float slope = 0.108f * std::cos(r * 9.0f - time * 4.0f);
                    glNormal3f(-slope * c, 1.0f, -slope * s);
                    glVertex3f(c * r, y + h, s * r);
                }
            }
            glEnd();
        }
    };
    ripple(WATER_R, WATER_Y, 10);
    ripple(0.88f, 1.5f, 4);

    // The jet: each drop drawn as a short streak along its velocity, catching
    // the light of the sky (and the lamps at night)
    const GLboolean lit = glIsEnabled(GL_LIGHTING);
    glDisable(GL_LIGHTING);
    glDepthMask(GL_FALSE);
    glLineWidth(1.6f);
    const float l = 0.35f + 0.65f * std::max(env.sunColour[1], 0.6f * env.lampLevel);
    glColor4f(0.82f * l, 0.92f * l, 1.0f * l, 0.6f);
    glBegin(GL_LINES);
    for (const Drop& d : drops) {
        glVertex3f(d.x, d.y, d.z);
        glVertex3f(d.x - d.vx * 0.04f, d.y - d.vy * 0.04f, d.z - d.vz * 0.04f);
    }
    glEnd();
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
    if (lit) glEnable(GL_LIGHTING);
    glPopMatrix();

    sign(FOUNTAIN_X, 3.4f, FOUNTAIN_Z, 0.0f, "FOUNTAIN", "particle system: 700 drops under gravity");
}

// ----- trees, benches, lamps ------------------------------------------------------
void Garden::drawTree(float x, float z, int kind, float phase) const {
    glPushMatrix();
    glTranslatef(x, 0.0f, z);
    material(0.36f, 0.24f, 0.15f, 5.0f, 0.05f);
    cylinder(quadric, 0.2f, 0.12f, kind == 0 ? 1.4f : 1.9f, 12);

    // The crown sways about the top of the trunk (a child transform)
    glTranslatef(0.0f, kind == 0 ? 1.2f : 1.8f, 0.0f);
    glRotatef(1.8f * std::sin(time * 1.1f + phase), 1.0f, 0.0f, 0.4f);
    if (kind == 0) { // conifer: stacked cones
        material(0.16f, 0.40f, 0.22f, 8.0f, 0.05f);
        const float sizes[3][2] = { { 1.3f, 1.7f }, { 1.0f, 1.5f }, { 0.7f, 1.3f } };
        for (int i = 0; i < 3; ++i) {
            glPushMatrix();
            glTranslatef(0.0f, i * 0.8f, 0.0f);
            glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
            glutSolidCone(sizes[i][0], sizes[i][1], 18, 2);
            glPopMatrix();
        }
    } else {         // broadleaf: cluster of spheres
        material(0.30f, 0.55f, 0.24f, 8.0f, 0.05f);
        const float puffs[5][4] = { { 0, 0.9f, 0, 1.1f }, { 0.6f, 0.6f, 0.2f, 0.8f }, { -0.55f, 0.7f, -0.2f, 0.8f },
                                    { 0.1f, 0.6f, 0.6f, 0.75f }, { -0.1f, 1.5f, -0.1f, 0.7f } };
        for (const auto& p : puffs) {
            glPushMatrix();
            glTranslatef(p[0], p[1], p[2]);
            glutSolidSphere(p[3], 16, 12);
            glPopMatrix();
        }
    }
    glPopMatrix();
}

void Garden::drawBench(float x, float z, float rotY) const {
    glPushMatrix();
    glTranslatef(x, 0.0f, z);
    glRotatef(rotY, 0.0f, 1.0f, 0.0f); // the sitter faces +z
    material(0.20f, 0.20f, 0.22f, 30.0f, 0.4f); // cast-iron ends
    for (float side : { -0.72f, 0.72f }) {
        glPushMatrix();
        glTranslatef(side, 0.22f, 0.0f);
        box(0.06f, 0.44f, 0.5f);
        glTranslatef(0.0f, 0.38f, -0.24f);
        box(0.06f, 0.5f, 0.06f);
        glPopMatrix();
    }
    material(0.58f, 0.38f, 0.22f, 15.0f, 0.1f); // wooden slats
    for (int i = 0; i < 4; ++i) {
        glPushMatrix();
        glTranslatef(0.0f, 0.46f, -0.18f + i * 0.12f);
        box(1.6f, 0.04f, 0.09f);
        glPopMatrix();
    }
    for (int i = 0; i < 2; ++i) {
        glPushMatrix();
        glTranslatef(0.0f, 0.66f + i * 0.17f, -0.27f);
        glRotatef(-12.0f, 1.0f, 0.0f, 0.0f);
        box(1.6f, 0.1f, 0.04f);
        glPopMatrix();
    }
    glPopMatrix();
}

void Garden::drawLamp(float x, float z) const {
    glPushMatrix();
    glTranslatef(x, 0.0f, z);
    material(0.12f, 0.13f, 0.15f, 30.0f, 0.4f);
    cylinder(quadric, 0.09f, 0.05f, 2.6f, 12);
    glTranslatef(0.0f, 2.75f, 0.0f);
    material(1.0f, 0.86f, 0.55f, 10.0f, 0.2f, 0.3f + 0.9f * env.lampLevel); // globe, brighter at night
    glutSolidSphere(0.17, 16, 12);
    material(0.12f, 0.13f, 0.15f, 30.0f, 0.4f);
    glTranslatef(0.0f, 0.17f, 0.0f);
    glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
    glutSolidCone(0.16, 0.12, 12, 1);
    glPopMatrix();
}

// ----- orrery: a model solar system built from nested transforms -------------------
void Garden::drawOrrery(bool shadowOnly) const {
    glPushMatrix();
    glTranslatef(ORRERY_X, 0.0f, ORRERY_Z);
    material(0.82f, 0.82f, 0.85f, 25.0f, 0.3f);
    glPushMatrix();
    glTranslatef(0.0f, 0.5f, 0.0f);
    box(1.2f, 1.0f, 1.2f);
    glPopMatrix();
    material(0.80f, 0.62f, 0.28f, 60.0f, 0.8f); // brass
    glPushMatrix();
    glTranslatef(0.0f, 1.0f, 0.0f);
    cylinder(quadric, 0.12f, 0.035f, 1.05f, 12);
    glPopMatrix();

    glTranslatef(0.0f, 2.05f, 0.0f);
    material(1.0f, 0.78f, 0.25f, 10.0f, 0.3f, 0.9f); // sun
    glutSolidSphere(0.24, 24, 18);

    struct Planet { float radius, size, speed, r, g, b; bool moon, rings; };
    const Planet planets[] = {
        { 0.55f, 0.06f, 60.0f, 0.70f, 0.68f, 0.66f, false, false },
        { 0.85f, 0.09f, 35.0f, 0.25f, 0.55f, 0.95f, true, false },
        { 1.15f, 0.075f, 22.0f, 0.90f, 0.38f, 0.22f, false, false },
        { 1.50f, 0.14f, 12.0f, 0.95f, 0.72f, 0.40f, false, true }
    };
    for (int i = 0; i < 4; ++i) {
        const Planet& p = planets[i];
        glPushMatrix();
        glRotatef(time * p.speed + i * 80.0f, 0.0f, 1.0f, 0.0f); // orbit (parent: sun)
        material(0.80f, 0.62f, 0.28f, 60.0f, 0.8f);
        glPushMatrix();
        glTranslatef(p.radius * 0.5f, 0.0f, 0.0f);
        box(p.radius, 0.018f, 0.018f);                             // arm
        glPopMatrix();
        glTranslatef(p.radius, 0.0f, 0.0f);
        glRotatef(time * 90.0f, 0.0f, 1.0f, 0.0f);                 // spin (child: planet)
        material(p.r, p.g, p.b, 30.0f, 0.3f);
        glutSolidSphere(p.size, 16, 12);
        if (p.rings) {
            material(0.85f, 0.78f, 0.60f, 20.0f, 0.2f);
            glPushMatrix();
            glRotatef(70.0f, 1.0f, 0.0f, 0.0f);
            glScalef(1.0f, 1.0f, 0.15f);
            glutSolidTorus(0.025, 0.24, 8, 32);
            glPopMatrix();
        }
        if (p.moon) {
            glRotatef(time * 150.0f, 0.0f, 1.0f, 0.0f);            // orbit (grandchild: moon)
            glTranslatef(0.2f, 0.0f, 0.0f);
            material(0.85f, 0.85f, 0.82f, 20.0f, 0.2f);
            glutSolidSphere(0.035, 12, 8);
        }
        glPopMatrix();
    }
    glPopMatrix();

    if (!shadowOnly) sign(ORRERY_X, 3.0f, ORRERY_Z, 0.0f, "ORRERY", "object hierarchy: sun > planet > moon");
}

// ----- shadow casters and night lights -------------------------------------------------
void Garden::drawCasters() const {
    texturedBox(-14.4f, 0.0f, -44.4f, -13.6f, 2.2f, -20.04f, 0.8f);
    texturedBox(13.6f, 0.0f, -44.4f, 14.4f, 2.2f, -20.04f, 0.8f);
    texturedBox(-13.6f, 0.0f, -44.4f, 13.6f, 2.2f, -43.6f, 0.8f);
    drawFountain(true);
    for (int i = 0; i < (int)(sizeof(TREES) / sizeof(TREES[0])); ++i)
        drawTree(TREES[i].x, TREES[i].z, TREES[i].kind, i * 1.7f);
    for (const Bench& b : BENCHES) drawBench(b.x, b.z, b.rotY);
    for (const auto& l : LAMPS) drawLamp(l[0], l[1]);
    drawOrrery(true);
}

// Additive light: a warm pool on the ground under each lamp and a halo round
// its globe, plus fireflies by the hedges. All fade in towards night.
void Garden::drawNightLights() const {
    if (env.lampLevel < 0.02f) return;
    glPushAttrib(GL_ENABLE_BIT | GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_CURRENT_BIT |
                 GL_POLYGON_BIT | GL_POINT_BIT);
    glDisable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_CULL_FACE);
    glDisable(GL_FOG);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    glDepthMask(GL_FALSE);

    const float k = env.lampLevel;
    glEnable(GL_POLYGON_OFFSET_FILL);
    glPolygonOffset(-4.0f, -4.0f);
    for (const auto& l : LAMPS) {
        glBegin(GL_TRIANGLE_FAN);
        glColor4f(1.0f, 0.72f, 0.40f, 0.42f * k);
        glVertex3f(l[0], 0.03f, l[1]);
        glColor4f(1.0f, 0.72f, 0.40f, 0.0f);
        for (int i = 0; i <= 32; ++i) {
            const float a = i * 2.0f * PI_F / 32.0f;
            glVertex3f(l[0] + std::cos(a) * 3.6f, 0.03f, l[1] + std::sin(a) * 3.6f);
        }
        glEnd();
    }
    glDisable(GL_POLYGON_OFFSET_FILL);

    // Halos face the camera: its right and up axes are rows of the view matrix
    GLfloat m[16];
    glGetFloatv(GL_MODELVIEW_MATRIX, m);
    const float right[3] = { m[0], m[4], m[8] }, up[3] = { m[1], m[5], m[9] };
    const float warm[3] = { 1.0f, 0.78f, 0.45f };
    for (const auto& l : LAMPS) {
        const float c[3] = { l[0], 2.75f, l[1] };
        puff(c, right, up, 1.1f, 1.1f, warm, 0.55f * k);
    }

    // Fireflies drift round their home positions and blink
    glEnable(GL_POINT_SMOOTH);
    glPointSize(3.5f);
    glBegin(GL_POINTS);
    for (size_t i = 0; i + 3 < fireflies.size(); i += 4) {
        const float p = fireflies[i + 3], t = time * 0.5f;
        const float blink = std::max(0.0f, std::sin(time * 1.7f + p * 3.0f));
        glColor4f(0.75f, 1.0f, 0.35f, k * blink);
        glVertex3f(fireflies[i] + 0.8f * std::sin(t + p), fireflies[i + 1] + 0.3f * std::sin(t * 1.9f + p * 2.0f),
                   fireflies[i + 2] + 0.8f * std::cos(t * 0.8f + p));
    }
    glEnd();
    glPopAttrib();
}

// ----- everything outdoors -----------------------------------------------------------
void Garden::draw() const {
    glPushAttrib(GL_ENABLE_BIT | GL_LIGHTING_BIT | GL_CURRENT_BIT | GL_FOG_BIT | GL_POLYGON_BIT |
                 GL_COLOR_BUFFER_BIT | GL_LINE_BIT | GL_DEPTH_BUFFER_BIT);
    glDisable(GL_CULL_FACE);
    beginSunlight();

    // Distance fog in the same colour as the horizon haze
    const GLfloat fog[4] = { env.haze[0], env.haze[1], env.haze[2], 1.0f };
    glEnable(GL_FOG);
    glFogi(GL_FOG_MODE, GL_LINEAR);
    glFogfv(GL_FOG_COLOR, fog);
    glFogf(GL_FOG_START, 22.0f);
    glFogf(GL_FOG_END, env.fogEnd);

    drawGround();
    drawHedges();
    drawFacade();
    drawFountain();
    for (int i = 0; i < (int)(sizeof(TREES) / sizeof(TREES[0])); ++i)
        drawTree(TREES[i].x, TREES[i].z, TREES[i].kind, i * 1.7f);
    for (const Bench& b : BENCHES) drawBench(b.x, b.z, b.rotY);
    for (const auto& l : LAMPS) drawLamp(l[0], l[1]);
    drawOrrery();

    glDisable(GL_FOG);
    endSunlight();
    castShadow([this] { drawCasters(); }); // darkened later, with the robot's and the visitor's
    for (const Tree& t : TREES) blobShadow(t.x, t.z, 1.0f, 0.43f * env.shadowStrength); // soft contact shade under the crown
    drawNightLights();

    // Sign over the inside of the garden door
    glDisable(GL_LIGHTING);
    glPushMatrix();
    glTranslatef(0.0f, 3.35f, -19.97f);
    glColor3f(0.20f, 0.14f, 0.07f);
    glLineWidth(2.5f);
    strokeTextCentred(0.0f, 0.28f, "SCULPTURE GARDEN");
    glPopMatrix();
    glPopAttrib();
}
