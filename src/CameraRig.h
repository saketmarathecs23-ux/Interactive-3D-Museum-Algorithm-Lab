#ifndef CAMERARIG_H
#define CAMERARIG_H

#include <vector>
#include "Camera.h"

// Where the virtual camera sits relative to the visitor.
//   1st person: at the visitor's eyes.
//   2nd person: in front of the visitor, looking back at them.
//   3rd person: behind and over the shoulder, looking where they look.
// The camera is pulled in towards the visitor when a wall is in the way.
enum PersonView { FIRST_PERSON, SECOND_PERSON, THIRD_PERSON, PERSON_COUNT };

const char* personName(PersonView p);

// True if no wall crosses the straight line from a to b (in the floor plan).
bool lineOfSight(const Vector3& a, const Vector3& b, const std::vector<BoundingBox>& walls);

struct Eye {
    Vector3 pos; // camera position
    Vector3 dir; // unit view direction
};

class CameraRig {
public:
    CameraRig() : mode(FIRST_PERSON), previous(FIRST_PERSON), blend(1.0f) {}

    void setMode(PersonView m);
    PersonView getMode() const { return mode; }
    void update(float deltaTime); // animates the switch between modes

    // The camera used for drawing (blended while switching modes).
    Eye eye(const Camera& visitor, const std::vector<BoundingBox>& walls) const;
    // The ray the crosshair follows, for picking.
    Eye aim(const Camera& visitor, const std::vector<BoundingBox>& walls) const;
    // True when the visitor's own body should be drawn.
    bool avatarVisible(const Camera& visitor, const std::vector<BoundingBox>& walls) const;

private:
    PersonView mode, previous;
    float blend; // 0 = just switched, 1 = settled

    Eye eyeFor(PersonView m, const Camera& visitor, const std::vector<BoundingBox>& walls) const;
};

#endif // CAMERARIG_H
