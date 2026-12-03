# 15-Minute Presentation Script

**Format:** what to do is in *italics*; what to say is in quotes. Times are cumulative.
Speak at a normal pace: the spoken part is about 1,700 words, which leaves time for the demo.

## Before the teacher arrives (5 minutes)

- [ ] Run `run.bat` once, so the program is already built. Leave it on the title screen.
- [ ] Sound on, volume at a normal level.
- [ ] Turn off notifications. Close other windows.
- [ ] Have `README.md` and `PROJECT_GUIDE.md` open in another window, in case a question needs code.
- [ ] Practise once: `Esc` closes things, `H` shows every key if you forget one.
- [ ] Plan B: if the build fails, close any running copy of the museum and run `run.bat` again.

---

## 0:00 — Introduction (1 minute)

*Title screen showing.*

"Good morning. My project is an **Interactive 3-D Museum and Algorithm Lab**, for the Computer
Graphics and Virtual Reality course.

The idea is a museum you can walk through, where every room teaches a part of the syllabus. The
museum itself is built using those same techniques: lighting, texture mapping, projections,
clipping, hidden-surface removal, hierarchy, physics and collision detection.

It's written in **C++ with OpenGL and freeGLUT**, with no game engine, so every technique is in
my own code. I used fixed-function OpenGL because it matches what we studied: `glBegin`,
`glLight`, display lists and the matrix stack.

The base museum, with six art galleries and walking around, comes from an open-source project by
olibbeto, used with the author's permission. I added the two labs, the garden, the different
views, the menus and picking, and all the syllabus demonstrations. The git history shows exactly
what I changed."

---

## 1:00 — Walking, lighting, textures, collision (1.5 minutes)

*Press `Enter`. Walk forward slowly with `W`, look around with the mouse.*

"This is the Main Hall. Moving uses `W A S D` and the mouse, like a game. Every frame, the camera
is set with `gluLookAt` from my position and the direction I'm looking.

Each room has its own OpenGL light, so eight lights in total, with distance attenuation. The
paintings, floor and walls are texture-mapped, with mipmaps."

*Press `L` twice.*

"That's the scene with lighting off, then on again."

*Walk into a wall.*

"Collision detection: every wall has a bounding box. I test x and z movement separately, so I
slide along the wall instead of sticking to it. When I hit it there's a sound, a small shake and
a red flash. That's a stand-in for haptic feedback, because there's no haptic device on a desktop."

*Aim at the Mona Lisa and click.*

"Clicking a painting uses **picking**: I cast a ray from the eye through the crosshair and
intersect it with the painting's plane."

*Press `Esc` to close the panel.*

---

## 2:30 — Views and projections (1.5 minutes)

*Press `3` and walk a few steps.*

"These are the **1st, 2nd and 3rd person views**. In 3rd person the camera sits behind my
shoulder, and my avatar is a hierarchy: hips, legs, shins and feet, which swing as I walk."

*Walk close to a wall so the camera is pulled in.*

"If a wall gets between me and the camera, the camera is pulled in. It tests the line from my head
to the camera against each wall with the **slab method**."

*Press `2`, then `1`.*

"2nd person looks back at me. 1 returns to normal. The change between views is animated."

*Press `P` four times, pausing on each one.*

"Projections: **orthographic**, a **top view**, **isometric**, where the eye is along (1, 1, 1)
so all three axes shrink equally, and **cabinet oblique**, which is a top view multiplied by a
shear matrix so height is drawn at 45 degrees and half length."

*Press `P` again to return to perspective. Press `V` twice, then `V` again for off.*

"And **stereo**: side by side, then red-cyan for 3-D glasses. Each eye is 65 millimetres apart
with an off-axis frustum, so the two images line up properly at 4 metres."

*Point at the minimap.*

"The minimap is a second viewport: the window-to-viewport mapping, used for real."

---

## 4:00 — Algorithm Lab: Unit III (3 minutes)

*Right click → Go to → Algorithm Lab. Aim at the line-drawing screen and click.*

