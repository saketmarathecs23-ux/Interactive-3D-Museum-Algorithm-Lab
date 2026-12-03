# Project Guide: Interactive 3-D Museum and Algorithm Lab

Everything about this project in one place: what it is, how it is built, how each part works,
where each syllabus topic is, and how to answer questions about it. Read sections 1 to 6 first;
the rest is reference.

---

## 1. The project in one paragraph

A walk-through 3-D museum written in **C++17** with **fixed-function OpenGL** and **freeGLUT**
(no game engine, no shaders). You walk through six art galleries, an outdoor Sculpture Garden and
two lab rooms. The rooms themselves teach the **CS373IA Computer Graphics and Virtual Reality**
syllabus: wall screens animate the algorithms step by step (line drawing, clipping, filling,
transformations, visible-surface methods, VR input, haptics), and the 3-D world itself uses the
techniques (lighting, texture mapping, display lists, projections, stereo, reflections, shadows,
collision detection, object hierarchies, particle physics). It runs on an ordinary Windows PC; no
VR headset is needed. VR devices that a desktop doesn't have (tracker, glove, haptic device) are
**simulated** with the mouse and shown on screen.

**One-line pitch:** "A museum you can walk through, where every room teaches one part of the
computer graphics and VR syllabus, and the museum is built with those same techniques."

---

## 2. Credits: what is original and what was added

Be clear about this if asked; it is in the README too.

| Part | Who |
| :--- | :--- |
| Base museum: six galleries, textured paintings with frames, gallery lighting, three sculptures with planar shadows, first-person camera with WASD and mouse look, wall collision, start screen, HUD, info panel | **olibbeto**, [Interactive-3D-Museum-Art-Gallery-Explorer](https://github.com/olibbeto/Interactive-3D-Museum-Art-Gallery-Explorer), reused with the author's permission |
| Algorithm Lab (7 screens), 3-D and VR Lab (7 screens), right-click menus, crosshair picking, 5 projections, stereo, minimap, Sierpinski gasket, hidden-surface bench, soft ball (force/deformation), guide robot, sound and bump feedback | Added in this version |
| Sculpture Garden (sky, fog, fountain, orrery, trees, lamps), sun shadows, day / sunset / night, 1st / 2nd / 3rd person views with a walking avatar, mirror floor reflections, room visibility culling, the clip-plane centrepiece | Added in this version |

`git log` shows the history: the original author's commits are `3e2c5eb` and `bb9c3f6`; everything
after that is the additions. `git diff bb9c3f6` shows exactly what changed.

---

## 3. Build and run

**Easiest:** double-click `run.bat`. It finds Visual Studio 2022's CMake, builds (only what
changed) and starts the program.

**By hand:**
```bash
cmake -S . -B build
cmake --build build --config Release
build\Release\Interactive3DMuseum.exe     # start it from the museum folder
```

- Needs Windows + **Visual Studio 2022** with "Desktop development with C++".
- The **first** build needs internet: CMake downloads freeGLUT 3.4.0 (`FetchContent`) and links it
  statically, so there is no DLL to copy.
- Start it **from the `museum` folder**, because textures load from `assets/textures/`.
- `CMakeLists.txt` uses `file(GLOB src/*.cpp)`: after adding a new `.cpp` file, run the first
  cmake line again.
- `build.bat` is the original author's MinGW (`g++`) script; `run.bat` is the one to use.

**If the build fails on the demo PC:** close any running copy of the museum (Windows locks the
.exe), then run `run.bat` again. If there is no internet for the first build, build at home and
take the whole `museum` folder including `build\Release\Interactive3DMuseum.exe`.

---

## 4. Controls

| Input | Action |
| :--- | :--- |
| `Enter` | Start (from the title screen) |
| `W` `A` `S` `D` + mouse | Walk and look |
| `E` or left click | Open the painting or screen under the crosshair; click the robot for a tour |
| Hold left button on the pink ball | Push it (force and dent) |
| Right click | Menu (a different menu while an exhibit is open) |
| `1` `2` `3` | 1st, 2nd, 3rd person view |
| `P` | Projection: perspective, orthographic, top, isometric, oblique |
| `V` | Stereo: off, side by side, red-cyan |
| `M` | Minimap on/off |
| `R` | Floor reflections on/off |
| `N` | Garden: day, sunset, night |
| `T` | Guided tour on/off |
| `G` | Sierpinski gasket: next level |
| `Z` `C` `X` | Bench: visibility method, back-face culling, wireframe |
| `L` `F` `K` | Lights, floor (marble/wood), sound |
| `H` | Help screen with every key |
| `Esc` | Close what is open, or quit |

**Inside a full-screen exhibit:** `←` `→` change method, `↑` `↓` change size, click sets points,
`Space` pause, `N` single step, `R` restart, `E` or `Esc` back to the museum. Some exhibits also
use mouse movement (tracker, haptic probe), dragging (gestures) or other keys (input modes).

**Right-click menu:** Go to (9 rooms) · Open exhibit (Algorithm Lab / 3-D and VR Lab submenus) ·
View (person views, projections, stereo, minimap, reflections, garden time) · Graphics demos ·
Floor · Guided tour · Sound · Help · Lights · Exit.

---

## 5. The map

World units are metres. **y** is up, the floor is y = 0, ceilings are 4 m. The visitor's eye is
at 1.7 m. On the map below, −z (north) is at the top.

```
                 x = -14                    x = 14
   z = -44         +---------------------------+
                   |     SCULPTURE GARDEN      |      (open air, hedges round 3 sides)
                   |   fountain      orrery    |
   z = -20  +------+-----------[ ]-------------+------+
            | IMPRESSIONIST [ ] SCULPTURE  [ ] RENAISSANCE|
            |   x -20..-5   |  x -5..5   |   x 5..20    |
   z = -5   +-------[ ]-----+----[ ]-----+------[ ]-----+
            |  MODERN ART  [ ] MAIN HALL [ ] CLASSICAL  |
            |   x -20..-5   |  x -5..5   |   x 5..20    |
   z = 5    +---------+-----+----[ ]-----+--[ ]-+-------+--+
                      |    ALGORITHM LAB        |  3-D AND  |
                      |     x -10..10           |  VR LAB   |
                      |                         | x 10..22  |
   z = 19             +-------------------------+-----------+
   [ ] = doorway
```

