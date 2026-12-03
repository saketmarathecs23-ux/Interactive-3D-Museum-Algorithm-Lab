#ifndef INSTALLATIONS_H
#define INSTALLATIONS_H

#include <string>
#include "Camera.h" // Vector3

// Three interactive 3-D pieces that stand on the floor:
//   - Sierpinski gasket (Sculpture Gallery), compiled into display lists
//   - hidden-surface bench (Algorithm Lab): depth buffer, depth sort, culling
//   - soft ball (Sculpture Gallery): collision, spring force and deformation
//   - clipping volume (3-D and VR Lab): six clip planes cut a moving solid
class Installations {
public:
    Installations();

    void update(float deltaTime);
    // allowTricks: hidden-surface tricks only make sense from inside the lab,
    // where no wall can stand between the visitor and the bench.
    // sculptureRoom / lab: whether those rooms can be seen (visibility culling)
    void draw(bool allowTricks, const Vector3& viewer, bool sculptureRoom = true, bool lab = true,
              bool lab2 = true);

    // Sierpinski gasket
    void cycleGasketLevel() { gasketLevel = (gasketLevel + 1) % LEVELS; }
    int getGasketLevel() const { return gasketLevel; }

    // Hidden-surface bench
    void cycleVisibility() { visibility = (visibility + 1) % 3; }
    void toggleCulling() { culling = !culling; }
    void toggleWireframe() { wireframe = !wireframe; }
    std::string visibilityName() const;
    bool isCulling() const { return culling; }
    bool isWireframe() const { return wireframe; }

    // Soft ball
    bool pickBall(const Vector3& eye, const Vector3& dir, float range) const;
    void press(const Vector3& eye, const Vector3& dir); // start poking where the ray hits
    void release() { pressed = false; }
    bool isBallActive() const { return pressed || dent > 0.004f; }
    float contactForce() const { return shownForce; } // newtons
    float dentDepth() const { return dent; }          // metres
    float maxForce() const;

private:
    static const int LEVELS = 6;

    unsigned int gasketLists; // first of LEVELS display lists, 0 until compiled
    int gasketLevel;
    float spin;

    int visibility; // 0 depth buffer, 1 none, 2 painter's depth sort
    bool culling, wireframe;
    float benchTime;

    bool pressed;
    Vector3 contact; // unit vector from the ball's centre to the contact point
    float dent, dentSpeed, shownForce;

    void buildGasketLists();
    void drawGasket();
    void drawBench(bool allowTricks, const Vector3& viewer) const;
    void drawBall() const;
    void drawClipVolume() const;
};

#endif // INSTALLATIONS_H
