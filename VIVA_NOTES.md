# Demo script and viva preparation

## 5-minute demo

1. **Start.** Press `Enter`. Point at the welcome board and the guide robot.
2. **Unit I.** Right-click, *Go to*, *Sculpture*. Walk to the gasket, press `G` a few times.
3. **Unit V.** Aim at the pink ball and hold the left button: force, dent, pressure colour.
   Walk into a wall to show collision feedback.
4. **Unit III.** *Go to*, *Algorithm Lab*. Open line drawing, press `N` to step and explain `p`.
   Open line clipping, click two new endpoints, switch algorithms with the arrows.
5. **Unit IV.** At the bench press `Z` twice and `C`. Then `P` through the projections, `V` for stereo.
6. **Views.** Press `3` and walk: the avatar's limbs swing. Press `2` to face yourself, `1` to return.
7. **Garden.** *Go to*, *Sculpture Garden*: sky, fog, the fountain's particles and the orrery.
   Press `N` twice for sunset (long shadows, yours too) and night (lamps, stars, fireflies).
   Back inside, point out the reflections in the marble (`R` toggles them).
8. **Finish.** Press `T` and let the robot start the tour.

Practise with sound on, and know that `H` shows every key if you blank.

## Questions you should be able to answer

**What did you add to the original project?** See Credits in the README. Say clearly that the
base museum is olibbeto's, used with permission.

**DDA vs Bresenham?** DDA adds a floating-point increment and rounds each step. Bresenham keeps an
integer decision parameter: `p0 = 2dy - dx`; if `p < 0` add `2dy`, else step the minor axis and add
`2dy - 2dx`. (`algo::bresenhamLine`)

**Mid-point circle?** Test the midpoint between two candidate pixels against `x^2 + y^2 - r^2`.
`p0 = 1 - r`. Compute one octant and mirror it eight ways. (`algo::midpointOctant`)

**Boundary fill vs flood fill?** Boundary fill stops at a given boundary colour. Flood fill replaces
only the seed's original colour. The red strip on screen 3 shows the difference. Both use an explicit
stack to avoid overflowing recursion.

**Cohen-Sutherland vs Liang-Barsky?** Outcodes (TBRL) allow quick accept (`a | b == 0`) and reject
(`a & b != 0`), then cut one edge at a time. Liang-Barsky writes the line as `P0 + u(P1 - P0)` and
narrows `u1..u2` using `r = q / p`.

**Sutherland-Hodgman limitation?** It can leave extra edges along the window boundary when clipping
concave polygons into separate pieces.

**Why homogeneous coordinates?** Translation becomes a matrix product, so transforms compose.
Rotation about a pivot is `T(p) R T(-p)`, applied right to left.

**Window-to-viewport formula?** `xv = xvmin + (xw - xwmin) * sx`, with
`sx = viewport width / window width`; same for y.

**What is a display list?** Commands compiled once with `glNewList` and replayed with `glCallList`.
Good for geometry that never changes. The floor is not listed because its style changes.

**How does picking work?** A ray from the eye through the crosshair is intersected with each panel's
plane, then the hit point is checked against the panel's width and height. (`Picking.h`)

**Perspective vs orthographic?** Perspective has a centre of projection, so far things look smaller.
Parallel projections keep parallel lines parallel. Isometric views along (1,1,1); cabinet oblique
shears depth at 45 degrees and half length.

**Depth buffer vs painter's algorithm?** The depth buffer compares per pixel. Painter's sorts whole
faces back to front, which fails for cyclic overlap such as the woven strips on the bench.

**Back-face culling?** Faces whose vertices appear clockwise on screen are discarded. It halves the
work for closed objects, but looks wrong on the open box, whose inside then disappears.

**Robot hierarchy?** Torso, shoulder, elbow, hand, each transform inside its parent's
`glPushMatrix`, so rotating the shoulder carries the forearm and hand (forward kinematics).

**Robot behaviour?** A finite state machine: idle, walking, talking. It waits if you are more than
6.5 m away and stops rather than walk into you. It follows fixed waypoints; it does not plan paths.

**Soft ball physics?** A damped spring, `m a = F - k x - c v`, with m = 0.4 kg, k = 180 N/m,
c = 7 Ns/m, F = 27 N, so it settles at `x = F/k = 15 cm`. Integrated with semi-implicit Euler.
Vertices near the contact move inwards with a Gaussian falloff and normals are recomputed.

**Side-by-side stereo?** Two views 65 mm apart with off-axis (skewed) frusta that converge at 4 m.

**How do the floor reflections work?** Three passes with the stencil buffer: mark the floor's pixels,
draw the whole scene again under `glScalef(1, -1, 1)` (a reflection about y = 0) only where the stencil
is set, with the polygon winding flipped and lights reflected too, then draw the floor 80% opaque on top.

**What are 1st, 2nd and 3rd person views?** Where the viewing coordinate frame is placed: at the eyes,
in front of the visitor looking back, or behind the shoulder. The camera position is pulled towards the
visitor if a wall is in the way (segment against wall boxes, slab method). (`CameraRig.cpp`)

**How are the garden shadows made?** Each object is drawn a second time through a shadow matrix that
slides every point along the sun's direction L down to the ground: `P' = P - L (P.y - h) / L.y`. That
flattened copy is not drawn in colour; it only sets a stencil bit, and only where the stencil says
"garden ground". Then one dark, see-through quad is drawn where the bit is set, so overlapping shadows
are not darkened twice. Low sun (sunset) means small `L.y`, so long shadows. (`Garden.cpp`)

**How does day / sunset / night work?** Three presets (sun direction and colour, ambient, sky colours,
fog distance, lamp level) blended over two seconds. The sky colour of each dome vertex comes from its
height plus a glow towards the sun. At night lights 0-3 become point lights in the lamps; the gallery
lights are saved and restored with `glPushAttrib(GL_LIGHTING_BIT)`.

**How does the fountain work?** 700 particles, each with a position and velocity. Every frame gravity
changes the velocity and the velocity changes the position (Euler integration); a drop that falls
below the water is re-emitted at the nozzle. Each is drawn as a short streak along its velocity.

**Why does the orrery count as a hierarchy?** The moon's transform is applied inside the planet's,
which is inside the sun's: rotate the planet's orbit and the moon goes with it.

**How did you keep it fast?** Visibility culling: a room is drawn only if the camera is in it or has
a clear line of sight into it. Static geometry (walls, ceiling, floor, gasket) lives in display lists.

**The three I's and five components of VR?** Immersion, interaction, imagination. Components:
VR engine, input and output devices, software and databases, user, task. Be honest that this is a
desktop simulation: no head tracking or haptic hardware.