| # | Room | Bounds (x, z) | Light | What is in it |
| :-: | :--- | :--- | :-: | :--- |
| 0 | Main Hall | −5..5, −5..5 | 0 | Start point, welcome board, guide robot's post, Mona Lisa, Starry Night |
| 1 | Modern Art | −20..−5, −5..5 | 1 | Mondrian, Kandinsky, two procedural paintings |
| 2 | Classical Art | 5..20, −5..5 | 2 | Birth of Venus, Great Wave, procedural paintings; door to the 3-D and VR Lab |
| 3 | Sculpture | −5..5, −20..−5 | 3 | 3 sculptures with planar shadows, Sierpinski gasket, soft ball; door to the garden |
| 4 | Impressionist | −20..−5, −20..−5 | 4 | Parisian Evening, Melted Time |
| 5 | Renaissance | 5..20, −20..−5 | 5 | Alpine Village, Girl with a Pearl Earring |
| 6 | Algorithm Lab | −10..10, 5..19 | 6 | 7 wall screens (Unit III), hidden-surface bench (Unit IV) |
| 7 | Sculpture Garden | −14..14, −44..−20 | sun / moon / lamps | Sky, fountain, orrery, trees, benches, lamps, shadows, fog |
| 8 | 3-D and VR Lab | 10..22, 5..19 | 7 | 7 wall screens (Units I, II, IV, V), clip-plane centrepiece |

---

## 6. How the program works (architecture)

### 6.1 The GLUT event loop

`main()` in `main.cpp` sets up a **double-buffered RGB window with depth, stencil and 4×
multisampling** (`GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH | GLUT_STENCIL | GLUT_MULTISAMPLE`),
registers callbacks and calls `glutMainLoop()`. The program is entirely **event-driven**:

| Callback | Function | Does |
| :--- | :--- | :--- |
| `glutDisplayFunc` | `display()` | Draws one frame |
| `glutReshapeFunc` | `reshape()` | Window resized: new viewport |
| `glutIdleFunc` | `update()` | Measures elapsed time, calls `step(dt)`, asks for a redraw |
| `glutKeyboardFunc` / `UpFunc` | `keyboardDown/Up` | Keys (WASD held state goes into `Input`) |
| `glutSpecialFunc` | `specialDown` | Arrow keys for exhibits |
| `glutPassiveMotionFunc` | `mouseMotion` | Mouse look (pointer warped back to the centre) or exhibit input |
| `glutMotionFunc` | `mouseDrag` | Dragging, for gestures |
| `glutMouseFunc` | `mouseButton` | Clicks: pick and activate |
| `glutCreateMenu` / `glutMenuStatusFunc` | `createMenus`, `menuStatus` | Right-click menus; pause while open |

### 6.2 One update step (`step(dt)`)

1. `dt` is capped at 0.1 s so a stall can't make you walk through a wall.
2. Nothing moves while paused (menu, help, info panel or exhibit open).
3. Camera moves with **collision detection** against all wall boxes, plus the robot as a moving
   obstacle.
4. The avatar's walk cycle advances with the distance walked.
5. Robot state machine updates; a chime plays when it arrives at a stop.
6. Bump feedback, camera rig blend, garden (fountain particles, time-of-day blend), installations
   (ball physics), exhibits all update.

### 6.3 One frame (`display()`)

```
display()
 ├─ title screen? draw it, swap, stop
 ├─ renderViews(...)                      Views.cpp: projection + view matrix, once per eye
 │    └─ drawWorld()                      main.cpp
 │         ├─ lighting.apply()            light positions set after the view transform
 │         ├─ updateVisibility()          which rooms can be seen
 │         ├─ garden.drawSky()            if the garden is visible
 │         ├─ floor reflection passes     stencil: mark floor, draw mirrored scene, blend floor
 │         └─ drawScene(false)            museum, light fixtures, screens, garden, robot, avatar,
 │                                        installations, garden shadows, blob shadows
 ├─ exhibit open? draw it full-screen, swap, stop
 ├─ HUD: crosshair + label, room name, minimap, mode banner, robot subtitle, force meter, bump flash
 ├─ info panel / help
 └─ glutSwapBuffers()
```

### 6.4 Source files

| File | What is in it |
| :--- | :--- |
| `main.cpp` | Global objects, GLUT callbacks, picking, room visibility, reflections, keyboard/menu commands |
| `Camera.*` | Position, yaw/pitch, WASD movement, sliding collision |
| `CameraRig.*` | 1st/2nd/3rd person eye positions, wall avoidance (slab method), line of sight |
| `Avatar.*` | The visitor's body: hierarchical limbs with a walk cycle |
| `Museum.*` | Rooms, walls, floors, ceilings (display lists), paintings, sculptures, collision boxes |
| `Artwork.*`, `Sculpture.*`, `Texture.*` | Framed paintings (some procedural), sculptures, texture loading (stb_image) |
| `Lighting.*` | 8 OpenGL lights and the ceiling track fixtures |
| `Garden.*` | Sculpture Garden: sky, sun/moon, fog, grass, fountain, orrery, trees, lamps, shadows, time of day |
| `Views.*` | 5 projections, off-axis stereo, minimap, wall tops for overhead views |
| `Picking.h` | Ray–panel intersection for picking |
| `Menus.*` | Right-click menu tree |
| `Algorithms.*` | Unit III algorithms (no OpenGL: they return data) |
| `Visibility.*` | 3-D clipping, scan-line, Warnock, BSP, octree, gesture recogniser (no OpenGL) |
| `Exhibits.*` | Base `Exhibit` class and the Algorithm Lab's 7 screens |
| `Lab2Exhibits.cpp` | The 3-D and VR Lab's 7 screens |
| `Canvas.h` | Shared 2-D drawing helpers for all screens (colours, text, rectangles, info box) |
| `AlgoRoom.*` | Places the 14 screens on walls, picks them, opens them full-screen, routes input |
| `Installations.*` | Gasket, hidden-surface bench, soft ball, clip-plane centrepiece |
| `GuideRobot.*` | The tour robot: hierarchy, finite state machine, speech |
| `Feedback.*` | Sound (WAV built in memory, stereo panning), bump shake and flash |
| `UI.*`, `Overlay.*`, `StrokeText.h` | Start screen, HUD, info panel, help, banners, 3-D stroke text |
| `stb_image.h` | Public-domain image loader (JPEG textures) |

