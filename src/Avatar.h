#ifndef AVATAR_H
#define AVATAR_H

#include "Camera.h"

// The visitor's own body, seen in 2nd and 3rd person and from above.
// A jointed figure: hips -> knees -> feet and shoulders -> elbows -> hands,
// swung by a walk cycle driven by the distance actually walked.
class Avatar {
public:
    Avatar() : phase(0.0f), stride(0.0f), clock(0.0f) {}

    void update(float deltaTime, float distanceMoved);
    void draw(const Vector3& position, const Vector3& forward, float lookUp) const;

private:
    float phase;  // walk cycle angle
    float stride; // 0 standing still .. 1 walking
    float clock;
};

#endif // AVATAR_H
