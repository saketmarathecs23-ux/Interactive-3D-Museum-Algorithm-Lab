#ifndef GARDEN_H
#define GARDEN_H

#include <functional>
#include <vector>
#include "Camera.h"

// The open-air Sculpture Garden behind the Sculpture Gallery (x -14..14,
// z -44..-20): sky, sunlight and fog, grass and paving, hedges, trees,
// benches, lamps, a particle fountain and an orrery. Day, sunset and night
// blend smoothly into one another; things standing outside cast real
// shadows from the sun (or moon).
class Garden {
public:
    enum TimeOfDay { DAY, SUNSET, NIGHT, TIME_COUNT };

    Garden();

    void init(); // after an OpenGL context exists
    void update(float deltaTime);

    void drawSky(const Vector3& eye) const; // first, with no depth writes
    void draw() const;                       // everything else, in sunlight
    const std::vector<BoundingBox>& collisionBoxes() const { return boxes; }

    // Time of day: the change is blended over about two seconds.
    void setTimeOfDay(TimeOfDay t) { target = t; }
    void cycleTimeOfDay() { target = (TimeOfDay)((target + 1) % TIME_COUNT); }
    TimeOfDay timeOfDay() const { return target; }
    static const char* timeName(TimeOfDay t);

    // Sunlight (and lamplight at night) replaces the gallery lights for
    // things standing outside. Calls must be paired.
    static bool isOutside(float z) { return z < -20.0f; }
    void beginSunlight() const;
    void endSunlight() const;

    // Planar shadows, after draw(): castShadow squashes whatever drawCaster
    // draws onto the ground along the light and marks it in the stencil
    // buffer; drawShadows then darkens every marked pixel once.
    void castShadow(const std::function<void()>& drawCaster) const;
    void drawShadows() const;

    // Soft dark disc on the ground, standing in for a cast shadow indoors.
    static void blobShadow(float x, float z, float radius, float strength = 0.35f);

private:
    struct Drop { float x, y, z, vx, vy, vz; };
    struct Star { float x, y, z, brightness; };

    // Everything that changes between day, sunset and night
    struct Environment {
        float sunDir[3], sunColour[3], ambient[3];
        float haze[3], zenith[3], glow[3], cloud[3];
        float discColour[3], discSize, haloColour[3], haloSize, haloAlpha;
        float cloudAlpha, starAlpha, lampLevel, shadowStrength, fogEnd;
    };

    unsigned int grassTex, paveTex, stoneTex;
    void* quadric; // GLUquadric
    std::vector<Drop> drops;
    std::vector<Star> stars;
    std::vector<float> fireflies; // x, y, z, phase for each
    std::vector<BoundingBox> boxes;
    float time;
    unsigned int seed;
    TimeOfDay target;
    float phase; // 0 day, 1 sunset, 2 night; moves towards target
    Environment env;
    mutable int sunDepth; // nesting of beginSunlight

    float random(); // 0..1
    void spawn(Drop& d);
    void buildCollision();
    void updateEnvironment();
    void skyColour(const float dir[3], float c[3]) const;

    void drawGround() const;
    void drawHedges() const;
    void drawFacade() const;
    void drawFountain(bool shadowOnly = false) const;
    void drawTree(float x, float z, int kind, float phase) const;
    void drawBench(float x, float z, float rotY) const;
    void drawLamp(float x, float z) const;
    void drawOrrery(bool shadowOnly = false) const;
    void drawCasters() const;
    void drawNightLights() const;
};

#endif // GARDEN_H
