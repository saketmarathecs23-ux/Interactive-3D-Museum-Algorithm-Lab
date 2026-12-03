#ifndef GARDEN_H
#define GARDEN_H

#include <vector>
#include "Camera.h"

// The open-air Sculpture Garden behind the Sculpture Gallery (x -14..14,
// z -44..-20): sky, sunlight and fog, grass and paving, hedges, trees,
// benches, lamps, a particle fountain and an orrery.
class Garden {
public:
    Garden();

    void init(); // after an OpenGL context exists
    void update(float deltaTime);

    void drawSky(const Vector3& eye) const; // first, with no depth writes
    void draw() const;                       // everything else, in sunlight
    const std::vector<BoundingBox>& collisionBoxes() const { return boxes; }

    // Sunlight replaces the gallery lights for things standing outside.
    static bool isOutside(float z) { return z < -20.0f; }
    void beginSunlight() const;
    void endSunlight() const;

    // Soft dark disc on the ground, standing in for a cast shadow.
    static void blobShadow(float x, float z, float radius, float strength = 0.35f);

private:
    struct Drop { float x, y, z, vx, vy, vz; };

    unsigned int grassTex, paveTex, stoneTex;
    void* quadric; // GLUquadric
    std::vector<Drop> drops;
    std::vector<BoundingBox> boxes;
    float time;
    unsigned int seed;
    mutable bool savedLights[8];
    mutable bool sunActive;

    float random(); // 0..1
    void spawn(Drop& d);
    void buildCollision();

    void drawGround() const;
    void drawHedges() const;
    void drawFacade() const;
    void drawFountain() const;
    void drawTree(float x, float z, int kind, float phase) const;
    void drawBench(float x, float z, float rotY) const;
    void drawLamp(float x, float z) const;
    void drawOrrery() const;
};

#endif // GARDEN_H
