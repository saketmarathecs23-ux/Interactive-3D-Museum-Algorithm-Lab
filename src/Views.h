#ifndef VIEWS_H
#define VIEWS_H

#include <functional>
#include <vector>
#include "Camera.h"
#include "CameraRig.h" // Eye

// How the 3-D world is put on the screen: projections, stereo and the minimap.
enum Projection { PERSPECTIVE, ORTHOGRAPHIC, TOP_VIEW, ISOMETRIC, OBLIQUE, PROJECTION_COUNT };
enum Stereo { MONO, SIDE_BY_SIDE, ANAGLYPH, STEREO_COUNT };

const char* projectionName(Projection p);
const char* stereoName(Stereo s);

// True when the view looks down into the museum, so ceilings must be hidden.
bool isOverhead(Projection p);

// Sets up viewport, projection and view matrices, then calls drawWorld (twice
// in stereo). view is the camera for perspective and orthographic views; the
// overhead views centre on the visitor. shake nudges the eye for feedback.
void renderViews(const Eye& view, const Vector3& visitor, int width, int height, Projection projection, Stereo stereo,
                 float shake, const std::function<void()>& drawWorld);

// Solid strips along the tops of the walls, so overhead views read as a plan.
void drawWallTops(const std::vector<BoundingBox>& walls);

// Floor plan in a second viewport (top-right corner). The same walls used for
// collision are mapped from world (window) to pixel (viewport) coordinates.
void drawMinimap(int width, int height, const std::vector<BoundingBox>& walls,
                 const Vector3& visitor, const Vector3& forward, const Vector3& guide);

#endif // VIEWS_H
