#ifndef PICKING_H
#define PICKING_H

#include <cmath>
#include "Camera.h" // Vector3

// Picking by ray casting: does a ray from the eye hit a flat wall panel?
//
// The panel is a width x height rectangle centred on c. rotY is the rotation
// about the y axis used to draw it, so it faces (sin rotY, 0, cos rotY).
// On a hit, t is the distance along the (unit length) ray direction.
inline bool rayHitsPanel(const Vector3& eye, const Vector3& dir, const Vector3& c,
                         float rotY, float width, float height, float& t) {
    const float a = rotY * 3.14159265f / 180.0f;
    const float nx = std::sin(a), nz = std::cos(a); // panel normal

    const float facing = dir.x * nx + dir.z * nz;
    if (facing > -1e-6f) return false; // parallel, or looking at the back

    // Ray-plane intersection: (eye + t dir - c) . n = 0
    t = ((c.x - eye.x) * nx + (c.z - eye.z) * nz) / facing;
    if (t <= 0.0f) return false;

    // Express the hit point in the panel's own axes: right = (cos, 0, -sin), up = y
    const float px = eye.x + t * dir.x - c.x;
    const float py = eye.y + t * dir.y - c.y;
    const float pz = eye.z + t * dir.z - c.z;
    const float u = px * nz - pz * nx;
    return std::fabs(u) <= width * 0.5f && std::fabs(py) <= height * 0.5f;
}

#endif // PICKING_H