About **15,800 lines** of C++ in `src` (not counting `stb_image.h`).

A design choice worth mentioning: **the algorithms are separate from the drawing.**
`Algorithms.cpp` and `Visibility.cpp` contain no OpenGL; they return lists of pixels, steps or
polygons. The exhibits then animate those lists. That kept the algorithms easy to test on their own.

---

## 7. Rendering techniques used in the 3-D world

### 7.1 Lighting (Phong lighting model, fixed function)
- **8 OpenGL lights** (the fixed-function maximum), one per indoor room: positional
  (`w = 1`) at y = 3.85 under the ceiling. Each room has its own colour (warm in Classical, cool in
  Modern, dim blue in the labs so the screens stand out).
- Each light has ambient, diffuse and specular parts; global ambient 0.22.
- **Distance attenuation:** `1 / (1 + 0.04 d + 0.005 d²)`.
- `GL_NORMALIZE` keeps normals unit length after scaling.
- Materials (`glMaterial`) set ambient/diffuse/specular/shininess/emission per object; glowing
  parts (lamp globes, robot eyes, spotlight lenses) use emission.
- Spotlight fixtures have an **additive "bloom" halo** (`glBlendFunc(GL_SRC_ALPHA, GL_ONE)`).
- `L` switches all lighting off, showing what the scene looks like without it.

### 7.2 Texture mapping
- Paintings, marble and wood floors, plaster walls, frames: JPEGs loaded with `stb_image` and
  uploaded with mipmaps (`gluBuild2DMipmaps`, `GL_LINEAR_MIPMAP_LINEAR`).
- The garden's grass, paving and sandstone textures are **generated in code** (procedural noise and
  brick patterns), 128×128, with `GL_REPEAT` tiling.
- Some paintings ("The Grey", "Digital Rings", "Sunset Calm"...) are procedural: drawn from
  geometry and colour, not image files.

### 7.3 Display lists
Walls, ceilings and the gasket's levels are compiled once (`glNewList … glEndList`) and replayed
each frame with `glCallList`. The floor is not in a list because its style (marble/wood) can change.

### 7.4 Hidden-surface removal
The depth buffer (`GL_DEPTH_TEST`) everywhere; back-face culling (`GL_CULL_FACE`) on by default.
The bench in the Algorithm Lab lets you switch between depth buffer, none and painter's sort.

### 7.5 Floor reflections (reflection transformation + stencil buffer)
Three passes, in `drawWorld()`:
1. Draw the floors **into the stencil buffer only** (colour and depth writes off), value 1.
2. Draw the whole scene again under `glScalef(1, −1, 1)` — a **reflection about the plane y = 0**
   — only where the stencil is 1. Mirroring reverses polygon winding, so `glFrontFace(GL_CW)`;
   the lights are reflected too.
3. Draw the real floor on top, 80% opaque (88% for wood), so the reflection shows through.

### 7.6 Shadows
- **Sculptures (original code):** planar projected shadows from the Sculpture Gallery light.
- **Garden (added):** true sun/moon shadows of trees, hedges, fountain, benches, lamps, orrery,
  robot and you (even in 1st person). Each caster is drawn again through a **shadow matrix**
  that pushes every point along the light direction L down to the ground:
  `P' = P − L (P.y − h) / L.y`.
  The flattened copy writes only a stencil bit (`SHADOW_BIT 0x80`), and only where the ground
  was marked (`GROUND_BIT 0x40`). Then **one** dark transparent quad is drawn where the bit is set,
  and the stencil op `GL_ZERO` clears it as it goes, so overlapping shadows don't get darker twice.
  Low sun at sunset → small `L.y` → long shadows.
- **Indoors:** a soft round "blob" shadow under the robot and the avatar.

### 7.7 Sky, fog and time of day
- The sky is a **dome** of quad strips centred on the eye (it moves with you, so it looks
  infinitely far). Each vertex gets a colour from its height (horizon haze → zenith) plus a
  **glow towards the sun**; OpenGL blends colours between vertices (Gouraud shading).
- Two rings of hills, the farther one bluer (**aerial perspective**).
- Sun/moon disc with an additive halo; 9 drifting clouds; **420 stars** as `GL_POINTS` that twinkle.
- **Linear fog** (`GL_FOG_MODE GL_LINEAR`, start 22 m, end 95 m by day, 60 m at night).
- **Day / sunset / night** (`N`): three presets (sun direction and colour, ambient, sky colours,
  fog distance, lamp level, shadow strength) **blended over about 2 seconds**. At night lights
  0–3 become **point lights** inside the four lamps, with warm pools of light on the ground and
  46 fireflies; light 7 becomes the moon (a **directional** light, `w = 0`). The gallery lights
  are saved with `glPushAttrib(GL_LIGHTING_BIT)` and restored with `glPopAttrib()`.

### 7.8 Room visibility culling (performance)
`updateVisibility()` decides each frame which of the 9 rooms to draw. A room is drawn if you are in
it, or if one of a few sample points (just inside its doorways, plus a 4×4 grid on its floor) is
roughly in front of the camera **and** has a clear line of sight to the eye (no wall in between).
Rooms you can't see aren't drawn at all. Frames take about **7–16 ms** on Intel Iris Xe graphics
(side-by-side stereo about 22 ms).

### 7.9 Anti-aliasing
4 samples per pixel (`GLUT_MULTISAMPLE`, `glEnable(GL_MULTISAMPLE)`).

---

## 8. Camera, views, collision and picking

### 8.1 The camera (`Camera.cpp`)
- Position (x, 1.7, z), **yaw** and **pitch** in degrees. Mouse moves change yaw/pitch at
  0.15°/pixel; pitch is clamped to ±89°.
