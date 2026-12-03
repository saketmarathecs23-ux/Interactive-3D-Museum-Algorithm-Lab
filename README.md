# Interactive 3D Museum and Algorithm Lab

A walk-through museum in **C++**, **OpenGL (fixed-function)** and **freeGLUT** whose
rooms demonstrate the Computer Graphics and Virtual Reality syllabus (CS373IA).
Desktop only: no headset needed, no game engine.

## Credits

The museum (six galleries, textured paintings, lighting, sculptures with planar
shadows, first-person camera and HUD) is the work of **olibbeto**:
[Interactive-3D-Museum-Art-Gallery-Explorer](https://github.com/olibbeto/Interactive-3D-Museum-Art-Gallery-Explorer),
reused with the author's permission.

This version adds the Algorithm Lab, the 3-D and VR Lab, the open-air Sculpture Garden, 1st / 2nd / 3rd
person views with a walking avatar, reflective floors, sun shadows and a day / sunset / night cycle, menus and picking, the extra
projections, the interactive installations, the guide robot and the feedback effects. `git log` and
`git diff bb9c3f6` show exactly what changed.

## Run

Double-click `run.bat` (Windows with Visual Studio 2022). Or with CMake:

```bash
cmake -S . -B build
cmake --build build --config Release
```

Start the program from this folder, because textures are loaded from `assets/`.
CMake downloads freeGLUT the first time, so that build needs an internet connection.

## Controls

| Input | Action |
| :--- | :--- |
| `Enter` | Start |
| `W` `A` `S` `D`, mouse | Walk and look |
| `E` or left click | Open the painting or screen under the crosshair; ask the guide for a tour |
| Hold left button | Poke the soft ball |
| Right click | Menu (different on a full-screen exhibit) |
| `1` `2` `3` | First, second or third person view |
| `R` | Floor reflections on / off |
| `N` | Garden: day, sunset, night |
| `T` | Guided tour on / off |
| `P` | Perspective, orthographic, top, isometric, oblique |
| `V` | Stereo: off, side by side, red-cyan |
| `M` | Minimap |
| `G` | Sierpinski gasket level |
| `Z` `C` `X` | Lab bench: visibility method, back-face culling, wireframe |
| `L` `F` `K` | Lights, floor style, sound |
| `H` | Help |
| `Esc` | Close, or quit |

On a full-screen exhibit: arrows change method or size, click sets points, `Space`
pauses, `N` steps once, `R` restarts, `E` or `Esc` closes. Some exhibits also read
the moving mouse (tracker, haptic probe), a drag (gestures) or other keys (input modes).
On the wall, each screen demonstrates itself and steps through its methods on its own.

## Syllabus map

| Unit | Topic | Where to see it | Code |
| :-- | :--- | :--- | :--- |
| I | 3-D Sierpinski gasket | Sculpture Gallery (`G`) | `Installations.cpp` |
| I | Display lists | Gasket levels; walls and ceilings | `Installations.cpp`, `Museum.cpp` |
| I | Primitives, colour, attributes | Gasket, exhibits | `Exhibits.cpp` |
| I | Indexed colour, colour lookup table | 3-D and VR Lab screen 1 | `Lab2Exhibits.cpp` |
| II | Event-driven input, window events, menus | Whole program | `main.cpp`, `Menus.cpp` |
| II | Pick and locator devices | Crosshair picking, exhibit clicks | `Picking.h`, `AlgoRoom.cpp` |
| II | Request, sample and event input modes | 3-D and VR Lab screen 2 | `Lab2Exhibits.cpp` |
| II | Trackers (simulated: rate, latency, jitter, filtering) | 3-D and VR Lab screen 3 | `Lab2Exhibits.cpp` |
| II | Gesture input (template matching) | 3-D and VR Lab screen 3 | `Visibility.cpp` |
| II | Sound output, haptic stand-in | Positioned chime; bump shake and flash | `Feedback.cpp` |
| III | DDA, Bresenham, mid-point circle | Lab screens 1 and 2 | `Algorithms.cpp` |
| III | Scan-line, boundary and flood fill | Lab screen 3 | `Algorithms.cpp` |
| III | Cohen-Sutherland, Liang-Barsky | Lab screen 4 | `Algorithms.cpp` |
| III | Sutherland-Hodgman | Lab screen 5 | `Algorithms.cpp` |
| III | 2-D transforms, homogeneous matrices | Lab screen 6 | `Algorithms.cpp` |
| III | Viewing pipeline, window to viewport | Lab screen 7; minimap | `Exhibits.cpp`, `Views.cpp` |
| III | Reflection transformation | Mirror-polished floors (`R`) | `main.cpp` |
| IV | Projection onto a plane (shadow matrix) | Garden shadows of trees, robot and you | `Garden.cpp` |
| IV | Viewing coordinates, camera placement | 1st / 2nd / 3rd person (`1` `2` `3`) | `CameraRig.cpp` |
| IV | Projections, viewports | `P`, `M` | `Views.cpp` |
| IV | Depth buffer, depth sort, back-face removal | Lab bench (`Z`, `C`) | `Installations.cpp` |
| IV | 3-D clipping: Cohen-Sutherland and Liang-Barsky | 3-D and VR Lab screen 4; live clip planes on the centrepiece | `Visibility.cpp`, `Installations.cpp` |
| IV | Scan-line and area-subdivision (Warnock) methods | 3-D and VR Lab screen 5 | `Visibility.cpp` |
| IV | BSP-tree and octree methods | 3-D and VR Lab screen 6 | `Visibility.cpp` |
| V | Object hierarchy, transformations | Guide robot, avatar's limbs, garden orrery | `GuideRobot.cpp`, `Avatar.cpp`, `Garden.cpp` |
| V | Physical modelling (particles under gravity) | Garden fountain | `Garden.cpp` |
| V | Object visual appearance | Day / sunset / night (`N`): sky, sun and moon, stars, lamps, fog; procedural textures | `Garden.cpp` |
| V | Behaviour modelling | Robot's idle / walk / talk / wait states | `GuideRobot.cpp` |
| V | Collision detection | Walls, plinths, robot; camera kept inside rooms | `Camera.cpp`, `CameraRig.cpp` |
| V | Force computation, smoothing, surface deformation | Soft ball | `Installations.cpp` |
| V | Haptic texturing | 3-D and VR Lab screen 7 | `Lab2Exhibits.cpp` |
| V | Viewing the 3-D world (stereo) | `V` | `Views.cpp` |

### Limits

Everything in the syllabus is shown, but some of it is simulated because this is a
desktop program: there is no real tracker, glove or haptic device, so the tracker,
gestures and haptic forces are computed and drawn on screen from the mouse. Indexed
colour uses a lookup table in software; OpenGL's own colour-index mode is not used.

## Performance

Each room's contents are drawn only when the room can be seen (from inside, or through a
doorway), and static geometry is kept in display lists. On Intel Iris Xe graphics most
views take 7 to 16 ms per frame; side-by-side stereo about 22 ms.

## Source layout

| File | Contents |
| :--- | :--- |
| `src/main.cpp` | GLUT callbacks and program state |
| `src/Museum`, `Artwork`, `Sculpture`, `Lighting`, `Texture`, `Camera`, `Input`, `UI` | Original museum, with small extensions |
| `src/Algorithms` | Unit III algorithms, no OpenGL |
| `src/Exhibits`, `AlgoRoom` | Lab screens and their controls |
| `src/Menus`, `Picking`, `Views` | Menus, ray picking, projections and stereo |
| `src/Installations`, `GuideRobot`, `Feedback`, `Overlay` | 3-D pieces, robot, sound, extra HUD |
| `src/Visibility` | 3-D clipping, visible-surface methods and gesture matching, no OpenGL |
| `src/Lab2Exhibits`, `Canvas.h` | 3-D and VR Lab screens; drawing helpers shared by all screens |
| `src/CameraRig`, `Avatar` | Person views and the visitor's body |
| `src/Garden` | Sculpture Garden, sky and sunlight |