"This is the **Algorithm Lab**. Every wall screen runs a Unit III algorithm step by step. My
algorithm code has no OpenGL in it: it returns the pixels or steps, and the screen animates them.

This is **Bresenham's line algorithm**."

*Press `N` a few times.*

"It only uses integers. The decision parameter starts at 2dy − dx. If it's negative, y stays
the same and we add 2dy. Otherwise y goes up and we add 2dy − 2dx. The box on the right shows p at
each step."

*Press `←` to switch to DDA.*

"**DDA** adds a floating-point increment and rounds, which is slower and can drift."

*Press `Esc`. Open the line-clipping screen. Click two new endpoints.*

"**Cohen-Sutherland line clipping**. Each endpoint gets a four-bit outcode. If both are 0000 the
line is accepted. If they share a bit it's rejected. Otherwise it's cut at one edge and checked
again."

*Press `→`.*

"**Liang-Barsky** writes the line as P0 + u(P1 − P0) and narrows u1 to u2 with four
inequalities. It needs fewer intersection calculations."

*Press `Esc`. Open the area-filling screen and step through its modes.*

"**Area filling**: scan-line fill, boundary fill and flood fill. The red strip shows the
difference: boundary fill stops only at the boundary colour, flood fill only replaces the seed's
original colour. Both use an explicit stack, so a large area can't overflow the call stack."

*Press `Esc`. Point at the other screens as you name them.*

"The other screens are the **mid-point circle** with eight-way symmetry, **Sutherland-Hodgman**
polygon clipping one edge at a time, **2-D transformations** with homogeneous matrices including
rotation about a pivot, and **window to viewport**."

*Walk to the bench. Press `Z` twice, then `C`.*

"This bench shows **hidden-surface removal**. With the depth buffer it's correct. With no removal,
whatever is drawn last wins. With the **painter's algorithm**, the woven strips are still wrong,
because they overlap in a cycle and no order of whole polygons can be correct. `C` turns on
**back-face culling**: the open box loses its inside, which shows why culling only works on closed
objects."

*Press `C` and `Z` to put them back.*

---

## 7:00 — 3-D and VR Lab: Units I, II, IV, V (4 minutes)

*Right click → Go to → 3-D and VR Lab. Look at the centrepiece.*

"This is the **3-D and VR Lab**. In the middle is **3-D clipping** in real time: six OpenGL clip
planes cut the torus, so only the part inside the cube is solid. The faint blue part is what got
clipped."

*Open screen 4 (3-D clipping) briefly.*

"The screen shows the algorithms behind it: Cohen-Sutherland in 3-D with **six-bit outcodes**,
one for each face of the view volume, and Liang-Barsky with six inequalities instead of four."

*Esc. Open screen 5 (scan-line). Let it run a few seconds, then press `→`.*

"**Visible surfaces in image space.** The scan-line method goes row by row and compares depths
only where two spans overlap. **Warnock's area subdivision** decides a whole square if it can.
If it can't, it splits the square into four, down to single pixels."

*Esc. Open screen 6 (BSP). Click in two different places.*

"**Object space: the BSP tree.** The first wall splits the others into front and back, and a wall
that crosses it is cut in two. Once the tree is built, any eye position gives a back-to-front
order. Watch the order change when I move the eye."

*Press `→`.*

"The **octree** splits a solid into eight children until each cube is all full or all empty.
Drawing the children farthest first paints them correctly without a depth buffer."

*Esc. Open screen 3 (VR input). Move the mouse around.*

"Unit II, **VR input**. I don't have a tracker, so this simulates one from the mouse: 30 updates
a second, 100 milliseconds of latency, and some jitter. The filters reduce the jitter but add lag,
which is the real trade-off with trackers."

*Press `→` until it says gestures. Drag a circle.*

"**Gesture recognition**: the stroke is resampled to 32 points, scaled, centred and compared with
stored templates. That's why it works at any size or speed."

*Esc. Open screen 7 (haptics). Move the mouse slowly, then press `→` and move again.*