- Look direction = `(cos yaw · cos pitch, sin pitch, sin yaw · cos pitch)`.
- `gluLookAt(eye, eye + look, up = (0,1,0))` builds the **viewing transformation**.
- Speed 5 m/s; movement ignores pitch so you can't fly.

### 8.2 Collision detection
- Every wall, plinth, bench, tree and hedge has an **axis-aligned bounding box** in the floor plan.
- You are a circle of radius 0.3 m, tested as a square against each box.
- **Sliding collision:** x and z moves are tested separately, so walking diagonally into a wall
  slides along it instead of stopping dead.
- On contact you get **feedback**: a low thud sound, a small camera shake and a red flash
  (`Feedback.cpp`), a stand-in for haptics.

### 8.3 1st / 2nd / 3rd person (`CameraRig.cpp`) — viewing coordinates
| View | Eye placed | Looks |
| :--- | :--- | :--- |
| 1st | At your eyes | Where you look |
| 2nd | 2.6 m in front of you, at 1.85 m | Back at your face |
| 3rd | 3 m behind, 0.45 m to the right (over the shoulder) | Where you look |

If a wall is between you and where the camera wants to be, the camera is pulled in towards you.
It intersects the segment head → camera with each wall box using the **slab method** (intersect
the parameter ranges between each pair of parallel box sides) and stops 0.22 m short. Switching
views blends smoothly over 0.45 s with a smoothstep curve `t²(3 − 2t)`.

The **avatar** (`Avatar.cpp`) is drawn in 2nd/3rd person: a hierarchy of hips → thighs → shins →
feet and shoulders → arms, swinging with a walk cycle driven by distance walked.

### 8.4 Projections (`Views.cpp`) — `P`
| Projection | How |
| :--- | :--- |
| Perspective | `gluPerspective(60°, aspect, 0.1, 100)` |
| Orthographic (parallel) | `glOrtho`, same eye and direction |
| Top view (multiview) | `glOrtho`, eye 30 m above, looking straight down |
| Isometric | `glOrtho`, eye at (+20, +20, +20) from you: equal angles to all three axes |
| Oblique (cabinet) | Top view multiplied by a **shear matrix**: depth drawn at 45° and half length (`0.5·cos 45°`) |

In the overhead views the ceilings are left out and wall tops are drawn so you can see the plan.

### 8.5 Stereo (`V`) — viewing the 3-D world
Two views, **65 mm apart** (eye separation), each with an **off-axis (asymmetric) frustum**
(`glFrustum` shifted sideways) so both converge at **4 m**. This is the correct way: just rotating
each eye inwards ("toe-in") causes vertical parallax.
- **Side by side:** left half and right half of the window (for a viewer or cross-eyed viewing).
- **Red-cyan anaglyph:** both drawn full-screen, the left eye with only red written
  (`glColorMask(R)`), the right with green+blue. Use red-cyan glasses.

### 8.6 Minimap (`M`) — window-to-viewport in practice
A second **viewport** in the corner with `gluOrtho2D` over the world window x −23..23,
z −45..20. Walls are drawn as rectangles, you as an orange arrow, the robot as a cyan dot.

### 8.7 Picking (`Picking.h`) — the pick device
A ray is cast from the eye through the crosshair:
- **Panel** (painting or screen): ray–plane intersection `t = ((c − eye)·n) / (dir·n)`, then the
  hit point is expressed in the panel's own axes and checked against half-width and half-height.
  A ray hitting the back of a panel is ignored.
- **Robot and ball:** ray–sphere intersection (solve `|eye + t·dir − centre| = r`).
- Only things within 7 m and **in the same room** can be picked, so you can't click through walls.
- Order: robot, then ball, then screens, then paintings. The crosshair label changes:
  VIEW ARTWORK / OPEN EXHIBIT / ASK FOR A TOUR / HOLD TO POKE.

---

## 9. Syllabus map — unit by unit

Every syllabus topic, where to show it and what to say.

### Unit I — Graphics systems, primitives, colour
| Topic | Where | How it works |
| :--- | :--- | :--- |
| **3-D Sierpinski gasket** | Sculpture Gallery, by the garden door; `G` | A tetrahedron is split recursively: find the 6 edge midpoints, keep the 4 corner tetrahedra, drop the middle. Level n has 4ⁿ tetrahedra (levels 0–5). Each level is a display list. Faces have 4 flat colours. |
| **Display lists** | Gasket levels, walls, ceilings | Compiled once, replayed with `glCallList` |
| **Primitives and attributes** | Everywhere | `GL_POINTS` (stars), `GL_LINES` (fountain streaks), `GL_TRIANGLES` (gasket), `GL_QUADS`, `GL_QUAD_STRIP` (sky, ball), `GL_TRIANGLE_FAN` (halos); attributes: colour, point size, line width, polygon mode |
| **Indexed colour / colour lookup table** | 3-D and VR Lab screen 1 | See 10.8 |

### Unit II — Input and interaction, VR devices
| Topic | Where | How it works |
| :--- | :--- | :--- |
| **Event-driven input** | The whole program | GLUT callbacks (6.1) |
| **Menus** | Right click | `glutCreateMenu`, `glutAddSubMenu`; a different menu when an exhibit is open |
| **Pick device** | Crosshair | Ray casting (8.7) |
| **Locator device** | Clicking points in exhibits | Window pixel → canvas coordinates |
| **Request / sample / event modes** | 3-D and VR Lab screen 2 | See 10.9 |
| **Trackers** (simulated) | 3-D and VR Lab screen 3 | See 10.10 |
| **Gesture input** | 3-D and VR Lab screen 3 | See 10.10 |
| **Sound output** | Robot's chime, touch sounds | A WAV is generated in memory (sine × decay) and played with `PlaySound`. The chime is **3-D positioned**: left/right volume from where the robot is relative to you, quieter with distance |
| **Haptic feedback stand-in** | Walk into a wall | Thud + camera shake + red flash |

