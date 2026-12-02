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

    void update(float deltaTime);
    void togglePause() { paused = !paused; }
    void stepOnce();
    void restart() { clock = 0.0f; paused = false; }

protected:
    virtual int stepCount() const = 0;
    virtual float stepsPerSecond() const = 0;
    int step() const; // current animation step, 0 .. stepCount()

private:
    float clock;
    bool paused;
};

// The seven Unit III exhibits, in the order they hang in the room.
std::vector<std::unique_ptr<Exhibit> > createExhibits();

#endif // EXHIBITS_H