"Unit V, **haptic texture**. The sideways force on the probe is minus the pressing force times the
slope of the surface, minus friction. A grating stroked at speed v feels like a vibration of v
over the period. The force loop runs at about 1000 Hz, because touch needs much faster updates than
vision."

*Esc. Point at screens 1 and 2.*

"The last two screens are **indexed colour**, where each pixel stores a 4-bit index into a colour
table, so animating the table moves the sea without changing a single pixel, and the three
**input modes**: request, sample and event, side by side with the same mouse."

---

## 11:00 — Sculpture Gallery and Garden: Unit I and Unit V (2.5 minutes)

*Right click → Go to → Sculpture. Walk to the gasket and press `G` a few times.*

"Unit I: the **3-D Sierpinski gasket**. Each level splits every tetrahedron at its edge midpoints
and keeps the four corners. Each level is a **display list**, compiled once."

*Aim at the pink ball and hold the left button.*

"Unit V, **force and deformation**. This is a damped spring, ma = F − kx − cv. It settles at F over
k, 15 centimetres. The vertices near the contact move in with a Gaussian falloff, and the colour
shows the pressure."

*Walk through the back door into the garden (or Go to → Sculpture Garden).*

"The **Sculpture Garden**. The sky is a dome coloured per vertex, there's linear fog, and the
fountain is a **particle system**: 700 drops under gravity."

*Look at the orrery.*

"The orrery is an **object hierarchy**: the moon's transform is inside the planet's, which is
inside the sun's."

*Press `N` (sunset). Wait two seconds. Press `3` to see your shadow.*

"These shadows use a **shadow matrix**, a projection onto the ground plane along the sun's
direction. The stencil buffer makes sure overlapping shadows don't get darker twice. At sunset the
sun is low, so the shadows are long, and the avatar casts one too."

*Press `N` (night).*

"At night the four lamps become point lights, and the stars and fireflies come out."

*Press `N` (day), then `1`. Go back inside and look at the floor.*

"Inside, the floors reflect. That's a **reflection transformation**: the whole scene drawn again,
scaled by −1 in y, only where the stencil buffer has marked the floor."

---

## 13:30 — Guide robot (0.5 minutes)

*Go to Main Hall. Click the robot (or press `T`).*

"Last, the guide robot. It's a hierarchy too: shoulder, elbow and hand. Its behaviour is a
**finite state machine**: idle, walking and talking. It waits if I fall behind and won't walk into
me, and the chime when it arrives is panned to where it is."

*Press `T` to end the tour.*

---

## 14:00 — Wrap-up (1 minute)

"To sum up: every unit of the syllabus is in the museum.
- **Unit I:** primitives, display lists, the gasket and indexed colour.
- **Unit II:** event-driven input, picking, menus, the three input modes, the simulated tracker,
  gestures and sound.
- **Unit III:** both labs' 2-D algorithms.
- **Unit IV:** projections, viewing, stereo, 3-D clipping and all the visible-surface methods.
- **Unit V:** hierarchy, physics, behaviour, collision and haptics.

One limit to be honest about: I have no VR hardware, so the tracker and haptic device are simulated
with the mouse.

To check the algorithms, I compared each one with a brute-force answer on thousands of random
inputs. It runs at about 60 frames a second, because rooms you can't see aren't drawn.

Thank you. I'm happy to answer questions."

---

## If you run short on time

Skip, in this order:
1. The robot (13:30).
2. Stereo and the minimap (end of 2:30).
3. Area filling and the bench (in 4:00).
4. Indexed colour and input modes (end of 7:00).

Always keep the introduction, one Algorithm Lab screen, the 3-D and VR Lab, the garden shadows
and the wrap-up.

## If something goes wrong

| Problem | Fix |
| :--- | :--- |
| Stuck in a menu or panel | `Esc` |
| Lost | Right click → Go to → Main Hall |
| Forgot a key | `H` |
| Mouse stops turning the view | Click once in the window |
| No sound | `K`, then check the volume |
| Screen won't open | Get closer (within about 7 m) and aim the crosshair at it |

For likely questions and answers, see `PROJECT_GUIDE.md` section 15.