### Unit III — 2-D algorithms (Algorithm Lab, screens 1–7)
| # | Screen | Algorithms |
| :-: | :--- | :--- |
| 1 | Line drawing | **DDA**, **Bresenham** |
| 2 | Mid-point circle | Decision parameter, 8-way symmetry |
| 3 | Area filling | **Scan-line fill**, **boundary fill**, **flood fill** |
| 4 | Line clipping | **Cohen-Sutherland**, **Liang-Barsky** |
| 5 | Polygon clipping | **Sutherland-Hodgman** |
| 6 | 2-D transformations | Translation, scaling, rotation, reflection, shear, composite (rotation about a pivot), homogeneous 3×3 matrices |
| 7 | Viewing pipeline | **Window-to-viewport** mapping |
| — | Reflection transformation | Floor reflections (`glScalef(1, −1, 1)`) |

### Unit IV — 3-D viewing and visible surfaces
| Topic | Where | How it works |
| :--- | :--- | :--- |
| **Viewing coordinates, camera placement** | `1` `2` `3` | 8.3 |
| **Projections** | `P` | 8.4 |
| **Viewports** | Minimap, stereo halves | 8.5, 8.6 |
| **Projection onto a plane** | Garden shadows | Shadow matrix (7.6) |
| **Depth buffer, painter's (depth sort), back-face removal** | Algorithm Lab bench; `Z`, `C`, `X` | See 11.2 |
| **3-D clipping** (Cohen-Sutherland, Liang-Barsky) | 3-D and VR Lab screen 4 + the centrepiece | 10.11 and 11.4 |
| **Scan-line method, area subdivision (Warnock)** | 3-D and VR Lab screen 5 | 10.12 |
| **BSP tree, octree** | 3-D and VR Lab screen 6 | 10.13 |

### Unit V — VR modelling
| Topic | Where | How it works |
| :--- | :--- | :--- |
| **Object hierarchy** | Robot, avatar, orrery, trees | Child transforms inside the parent's `glPushMatrix`/`glPopMatrix` (12.1, 12.3) |
| **Physical modelling** | Fountain | 700 particles under gravity (12.4) |
| **Force computation, smoothing, surface deformation** | Soft ball | Damped spring (11.3) |
| **Haptic texturing** | 3-D and VR Lab screen 7 | 10.14 |
| **Object appearance** | Lighting, materials, textures, sky, fog, time of day | Section 7 |
| **Behaviour modelling** | Robot | Finite state machine (12.1) |
| **Collision detection** | Walls, plinths, robot, camera | 8.2, 8.3 |
| **Stereo viewing** | `V` | 8.5 |

---

## 10. The 14 wall screens in detail

### How the screens work in general
- `AlgoRoom` places each screen (4.8 m wide, centre at 2.15 m) on a wall. Aim and click (or `E`)
  to open it **full-screen**; `E`/`Esc` returns.
- Each screen is a class derived from `Exhibit`, with `draw()`, `update()`, `click()`,
  `special()` (arrows), `key()`, `motion()`, `release()`.
- On the wall, a screen animates itself, and the 3-D and VR Lab screens also cycle through their
  methods on their own (`ModeExhibit`). Full-screen, the visitor is in control.
- Every screen has the same layout: title + method at the top, the drawing on the left, an
  **info box** on the right with the live numbers (decision parameter, outcodes, matrix, etc.).
- Screens are pickable only from inside their own lab (a check stops picking through the shared
  wall at x = 10).

### Algorithm Lab (room 6) — Unit III

#### 10.1 Line drawing — DDA and Bresenham
- **DDA:** `steps = max(|dx|, |dy|)`; add `dx/steps` and `dy/steps` each step and round. Uses
  floating point; the info box shows the exact value before rounding.
- **Bresenham:** integer only. For slope 0 < m < 1: `p₀ = 2dy − dx`. If `p < 0`, keep y and
  `p += 2dy`; else `y++` and `p += 2dy − 2dx`. Other slopes swap roles / mirror.
- The grid is 40×30 "pixels". Click to set the endpoints; `N` steps one pixel; `←/→` switches.

#### 10.2 Mid-point circle
- Start at (0, r), `p₀ = 1 − r`. Each step `x++`; if `p < 0`, `p += 2x + 1`, else `y--` and
  `p += 2x + 1 − 2y`. Stop when x > y. That is one **octant**; the other 7 come from
  **symmetry** (±x, ±y, swapped).

#### 10.3 Area filling
- **Scan-line fill:** for each row, find where the polygon's edges cross it, sort the crossings,
  fill between pairs.
- **Boundary fill:** spread from a seed (4-connected) until reaching the **boundary colour**.
- **Flood fill:** spread from a seed, replacing **only the seed's original colour**.
- The red strip shows the difference: boundary fill paints over it, flood fill stops at it.
- Both fills use an **explicit stack** instead of recursion, so a large area can't overflow the
  call stack.

#### 10.4 Line clipping — Cohen-Sutherland and Liang-Barsky
- **Cohen-Sutherland:** each endpoint gets a 4-bit **outcode** (Top Bottom Right Left).
  Both 0000 (`a | b == 0`) → trivially accept. Common bit (`a & b != 0`) → trivially reject.
  Otherwise cut the line at one window edge that an outside endpoint is beyond, recompute, repeat.
- **Liang-Barsky:** line as `P = P₀ + u(P₁ − P₀)`, 0 ≤ u ≤ 1. Four inequalities `p_k·u ≤ q_k`
  (`p₁ = −dx, q₁ = x₀ − xmin`, etc.). `p_k < 0` → entering, raise u₁ to `q/p`; `p_k > 0` →
  leaving, lower u₂; `p_k = 0` and `q_k < 0` → parallel and outside, reject. If u₁ > u₂ reject.
  Fewer intersection calculations than Cohen-Sutherland.

#### 10.5 Polygon clipping — Sutherland-Hodgman
Clip the polygon against one window edge at a time (left, right, bottom, top). For each edge
from S to P: in→in output P; in→out output the intersection; out→in output the intersection and
P; out→out nothing. The screen shows the polygon after each of the four edges.
**Limitation:** a concave polygon that should become separate pieces stays one polygon joined by
extra edges along the window boundary.

#### 10.6 2-D transformations
Homogeneous coordinates (x, y, 1) and 3×3 matrices: translation (−7, 2), scaling (1.6, 1.5),
rotation 90°, reflection about the x axis, shear shx = 1, and the **composite rotation about a
pivot** `T(p) · R(θ) · T(−p)` (applied right to left). The shape animates between before and
after; the info box shows the matrix. Homogeneous coordinates make translation a matrix product,
so any sequence of transforms composes into one matrix.

