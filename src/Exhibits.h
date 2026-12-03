#ifndef EXHIBITS_H
#define EXHIBITS_H

#include <memory>
#include <vector>

// An exhibit draws one animated algorithm on a flat 150 x 100 canvas
// (origin bottom-left, y up). The same drawing code is used for the wall
// screen in the 3-D room and for the full-screen view.
class Exhibit {
public:
    static const int CANVAS_W = 150;
    static const int CANVAS_H = 100;

    Exhibit() : clock(0.0f), paused(false) {}
    virtual ~Exhibit() {}

    virtual void draw() const = 0;
    virtual const char* help() const = 0;  // exhibit-specific controls
    virtual void cycle(int /*dir*/) {}     // Left / Right arrows
    virtual void adjust(int /*dir*/) {}    // Up / Down arrows
    virtual void click(float /*x*/, float /*y*/) {} // canvas coordinates
    // Full-screen only: pointer movement (with or without the button held),
    // button release and other keys. Exhibits that use them demo themselves
    // on the wall screen until the visitor takes over.
    virtual void motion(float /*x*/, float /*y*/, bool /*buttonDown*/) {}
    virtual void release(float /*x*/, float /*y*/) {}
    virtual void key(unsigned char /*k*/) {}
    virtual void focus(bool /*fullScreen*/) {}

    void update(float deltaTime);
    void togglePause() { paused = !paused; }
    void stepOnce();
    void restart() { clock = 0.0f; paused = false; }

protected:
    virtual void tick(float /*deltaTime*/) {} // real-time simulation, runs even when paused
    virtual int stepCount() const = 0;
    virtual float stepsPerSecond() const = 0;
    int step() const; // current animation step, 0 .. stepCount()

private:
    float clock;
    bool paused;
};

// The seven Unit III exhibits, in the order they hang in the room.
std::vector<std::unique_ptr<Exhibit> > createExhibits();

// The seven exhibits of the 3-D and VR Lab (Units I, II, IV and V).
std::vector<std::unique_ptr<Exhibit> > createLab2Exhibits();

#endif // EXHIBITS_H
