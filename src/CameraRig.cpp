#include "CameraRig.h"

#include <algorithm>
#include <cmath>

namespace {

const float THIRD_DISTANCE = 3.0f;  // metres behind the visitor
const float SHOULDER = 0.45f;       // sideways offset for an over-the-shoulder view
const float SECOND_DISTANCE = 2.6f; // metres in front of the visitor
const float WALL_MARGIN = 0.22f;    // keeps the near plane out of walls

Vector3 add(const Vector3& a, const Vector3& b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
Vector3 sub(const Vector3& a, const Vector3& b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
Vector3 mul(const Vector3& a, float s) { return {a.x * s, a.y * s, a.z * s}; }
float length(const Vector3& a) { return std::sqrt(a.x * a.x + a.y * a.y + a.z * a.z); }
Vector3 normalise(const Vector3& a) {
    const float l = length(a);
    return l > 1e-6f ? mul(a, 1.0f / l) : a;
}

// Walls are long and thin; plinths and benches are not, and the camera may
// pass above those.
bool wallLike(const BoundingBox& b) {
    const float dx = b.maxX - b.minX, dz = b.maxZ - b.minZ;
    return std::max(dx, dz) >= 2.0f && std::min(dx, dz) <= 1.01f;
}

// Fraction of the segment p -> q (in the floor plan) that can be travelled
// before entering a wall. Slab method: intersect the parameter ranges in
// which the segment lies between each pair of parallel box sides.
float freeFraction(const Vector3& p, const Vector3& q, const std::vector<BoundingBox>& walls,
                   float margin = WALL_MARGIN) {
    float best = 1.0f;
    const float dx = q.x - p.x, dz = q.z - p.z;
    for (const BoundingBox& w : walls) {
        if (!wallLike(w)) continue;
        float t0 = 0.0f, t1 = 1.0f;
        auto slab = [&](float origin, float d, float lo, float hi) {
            if (std::fabs(d) < 1e-6f) return origin >= lo && origin <= hi;
            float a = (lo - origin) / d, b = (hi - origin) / d;
            if (a > b) std::swap(a, b);
            t0 = std::max(t0, a);
            t1 = std::min(t1, b);
            return t0 <= t1;
        };
        if (slab(p.x, dx, w.minX - margin, w.maxX + margin) &&
            slab(p.z, dz, w.minZ - margin, w.maxZ + margin) && t0 > 0.0f) {
            best = std::min(best, t0);
        }
    }
    return best;
}

float smooth(float t) { return t * t * (3.0f - 2.0f * t); }

} // namespace

bool lineOfSight(const Vector3& a, const Vector3& b, const std::vector<BoundingBox>& walls) {
    return freeFraction(a, b, walls, 0.0f) >= 1.0f;
}

const char* personName(PersonView p) {
    static const char* names[PERSON_COUNT] = { "1ST PERSON", "2ND PERSON", "3RD PERSON" };
    return names[p];
}

void CameraRig::setMode(PersonView m) {
    if (m == mode) return;
    previous = mode;
    mode = m;
    blend = 0.0f;
}

void CameraRig::update(float deltaTime) {
    blend = std::min(1.0f, blend + deltaTime / 0.45f);
}

Eye CameraRig::eyeFor(PersonView m, const Camera& visitor, const std::vector<BoundingBox>& walls) const {
    const Vector3 head = visitor.getPosition();
    const Vector3 look = visitor.getLookDirection();
    const Vector3 forward = visitor.getForward();
    const Vector3 right = { -forward.z, 0.0f, forward.x };

    if (m == FIRST_PERSON) return { head, look };

    Vector3 pivot = head, want;
    if (m == THIRD_PERSON) {
        pivot.y += 0.35f;
        want = add(sub(pivot, mul(look, THIRD_DISTANCE)), mul(right, SHOULDER));
        want.y = std::max(0.4f, std::min(2.85f, want.y)); // stay under door headers
    } else {
        pivot.y += 0.1f;
        want = { head.x + forward.x * SECOND_DISTANCE, 1.85f, head.z + forward.z * SECOND_DISTANCE };
    }

    const float t = freeFraction(pivot, want, walls);
    const Vector3 pos = add(pivot, mul(sub(want, pivot), t));
    const Vector3 face = { head.x, head.y - 0.05f, head.z };
    return { pos, m == THIRD_PERSON ? look : normalise(sub(face, pos)) };
}

Eye CameraRig::eye(const Camera& visitor, const std::vector<BoundingBox>& walls) const {
    const Eye now = eyeFor(mode, visitor, walls);
    if (blend >= 1.0f) return now;

    const Eye before = eyeFor(previous, visitor, walls);
    const float s = smooth(blend);
    Eye mixed;
    mixed.pos = add(mul(before.pos, 1.0f - s), mul(now.pos, s));
    const Vector3 dir = add(mul(before.dir, 1.0f - s), mul(now.dir, s));
    mixed.dir = length(dir) > 1e-3f ? normalise(dir) : now.dir;
    return mixed;
}

Eye CameraRig::aim(const Camera& visitor, const std::vector<BoundingBox>& walls) const {
    // In 3rd person the crosshair is the camera's centre; otherwise aim from the eyes.
    return eyeFor(mode == THIRD_PERSON ? THIRD_PERSON : FIRST_PERSON, visitor, walls);
}

bool CameraRig::avatarVisible(const Camera& visitor, const std::vector<BoundingBox>& walls) const {
    if (mode == FIRST_PERSON && blend >= 1.0f) return false;
    // Hide the body when the camera is squeezed right up against the head.
    return length(sub(eye(visitor, walls).pos, visitor.getPosition())) > 0.7f;
}