#### 10.7 Window-to-viewport
`xv = xvmin + (xw − xwmin) · sx`, `sx = (xvmax − xvmin) / (xwmax − xwmin)`; same for y. Move the
window over the world and see the viewport update. The minimap is a real use of the same idea.

### 3-D and VR Lab (room 8) — Units I, II, IV, V

#### 10.8 Indexed colour (Unit I)
- A 40 × 24 picture where each pixel stores a **4-bit index** (0–15), plus a **colour lookup table**
  of 16 RGB entries.
- Memory: 40 × 24 × 4 bits = **480 bytes** + table 16 × 3 = **48 bytes**, against
  40 × 24 × 3 = **2880 bytes** for full RGB.
- **Palette animation:** rotating a few table entries makes the sea move **without changing any
  pixel**.
- Click a table entry to change it: every pixel using that index changes at once. `←/→` swap the
  whole table (DAY, SUNSET, NIGHT, GREYSCALE).
- Honest note: this is done with a table in software; OpenGL's own colour-index mode isn't used
  (modern drivers don't support it).

#### 10.9 Input modes: request, sample, event (Unit II)
The same mouse read three ways, side by side:
- **Request:** the program waits for a trigger (click), then reads the measure. While it is busy
  handling one, other clicks are **lost**.
- **Sample:** the program reads the current position every 0.1 s, whether or not anything
  happened; it ignores the trigger. Fast movements between samples are missed.
- **Event:** every input goes into a **queue**; the program takes them out in its own time.
  Nothing is lost. (GLUT itself works this way.)

#### 10.10 VR input: tracker and gestures (Unit II)
**Tracker (simulated 6-DOF hand tracker):** the true hand follows the mouse; the tracker reports
it at **30 Hz** with **100 ms latency** and random **jitter** (Gaussian noise, `↑/↓` change it).
Three filters (`←/→`): **none**, **moving average of 6 samples**, **exponential (α = 0.3)**.
Lesson: filtering reduces jitter but **adds lag**; the screen shows both errors. Important tracker
properties: update rate, latency, accuracy/jitter, range.

**Gestures:** draw a shape with the mouse (drag). Templates: LINE, CIRCLE, TICK, ZIGZAG, TRIANGLE,
CARET. Recogniser in the style of the **$1 recogniser**:
1. **Resample** the stroke to 32 evenly spaced points (speed doesn't matter).
2. **Scale** into a unit box (size doesn't matter).
3. **Centre** on the origin (position doesn't matter).
4. Mean distance to each template's points, and to the template reversed (direction doesn't matter).
5. The smallest distance wins; score = 1 − distance / (half the box diagonal).

#### 10.11 3-D clipping (Unit IV)
- **3-D Cohen-Sutherland:** **6-bit outcodes**, one bit per face of the view volume:
  Far Near Top Bottom Right Left. Same accept (`a | b == 0`) / reject (`a & b != 0`) tests, then
  cut against one face and repeat.
- **3-D Liang-Barsky:** **six** inequalities `p_k u ≤ q_k` instead of four.
- The screen shows a rotating view box with lines being clipped step by step; click for new lines,
  `←/→` switch algorithm, `↑/↓` turn the view.
- In the room, the **centrepiece** shows the same idea in real 3-D (11.4).

#### 10.12 Visible surfaces I: scan-line and area subdivision (Unit IV) — image-space methods
- **Scan-line method:** go through the image row by row. For each row keep the **active edge
  list**; each polygon covers a span between a pair of its edges. Where only one span covers a
  pixel it wins with **no depth test**; depths are compared **only where spans overlap**. The info
  box counts how many depth tests were needed.
- **Warnock area subdivision:** classify every polygon against a square area as **surrounding,
  contained, intersecting or disjoint**. The area is decided if no polygon is relevant (background),
  only one is, or a surrounding polygon is in front of all others. Otherwise split it into **four**
  and repeat, down to single pixels. Grid 32 × 32.

#### 10.13 Visible surfaces II: BSP tree and octree (Unit IV) — object-space methods
- **BSP tree:** 5 walls (A–E) in a plan view. The first wall is the splitter: every other wall goes
  to its front or back list; a wall crossing its line is **split** into two pieces. Build each side
  the same way. Here: **2 splits, 7 nodes**. To draw: at each node draw the side **away** from the
  eye, then the node, then the eye's side → **back-to-front order for any eye position** from one
  tree built once. Click to move the eye and watch the order change.
- **Octree:** an 8 × 8 × 8 voxel solid. A cube that is all full or all empty is a leaf; a mixed one
  splits into **8 children**. For a parallel view, visiting children **farthest first** gives
  back-to-front order, so the cubes can be painted **without a depth buffer**. Octrees also save
  space: big uniform regions are one node.

#### 10.14 Haptic texture (Unit V)
- A probe is pressed down on a surface with force N and stroked sideways with the mouse.
- **Lateral force = −N · dh/dx − μ N · sign(v)**: the slope of the surface pushes the probe back,
  plus friction against the motion (smoothed with `tanh`).
- Four textures (`←/→`): SMOOTH (μ 0.08), GRATING (μ 0.15), BUMPS (μ 0.12), SANDPAPER (μ 0.55).
- A grating with period d stroked at speed v is felt as a **vibration of v / d Hz**.
- The force loop runs at about **1000 Hz**, much faster than the 60 Hz picture: **touch needs far
  higher update rates than sight**, otherwise surfaces feel soft or buzzy.
- A live graph shows force against time.

---

## 11. The 3-D installations

### 11.1 Sierpinski gasket (Sculpture Gallery, `G`)
Section 9 Unit I. Spins on a plinth; the sign shows the level and tetrahedron count.

### 11.2 Hidden-surface bench (Algorithm Lab)
Two objects:
- A **woven triangle** of three strips, each over one neighbour and under the other
  (**cyclic overlap**).
- An **open box** with one face missing.

`Z` cycles: **depth buffer** (correct) → **no hidden-surface removal** (whatever is drawn last
wins, so the back face paints over the front) → **painter's algorithm** (faces sorted by average
eye-space depth, farthest first: the weave is still wrong because **no order of whole polygons is
correct for cyclic overlap**). `C` turns **back-face culling** on: the box's inside faces vanish
(culling is only safe for closed objects). `X` shows wireframe.

### 11.3 Soft ball (Sculpture Gallery) — force, smoothing, deformation
- Aim at the pink ball and **hold** the left button: a force of 27 N pushes in.
- A **damped spring**: `m a = F − k x − c v`, with m = 0.4 kg, k = 180 N/m, c = 7 N·s/m.
  At rest the dent is `F / k = 0.15 m`. Integrated with **semi-implicit Euler** in small steps
  (1/240 s) so the stiff spring stays stable.
- **Surface deformation:** vertices of the sphere near the contact point move inwards with a
  **Gaussian falloff**; normals are recomputed from neighbouring vertices so lighting follows the
  dent.
- **Pressure map:** colour goes from pink to yellow where it is pushed hardest.
- **Force smoothing:** the force meter eases towards the spring force so it doesn't flicker.

### 11.4 Clip-plane centrepiece (3-D and VR Lab)
A torus drifts and tumbles through a wireframe cube (the view volume). **Six `glClipPlane`s**
(each keeps points with `a x + b y + c z + d ≥ 0`) cut it, so only the part inside the cube is
solid. A faint blue "ghost" of the whole torus is drawn with blending and `GL_LESS` so you can see
what was clipped away.

---

## 12. Behaviour, hierarchy and physics

### 12.1 Guide robot (`GuideRobot.cpp`)
- **Hierarchy (forward kinematics):** base → neck → torso → (head, left arm, right arm);
  arm = shoulder → upper arm → elbow → forearm → hand. Each part is drawn inside its parent's
  `glPushMatrix`, so rotating the shoulder carries the elbow and hand.
- **Behaviour = finite state machine:** IDLE (turns to face you, waves when you come within 3.5 m)
  → WALKING (follows waypoints through the doorways at 1.7 m/s) → TALKING (7 s of speech as a
  subtitle, gestures, eyes pulse) → WALKING to the next stop … → back to its post.
- **Waits** if you fall more than 6.5 m behind ("Over here! I'll wait for you."), resumes when
  you're within 4.5 m. **Won't walk into you** ("Excuse me, may I get past?").
- Its head turns to look at you, within ±70°.
- Tour stops: Modern → Classical → Renaissance → Sculpture → Garden → Impressionist → Algorithm Lab
  → home (7 stops). It does not visit the 3-D and VR Lab.
- It uses fixed waypoints; it does **not** do path planning.
- Arrival plays a positioned chime.

### 12.2 Avatar
Hierarchical body with walk cycle (8.3). Casts a real sun shadow outside, a blob shadow inside.

### 12.3 Orrery (garden) — object hierarchy
Sun → 4 planets on arms (each orbit is a rotation inside the sun's transform) → a moon around the
blue planet (a rotation inside the planet's transform) → a ring on the last one. Rotate the
planet's orbit and the moon goes with it. Trees' crowns sway as children of the trunk transform.

### 12.4 Fountain — particle system (physical modelling)
**700 drops**, each with position and velocity. Every frame:
`v.y −= 9.8·dt`, then `position += v·dt` (Euler integration). A drop that falls below the water
surface is re-emitted at the nozzle with a random direction and speed. Each drop is drawn as a
short line along its velocity (a streak). The water surface has travelling ripples whose normals
come from the slope of the wave, so the light moves on it.

---

## 13. Testing and verification

During development the project was checked with separate automated test programs (kept outside
the project folder, not in the repository):
- **Algorithm unit tests**: every algorithm compared with a brute-force answer.
  - Both 3-D clippers against dense point sampling on 20,000 random lines.
  - Scan-line and Warnock against a per-pixel depth test on 60 random scenes (Warnock exact,
    every pixel decided exactly once).
  - BSP and octree orders checked from many eye positions.
  - Each gesture recognised from noisy, rescaled, reversed copies.
  - 308,077 checks for the new algorithms + 57,916 for the Unit III ones, 0 failures.
- **Whole-program tests** (2,113 checks) driving the real keyboard/mouse handlers: walking into
  every room, picking every screen, no picking through walls, every exhibit in every mode,
  time of day, no OpenGL errors.
- **Camera tests:** 985,680 camera positions in 2nd/3rd person, none ever behind a wall.
- **Picking sweep:** 226,927 picks, none through a wall.

If asked "how do you know the algorithm is right?": "I compared it with a brute-force answer on
thousands of random inputs."

---

## 14. Limits (say these honestly)

- **No VR hardware.** The tracker, gestures and haptic forces are **simulated from the mouse** and
  drawn on screen. Head tracking is not used; the "VR" parts are stereo rendering, simulated
  devices and VR modelling (hierarchy, physics, behaviour, collision).
- **Indexed colour** is a software lookup table, not OpenGL colour-index mode.
- **Fixed-function OpenGL** (OpenGL 1.x style, no shaders): chosen because it matches the
  syllabus (glBegin/glEnd, glLight, display lists, matrix stack) and makes each step visible in
  the code. It is deprecated in modern OpenGL.
- Sound uses Windows `PlaySound`, so it is Windows only; it plays one sound at a time.
- The robot follows fixed waypoints; no path-finding.
- The tour doesn't include the 3-D and VR Lab.
- Up to 8 lights (the fixed-function limit), which is why each room has one.

---

## 15. Viva questions and answers

**General**

*Why OpenGL fixed-function and GLUT, not Unity?* — The syllabus is about how graphics works:
transformations, lighting, clipping, visible surfaces. Writing it directly shows each of those;
an engine would hide them.

*What is the graphics pipeline here?* — Vertices × modelview matrix (model + viewing transform)
→ lighting per vertex → × projection matrix → clipping → perspective divide → viewport
transform → rasterisation with depth/stencil tests → frame buffer.

*What is the matrix stack for?* — `glPushMatrix` saves the current transform, `glPopMatrix`
restores it. That is how hierarchies work: draw a child inside its parent's push/pop.

*What is double buffering?* — Draw into a back buffer, then `glutSwapBuffers` shows it at once,
so you never see a half-drawn frame.

*Why is the frame time capped?* — `dt` is capped at 0.1 s so a stall can't move you far enough
to pass through a wall in one step.

**Unit I**

*How does the gasket work?* — Recursion: split a tetrahedron at its edge midpoints into 4 smaller
ones (dropping the middle), repeat n times; 4ⁿ tetrahedra.

*What is a display list, and when not to use one?* — Compiled commands replayed with
`glCallList`; good for static geometry. Not for things that change (the floor style, the ball).

*Indexed colour vs true colour?* — Index per pixel + lookup table vs full RGB per pixel. Saves
memory; change one table entry and every pixel with that index changes (palette animation).

**Unit II**

*Logical input devices?* — Locator (position), pick (select object), keyboard/string, valuator
(a number), choice (menu), stroke (a sequence of positions — gestures).

*Request vs sample vs event?* — 10.9.

*What matters in a tracker?* — Update rate, latency, jitter/accuracy, range. Filtering trades
jitter for lag.

*How does picking work?* — Ray from the eye through the crosshair; ray–plane test for panels,
ray–sphere for the robot and ball; same-room check.

*Menus in GLUT?* — `glutCreateMenu(handler)`, `glutAddMenuEntry(name, id)`, `glutAddSubMenu`,
`glutAttachMenu(GLUT_RIGHT_BUTTON)`. `glutMenuStatusFunc` tells us when a menu is open so the game
pauses.

**Unit III** — See 10.1–10.7. Key formulas:
- Bresenham `p₀ = 2dy − dx`; `p<0: p += 2dy`; else `p += 2dy − 2dx`.
- Mid-point circle `p₀ = 1 − r`.
- Cohen-Sutherland accept `a|b == 0`, reject `a&b ≠ 0`.
- Liang-Barsky `u = q/p`; entering if p < 0, leaving if p > 0.
- Window→viewport `xv = xvmin + (xw − xwmin)·sx`.
- Pivot rotation `T(p) R T(−p)`.

*DDA vs Bresenham?* — DDA uses floating-point increments and rounding; Bresenham uses only integer
additions and a sign test, so it is faster and has no rounding drift.

*Boundary vs flood fill?* — Boundary stops at a given boundary colour; flood replaces only the
seed's original colour.

**Unit IV**

*Perspective vs parallel?* — Perspective: rays meet at a centre of projection, far things smaller.
Parallel: rays parallel, sizes kept; orthographic (perpendicular to the plane), oblique (at an
angle), isometric (equal foreshortening on all three axes).

*Cabinet vs cavalier oblique?* — Cabinet draws depth at half length; cavalier at full length.
This one is cabinet (`0.5·cos 45°`).

*Object-space vs image-space methods?* — Object space compares objects/polygons with each other
(BSP, back-face, depth sort). Image space decides per pixel or per area (depth buffer, scan-line,
Warnock).

*Depth buffer vs painter's?* — Depth buffer: per pixel, always correct, needs memory. Painter's:
sort whole polygons back to front, fails for cyclic overlap and interpenetration — the bench shows
the failure.

*Back-face culling?* — A face whose normal points away from the viewer (vertices clockwise on
screen) can't be seen on a closed object, so skip it. Roughly halves the work. Wrong for open
objects (the box).

*BSP advantage?* — Built once, gives a correct back-to-front order for any viewpoint; good for
static scenes like walls (used by early 3-D games).

*Warnock's four cases?* — Surrounding, contained (inside), intersecting, disjoint (outside).

*How do the reflections work?* — 7.5. *The shadows?* — 7.6.

*What is the stencil buffer?* — An extra integer per pixel used as a mask: draw only where it
has a certain value. Used here for reflections and garden shadows.

*Viewing coordinates?* — The camera's own frame: eye position, look direction, up vector →
`gluLookAt` builds the matrix that moves the world into it. 1st/2nd/3rd person are just different
eye positions.

*Off-axis vs toe-in stereo?* — 8.5.

**Unit V**

*Three I's of VR?* — Immersion, interaction, imagination.

*Five components of a VR system?* — VR engine (computer), input devices, output devices,
software and databases, user (and task).

*Object hierarchy?* — Robot / avatar / orrery: child transforms nested in the parent's.

*Behaviour modelling?* — The robot's finite state machine: IDLE, WALKING, TALKING, with waiting and
blocking rules.

*Physical modelling?* — Fountain particles (gravity, Euler integration) and the soft ball
(damped spring).

*Why does haptics need ~1000 Hz?* — Touch is far more sensitive to time than vision; at low
rates hard surfaces feel soft or vibrate.

*Collision detection method?* — Axis-aligned bounding boxes in the floor plan; sliding by testing
x and z separately; camera kept out of walls with segment–box (slab) tests.

**Performance**

*How did you keep it fast?* — Room visibility culling, display lists for static geometry, and
drawing only one sky/garden when it can be seen. 7–16 ms per frame.

---

## 16. Quick facts to remember

| Fact | Value |
| :--- | :--- |
| Language / API | C++17, OpenGL 1.x fixed function, freeGLUT 3.4.0, GLU |
| Size | ~15,800 lines in 45 source files |
| Rooms | 9 (6 galleries, 2 labs, 1 garden) |
| Screens | 14 (7 + 7) |
| Framed boards | 16: 11 painted from image textures, 4 procedural, 1 welcome board |
| Lights | 8 OpenGL lights (+ sun/moon and 4 lamps outside) |
| Window | 1280 × 720, 4× multisampling |
| Eye height / speed | 1.7 m, 5 m/s, collision radius 0.3 m |
| Field of view | 60°, near 0.1 m, far 100 m |
| Stereo | 65 mm eye separation, converge at 4 m |
| Fountain | 700 particles, g = 9.8 m/s² |
| Soft ball | m 0.4 kg, k 180 N/m, c 7 N·s/m, F 27 N, dent 15 cm |
| Tracker | 30 Hz, 100 ms latency, MA(6), exponential α 0.3 |
| Haptics | ~1000 Hz force loop |
| Frame time | 7–16 ms |
