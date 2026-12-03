#ifndef GUIDEROBOT_H
#define GUIDEROBOT_H

#include <string>
#include "Camera.h" // Vector3, BoundingBox

// A guide robot with a jointed (hierarchical) body and a behaviour model:
// a finite state machine that idles, greets, leads a tour, waits for a slow
// visitor and returns home.
class GuideRobot {
public:
    enum State { IDLE, WALKING, TALKING };

    GuideRobot();

    void update(float deltaTime, const Vector3& visitor);
    void draw() const;

    void startTour();
    void endTour(); // go straight back home
    bool isTouring() const { return touring; }
    State getState() const { return state; }
    int getStop() const { return stop; }
    static int stopCount();

    Vector3 getPosition() const { return {x, 0.0f, z}; }
    BoundingBox getBox() const { return BoundingBox(x - 0.3f, z - 0.3f, x + 0.3f, z + 0.3f); }
    bool isHitBy(const Vector3& eye, const Vector3& dir, float range) const;

    std::string subtitle() const; // what the robot is saying, or empty
    bool consumeArrival();        // true once, on reaching a tour stop

private:
    State state;
    bool touring, waiting, blocked, arrived;
    int stop;     // index into the tour
    int waypoint; // index into the current leg
    float x, z, heading, headTurn;
    float clock, talkTime, walkPhase, wave;

    void turnTowards(float targetHeading, float deltaTime);
    void arrive();
};

#endif // GUIDEROBOT_H
