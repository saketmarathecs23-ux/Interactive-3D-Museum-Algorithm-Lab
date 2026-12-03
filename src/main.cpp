#include <GL/freeglut.h>
#ifndef GL_MULTISAMPLE
#define GL_MULTISAMPLE 0x809D // not in the OpenGL 1.1 header shipped with Windows
#endif
#include <cctype>
#include <iostream>
#include <string>
#include <vector>
#include "Camera.h"
#include "Museum.h"
#include "UI.h"
#include "Lighting.h"
#include "Input.h"
#include "AlgoRoom.h"
#include "Menus.h"
#include "Views.h"
#include "Installations.h"
#include "GuideRobot.h"
#include "Feedback.h"
#include "Overlay.h"
#include "CameraRig.h"
#include "Avatar.h"
#include "Garden.h"
#include <cmath>

// Global instances
Camera camera(0.0f, 1.7f, 3.0f); // Player starts inside the museum, away from the back wall
Museum museum;
UI ui;
Lighting lighting;
Input input;
AlgoRoom algoRoom;
Installations installations;
GuideRobot robot;
Feedback feedback;
Garden garden;
Avatar avatar;
CameraRig rig;

// Window size
int windowWidth = 1280;
int windowHeight = 720;

// Timing
int lastTime = 0;

// State
bool gameStarted = false;
ArtInfo panelInfo; // painting shown by the info panel
Projection projection = PERSPECTIVE;
Stereo stereo = MONO;
bool showMinimap = true;
bool showHelp = false;
bool reflections = true;

// Menus and cursor
Menus menus = {0, 0};
int attachedMenu = 0;
bool menuInUse = false;
bool cursorHidden = false;

// How far away something can be picked with the crosshair, in metres
const float PICK_RANGE = 7.0f;

// What the crosshair is on. At most one of the first four is set.
struct Target {
    int station;  // exhibit number, or -1
    bool artwork; // true if info holds a painting
    bool robot;
    bool ball;
    ArtInfo info;
};

Eye viewEye() { return rig.eye(camera, museum.getCollisionBoundaries()); }

Target pickTarget() {
    Target target = {-1, false, false, false, ArtInfo()};
    if (projection != PERSPECTIVE) return target; // the crosshair ray assumes perspective

    const Eye aim = rig.aim(camera, museum.getCollisionBoundaries());
    const Vector3 eye = aim.pos, dir = aim.dir;
    // In 3rd person the ray starts behind the visitor, so reach that much further.
    const Vector3 head = camera.getPosition();
    const float extra = std::sqrt((eye.x - head.x) * (eye.x - head.x) + (eye.y - head.y) * (eye.y - head.y) +
                                  (eye.z - head.z) * (eye.z - head.z));

    // Free-standing things come first: they are in front of the walls.
    const Vector3 guide = robot.getPosition();
    if (museum.inSameRoom(eye.x, eye.z, guide.x, guide.z) && robot.isHitBy(eye, dir, PICK_RANGE + extra)) {
        target.robot = true;
    } else if (museum.inSameRoom(eye.x, eye.z, 3.2f, -8.0f) && installations.pickBall(eye, dir, 4.0f + extra)) {
        target.ball = true;
    } else {
        target.station = algoRoom.pickStation(eye, dir, PICK_RANGE + extra);
        if (target.station < 0) {
            target.artwork = museum.pickArtwork(eye, dir, PICK_RANGE + extra, target.info);
        }
    }
    return target;
}

void startTour() {
    robot.startTour();
    camera.teleport(0.0f, 1.5f, -61.0f); // stand facing the guide
    ui.showToast("GUIDED TOUR: FOLLOW THE ROBOT (T TO END)");
}

void toggleTour() {
    if (robot.isTouring()) {
        robot.endTour();
        ui.showToast("TOUR ENDED");
    } else {
        startTour();
    }
}

// Used by both the E key and the left mouse button.
void activateTarget() {
    const Target target = pickTarget();
    if (target.station >= 0) {
        algoRoom.open(target.station);
    } else if (target.artwork) {
        panelInfo = target.info;
        ui.openInteractionPanel();
    } else if (target.robot) {
        if (!robot.isTouring()) startTour();
    } else if (target.ball) {
        const Eye aim = rig.aim(camera, museum.getCollisionBoundaries());
        installations.press(aim.pos, aim.dir);
        feedback.playTouch();
    }
}

void init() {
    glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    glEnable(GL_CULL_FACE); // Back-face culling
    glEnable(GL_MULTISAMPLE);

    // Smooth shading
    glShadeModel(GL_SMOOTH);

    // Setup lighting
    lighting.init();

    // Initialize museum content
    museum.init();
    garden.init();
    museum.addCollisionBoxes(garden.collisionBoxes());

    // Ignore key repeat to ensure smooth WASD movement
    glutIgnoreKeyRepeat(1);
}

bool indoorsVisible();
bool reflectionsOn() { return reflections && !isOverhead(projection) && indoorsVisible(); }

// Visibility culling. A room is drawn only if the visitor is in it, or can see
// into it: some sample point in the room, or just inside one of its doorways,
// is roughly in front of the camera with no wall in between.
struct RoomShape {
    float minX, minZ, maxX, maxZ;
    std::vector<std::pair<float, float> > doors; // door centres on the room's edge
};

const int ROOMS = 9;
const RoomShape ROOM_SHAPES[ROOMS] = {
    { -5, -5, 5, 5, { {-5, 0}, {5, 0}, {0, -5}, {0, 5} } },                 // 0 Main Hall
    { -20, -5, -5, 5, { {-5, 0}, {-12.5f, -5} } },                          // 1 Modern
    { 5, -5, 20, 5, { {5, 0}, {12.5f, -5}, {14.5f, 5} } },                  // 2 Classical
    { -5, -20, 5, -5, { {0, -5}, {-5, -12.5f}, {5, -12.5f}, {0, -20} } },   // 3 Sculpture
    { -20, -20, -5, -5, { {-12.5f, -5}, {-5, -12.5f} } },                   // 4 Impressionist
    { 5, -20, 20, -5, { {12.5f, -5}, {5, -12.5f} } },                       // 5 Renaissance
    { -10, 5, 10, 19, { {0, 5} } },                                         // 6 Algorithm Lab
    { -14, -44, 14, -20, { {0, -20} } },                                    // 7 Garden
    { 10, 5, 22, 19, { {14.5f, 5} } }                                       // 8 3-D and VR Lab
};
bool roomVisible[ROOMS] = { true, true, true, true, true, true, true, true, true };

bool pointVisible(const Eye& e, float x, float z) {
    const float dx = x - e.pos.x, dz = z - e.pos.z;
    const float distance = std::sqrt(dx * dx + dz * dz);
    // More than about 75 degrees off the view direction cannot be on screen
    if (distance > 0.5f && dx * e.dir.x + dz * e.dir.z < 0.26f * distance * std::sqrt(1.0f - e.dir.y * e.dir.y)) return false;
    return lineOfSight(e.pos, { x, 1.5f, z }, museum.getCollisionBoundaries());
}

void updateVisibility(const Eye& e) {
    for (int r = 0; r < ROOMS; ++r) {
        const RoomShape& room = ROOM_SHAPES[r];
        bool seen = isOverhead(projection) ||
                    (e.pos.x >= room.minX && e.pos.x <= room.maxX && e.pos.z >= room.minZ && e.pos.z <= room.maxZ);
        // Just inside each doorway: the centre and both sides
        for (size_t d = 0; d < room.doors.size() && !seen; ++d) {
            float x = room.doors[d].first, z = room.doors[d].second;
            const bool sideWall = std::fabs(x - room.minX) < 0.01f || std::fabs(x - room.maxX) < 0.01f;
            if (sideWall) x += std::fabs(x - room.minX) < 0.01f ? 0.3f : -0.3f;
            else z += std::fabs(z - room.minZ) < 0.01f ? 0.3f : -0.3f;
            for (float along : { 0.0f, -1.5f, 1.5f }) {
                if (pointVisible(e, sideWall ? x : x + along, sideWall ? z + along : z)) { seen = true; break; }
            }
        }
        // A grid of points over the floor
        for (int gx = 1; gx <= 4 && !seen; ++gx)
            for (int gz = 1; gz <= 4 && !seen; ++gz)
                seen = pointVisible(e, room.minX + (room.maxX - room.minX) * gx / 5.0f,
                                    room.minZ + (room.maxZ - room.minZ) * gz / 5.0f);
        roomVisible[r] = seen;
    }
}

bool indoorsVisible() {
    for (int r = 0; r < ROOMS; ++r) if (r != 7 && roomVisible[r]) return true; // 7 is outdoors
    return false;
}

// Everything except the polished floor. mirrored: drawn upside down as the
// floor's reflection, so cast shadows (which lie on the floor) are left out.
void drawScene(bool mirrored) {
    const bool overhead = isOverhead(projection);
    const Vector3 me = camera.getPosition();

    // Pass sculpture gallery light position for planar dynamic shadows
    const float* sculpLight = (!mirrored && lighting.isEnabled()) ? lighting.getLightPos(3) : nullptr;

    // Draw the museum architecture, artworks, and sculptures with dynamic planar shadows
    if (indoorsVisible()) museum.draw(me, sculpLight, !overhead, !reflectionsOn());

    // Draw glowing ceiling track lights and spotlights
    if (!overhead) lighting.drawFixtures(roomVisible);

    // Algorithm Lab wall screens
    if (roomVisible[6] || roomVisible[8]) algoRoom.drawScreens(roomVisible[6], roomVisible[8]);

    // Outdoors: garden and anything standing in it is lit by the sun
    if (roomVisible[7] && !mirrored) garden.draw(); // too small in the reflection to matter

    const Vector3 guide = robot.getPosition();
    if (Garden::isOutside(guide.z)) garden.beginSunlight();
    robot.draw();
    if (Garden::isOutside(guide.z)) garden.endSunlight();

    const bool showBody = overhead || rig.avatarVisible(camera, museum.getCollisionBoundaries());
    if (showBody) {
        if (Garden::isOutside(me.z)) garden.beginSunlight();
        avatar.draw(me, camera.getForward(), camera.getLookDirection().y);
        if (Garden::isOutside(me.z)) garden.endSunlight();
    }

    installations.draw(!overhead && me.z > 5.0f, viewEye().pos, roomVisible[3], roomVisible[6], roomVisible[8]);
    if (overhead) drawWallTops(museum.getCollisionBoundaries());

    if (mirrored) return;
    // Outside, real shadows from the sun or moon; you cast one even in 1st person.
    if (roomVisible[7]) {
        if (Garden::isOutside(guide.z)) garden.castShadow([] { robot.draw(); });
        if (Garden::isOutside(me.z)) {
            garden.castShadow([&] { avatar.draw(me, camera.getForward(), camera.getLookDirection().y); });
        }
        garden.drawShadows();
    }
    // Indoors, a soft disc under the feet
    if (!Garden::isOutside(guide.z)) Garden::blobShadow(guide.x, guide.z, 0.55f);
    if (showBody && !Garden::isOutside(me.z)) Garden::blobShadow(me.x, me.z, 0.5f);
}

// Everything in the 3-D world. Called once per eye.
void drawWorld() {
    // Apply lighting after the view transform, so lights stay fixed in the world
    lighting.apply();
    const bool overhead = isOverhead(projection);
    const Eye view = viewEye();
    const Vector3 eye = view.pos;
    updateVisibility(view);
    if (!overhead && roomVisible[7]) garden.drawSky(eye);

    if (reflectionsOn()) {
        // Planar reflection with the stencil buffer:
        // 1. mark the floor's pixels in the stencil buffer, drawing nothing visible
        GLboolean colourMask[4];
        glGetBooleanv(GL_COLOR_WRITEMASK, colourMask); // anaglyph stereo uses one per eye
        glClear(GL_STENCIL_BUFFER_BIT);
        glEnable(GL_STENCIL_TEST);
        glStencilFunc(GL_ALWAYS, 1, 0xFF);
        glStencilOp(GL_KEEP, GL_KEEP, GL_REPLACE);
        glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
        glDepthMask(GL_FALSE);
        museum.drawFloors();
        glDepthMask(GL_TRUE);
        glColorMask(colourMask[0], colourMask[1], colourMask[2], colourMask[3]);

        // 2. draw the world reflected in y = 0, only where the floor is
        glStencilFunc(GL_EQUAL, 1, 0xFF);
        glStencilOp(GL_KEEP, GL_KEEP, GL_KEEP);
        glPushMatrix();
        glScalef(1.0f, -1.0f, 1.0f); // reflection transformation about the floor plane
        glFrontFace(GL_CW);          // mirroring reverses the winding of every polygon
        lighting.apply();            // lights are reflected too
        if (!overhead && roomVisible[7]) garden.drawSky(eye);
        drawScene(true);
        glFrontFace(GL_CCW);
        glPopMatrix();
        glDisable(GL_STENCIL_TEST);
        lighting.apply();

        // 3. the floor itself, partly transparent, over its reflection
        museum.drawFloors(museum.getFloorStyle() == 0 ? 0.80f : 0.88f);
    }
    drawScene(false);
}

void drawHud() {
    const bool split = stereo == SIDE_BY_SIDE && projection == PERSPECTIVE;

    if (split) {
        overlay::stereoCrosshairs(windowWidth, windowHeight);
    } else {
        const Target target = pickTarget();
        ui.setCrosshairVisible(rig.getMode() != SECOND_PERSON);
        const char* label = target.station >= 0 ? "OPEN EXHIBIT"
                          : target.robot ? "ASK FOR A TOUR"
                          : target.ball ? "HOLD TO POKE"
                          : "VIEW ARTWORK";
        ui.drawHUD(windowWidth, windowHeight, museum.getCurrentRoomName(),
                   target.station >= 0 || target.artwork || target.ball ||
                       (target.robot && !robot.isTouring()),
                   museum.getFloorStyle(), label);
        if (showMinimap) {
            drawMinimap(windowWidth, windowHeight, museum.getCollisionBoundaries(),
                        camera.getPosition(), camera.getForward(), robot.getPosition());
        }
    }

    std::string mode;
    if (projection != PERSPECTIVE) mode = std::string(projectionName(projection)) + "   (P for next)";
    else if (stereo != MONO) mode = std::string(stereoName(stereo)) + "   (V for next)";
    if (rig.getMode() != FIRST_PERSON && !isOverhead(projection)) {
        mode = std::string(personName(rig.getMode())) + " VIEW   (1 2 3)" + (mode.empty() ? "" : "   |   " + mode);
    }
    overlay::modeBanner(windowWidth, windowHeight, mode);

    overlay::subtitle(windowWidth, windowHeight, robot.subtitle());
    if (installations.isBallActive()) {
        overlay::forceMeter(windowWidth, windowHeight, installations.contactForce(),
                            installations.maxForce(), installations.dentDepth());
    }
    overlay::bumpFlash(windowWidth, windowHeight, feedback.flash());
}

void display() {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);

    if (!gameStarted) {
        ui.drawStartScreen(windowWidth, windowHeight);
        glutSwapBuffers();
        return;
    }

    museum.trackVisitor(camera.getPosition());
    renderViews(viewEye(), camera.getPosition(), windowWidth, windowHeight, projection, stereo,
                feedback.shake(), drawWorld);

    // A full-screen exhibit replaces the HUD
    if (algoRoom.isOpen()) {
        algoRoom.drawOverlay(windowWidth, windowHeight);
        glutSwapBuffers();
        return;
    }

    drawHud();

    // Draw interaction panel if active
    if (ui.isInteractionPanelOpen()) {
        ui.drawInteractionPanel(windowWidth, windowHeight, panelInfo);
    }
    if (showHelp) overlay::help(windowWidth, windowHeight);

    glutSwapBuffers();
}

void reshape(int w, int h) {
    if (h == 0) h = 1;
    windowWidth = w;
    windowHeight = h;
    glViewport(0, 0, w, h);
}

// Keep the cursor and the right-button menu matched to what is on screen.
// Menus must not be changed while one is open, so this runs from update().
void syncInputState() {
    if (menuInUse) return;

    const bool hide = gameStarted && !algoRoom.isOpen();
    if (hide != cursorHidden) {
        glutSetCursor(hide ? GLUT_CURSOR_NONE : GLUT_CURSOR_LEFT_ARROW);
        if (hide) glutWarpPointer(windowWidth / 2, windowHeight / 2);
        cursorHidden = hide;
    }

    const int wanted = !gameStarted ? 0 : (algoRoom.isOpen() ? menus.exhibit : menus.walking);
    if (wanted != 0 && wanted != attachedMenu) {
        glutSetMenu(wanted);
        glutAttachMenu(GLUT_RIGHT_BUTTON);
        attachedMenu = wanted;
    }
}

void step(float deltaTime) {
    const bool paused = !gameStarted || menuInUse || showHelp ||
                        ui.isInteractionPanelOpen() || algoRoom.isOpen();
    bool touching = false;

    if (!paused) {
        // The robot is a moving obstacle (unless it is already overlapping us).
        std::vector<BoundingBox> obstacles = museum.getCollisionBoundaries();
        const Vector3 p = camera.getPosition();
        const BoundingBox r = robot.getBox();
        const bool overlapping = p.x + 0.3f > r.minX && p.x - 0.3f < r.maxX &&
                                 p.z + 0.3f > r.minZ && p.z - 0.3f < r.maxZ;
        if (!overlapping) obstacles.push_back(r);

        const Vector3 before = camera.getPosition();
        camera.update(input, deltaTime, obstacles); // collision detection
        const Vector3 after = camera.getPosition();
        avatar.update(deltaTime, std::sqrt((after.x - before.x) * (after.x - before.x) +
                                           (after.z - before.z) * (after.z - before.z)));
        const bool moving = input.isKeyDown('w') || input.isKeyDown('a') ||
                            input.isKeyDown('s') || input.isKeyDown('d');
        touching = moving && camera.isBlocked();

        robot.update(deltaTime, camera.getPosition());
        if (robot.consumeArrival()) {
            feedback.playChime(robot.getPosition(), camera.getPosition(), camera.getForward());
        }
    } else {
        installations.release();
    }

    feedback.update(deltaTime, touching);
    rig.update(deltaTime);
    museum.trackVisitor(camera.getPosition());
    garden.update(deltaTime);
    installations.update(deltaTime);
    museum.updateAnimations(deltaTime);
    algoRoom.update(deltaTime);
}

void update() {
    int currentTime = glutGet(GLUT_ELAPSED_TIME);
    float deltaTime = (currentTime - lastTime) / 1000.0f;
    lastTime = currentTime;

    syncInputState();
    step(deltaTime > 0.1f ? 0.1f : deltaTime); // a stall must not tunnel through walls

    glutPostRedisplay();
}

void toggleLights() {
    lighting.toggle();
    ui.showToast(lighting.isEnabled() ? "LIGHTING: ON" : "LIGHTING: OFF");
}

void toggleFloor() {
    museum.toggleFloorStyle();
    ui.showToast(museum.getFloorStyle() == 0 ? "FLOOR: POLISHED MARBLE" : "FLOOR: RICH HARDWOOD");
}

void setPerson(PersonView p) {
    rig.setMode(p);
    ui.showToast(std::string(personName(p)) + " VIEW");
}

void toggleReflections() {
    reflections = !reflections;
    ui.showToast(reflections ? "FLOOR REFLECTIONS: ON" : "FLOOR REFLECTIONS: OFF");
}

void setTimeOfDay(Garden::TimeOfDay t) {
    garden.setTimeOfDay(t);
    ui.showToast(std::string("GARDEN: ") + Garden::timeName(t));
}

void setProjection(Projection p) {
    projection = p;
    if (p != PERSPECTIVE) stereo = MONO; // stereo needs a perspective view
}

void setStereo(Stereo s) {
    stereo = s;
    if (s != MONO) projection = PERSPECTIVE;
}

void toggleSound() {
    feedback.toggleSound();
    ui.showToast(feedback.isSoundOn() ? "SOUND: ON" : "SOUND: OFF");
}

void nextGasketLevel() {
    installations.cycleGasketLevel();
    ui.showToast("GASKET LEVEL " + std::to_string(installations.getGasketLevel()));
}

void nextVisibility() {
    installations.cycleVisibility();
    ui.showToast("BENCH: " + installations.visibilityName());
}

void toggleCulling() {
    installations.toggleCulling();
    ui.showToast(installations.isCulling() ? "BACK-FACE CULLING: ON" : "BACK-FACE CULLING: OFF");
}

void toggleWireframe() {
    installations.toggleWireframe();
    ui.showToast(installations.isWireframe() ? "WIREFRAME: ON" : "WIREFRAME: OFF");
}

// Where "Go to" puts the visitor in each room: x, z, heading in degrees
void goToRoom(int room) {
    static const float spots[ROOMS][3] = {
        {   0.0f,  2.0f, -90.0f }, // Main Hall
        {  -8.0f,  0.0f, 180.0f }, // Modern Art
        {   8.0f,  0.0f,   0.0f }, // Classical Art
        {   0.0f, -7.0f, -90.0f }, // Sculpture
        { -12.5f, -9.0f, -90.0f }, // Impressionist
        {  12.5f, -9.0f, -90.0f }, // Renaissance
        {   0.0f,  8.0f,  90.0f }, // Algorithm Lab
        {   0.0f, -23.0f, -90.0f }, // Sculpture Garden
        {  14.5f,  6.5f,  90.0f }  // 3-D and VR Lab
    };
    if (room < 0 || room >= ROOMS) return;
    camera.teleport(spots[room][0], spots[room][1], spots[room][2]);
}

void menuSelected(int command) {
    if (!gameStarted) return;
    ui.closeInteractionPanel();
    showHelp = false;

    if (command >= CMD_GOTO && command < CMD_EXHIBIT) {
        goToRoom(command - CMD_GOTO);
    } else if (command >= CMD_EXHIBIT && command < CMD_LIGHTS) {
        algoRoom.open(command - CMD_EXHIBIT);
    } else if (command >= CMD_PROJECTION && command < CMD_PROJECTION + PROJECTION_COUNT) {
        setProjection((Projection)(command - CMD_PROJECTION));
    } else if (command >= CMD_STEREO && command < CMD_STEREO + STEREO_COUNT) {
        setStereo((Stereo)(command - CMD_STEREO));
    } else if (command >= CMD_PERSON && command < CMD_PERSON + PERSON_COUNT) {
        setPerson((PersonView)(command - CMD_PERSON));
    } else if (command == CMD_REFLECTIONS) {
        toggleReflections();
    } else if (command >= CMD_TIME && command < CMD_TIME + Garden::TIME_COUNT) {
        setTimeOfDay((Garden::TimeOfDay)(command - CMD_TIME));
    } else {
        switch (command) {
            case CMD_LIGHTS:       toggleLights(); break;
            case CMD_FLOOR_MARBLE: if (museum.getFloorStyle() != 0) toggleFloor(); break;
            case CMD_FLOOR_WOOD:   if (museum.getFloorStyle() != 1) toggleFloor(); break;
            case CMD_EXIT:         exit(0);
            case CMD_PREVIOUS:     algoRoom.specialPressed(GLUT_KEY_LEFT); break;
            case CMD_NEXT:         algoRoom.specialPressed(GLUT_KEY_RIGHT); break;
            case CMD_INCREASE:     algoRoom.specialPressed(GLUT_KEY_UP); break;
            case CMD_DECREASE:     algoRoom.specialPressed(GLUT_KEY_DOWN); break;
            case CMD_PAUSE:        algoRoom.keyPressed(' '); break;
            case CMD_STEP:         algoRoom.keyPressed('n'); break;
            case CMD_RESTART:      algoRoom.keyPressed('r'); break;
            case CMD_CLOSE:        algoRoom.close(); break;
            case CMD_MINIMAP:      showMinimap = !showMinimap; break;
            case CMD_TOUR:         toggleTour(); break;
            case CMD_SOUND:        toggleSound(); break;
            case CMD_HELP:         showHelp = true; break;
            case CMD_GASKET:       nextGasketLevel(); break;
            case CMD_VISIBILITY:   nextVisibility(); break;
            case CMD_CULLING:      toggleCulling(); break;
            case CMD_WIREFRAME:    toggleWireframe(); break;
        }
    }
    glutPostRedisplay();
}

void menuStatus(int status, int x, int y) {
    menuInUse = (status == GLUT_MENU_IN_USE);
    if (menuInUse) {
        input.clear(); // key releases can be lost while a menu is open
        installations.release();
        glutSetCursor(GLUT_CURSOR_LEFT_ARROW);
        cursorHidden = false;
    }
}

// Single-press commands while walking. Returns false for other keys.
bool walkingCommand(char key) {
    switch (key) {
        case 'l': toggleLights(); return true;
        case 'f': toggleFloor(); return true;
        case 't': toggleTour(); return true;
        case 'p': setProjection((Projection)((projection + 1) % PROJECTION_COUNT)); return true;
        case 'v': setStereo((Stereo)((stereo + 1) % STEREO_COUNT)); return true;
        case 'm': showMinimap = !showMinimap; return true;
        case 'g': nextGasketLevel(); return true;
        case 'z': nextVisibility(); return true;
        case 'c': toggleCulling(); return true;
        case 'x': toggleWireframe(); return true;
        case 'k': toggleSound(); return true;
        case 'h': showHelp = !showHelp; return true;
        case '1': setPerson(FIRST_PERSON); return true;
        case '2': setPerson(SECOND_PERSON); return true;
        case '3': setPerson(THIRD_PERSON); return true;
        case 'r': toggleReflections(); return true;
        case 'n': setTimeOfDay((Garden::TimeOfDay)((garden.timeOfDay() + 1) % Garden::TIME_COUNT)); return true;
        default: return false;
    }
}

void keyboardDown(unsigned char key, int x, int y) {
    if (!gameStarted) {
        if (key == 13) { // ENTER
            gameStarted = true;
        }
        return;
    }

    // While an exhibit is full-screen it owns the keyboard
    if (algoRoom.isOpen()) {
        if (key == 27 || key == 'e' || key == 'E') {
            algoRoom.close();
        } else {
            algoRoom.keyPressed(key);
        }
        return;
    }

    if (key == 27) { // ESC
        if (showHelp) {
            showHelp = false;
        } else if (ui.isInteractionPanelOpen()) {
            ui.closeInteractionPanel();
        } else {
            exit(0);
        }
    } else if (key == 'e' || key == 'E') {
        if (ui.isInteractionPanelOpen()) {
            ui.closeInteractionPanel();
        } else if (!showHelp) {
            activateTarget();
        }
    } else if (!walkingCommand((char)std::tolower(key))) {
        input.setKeyDown(key);
    }
}

void keyboardUp(unsigned char key, int x, int y) {
    if (key == 'e' || key == 'E') installations.release();
    input.setKeyUp(key);
}

// Pointer movement while a full-screen exhibit is open goes to the exhibit
void exhibitMotion(int x, int y, bool buttonDown) {
    if (gameStarted && !menuInUse && algoRoom.isOpen()) algoRoom.mouseMoved(x, y, windowWidth, windowHeight, buttonDown);
}

void mouseDrag(int x, int y) { exhibitMotion(x, y, true); }

void mouseMotion(int x, int y) {
    if (algoRoom.isOpen()) { exhibitMotion(x, y, false); return; }
    if (!gameStarted || menuInUse || ui.isInteractionPanelOpen()) return;

    int centerX = windowWidth / 2;
    int centerY = windowHeight / 2;

    if (x == centerX && y == centerY) return;

    float deltaX = (float)(x - centerX);
    float deltaY = (float)(y - centerY);

    camera.processMouse(deltaX, deltaY);

    // Reset mouse to center
    glutWarpPointer(centerX, centerY);
}

void specialDown(int key, int x, int y) {
    algoRoom.specialPressed(key);
}

void mouseButton(int button, int state, int x, int y) {
    if (!gameStarted || button != GLUT_LEFT_BUTTON) return;
    if (state != GLUT_DOWN) {
        installations.release();
        if (algoRoom.isOpen()) algoRoom.mouseReleased(x, y, windowWidth, windowHeight);
        return;
    }

    if (algoRoom.isOpen()) {
        algoRoom.mouseClicked(x, y, windowWidth, windowHeight);
    } else if (showHelp) {
        showHelp = false;
    } else if (ui.isInteractionPanelOpen()) {
        ui.closeInteractionPanel();
    } else {
        activateTarget();
    }
}

int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutSetOption(GLUT_MULTISAMPLE, 4); // anti-aliasing: 4 samples per pixel
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH | GLUT_STENCIL | GLUT_MULTISAMPLE);
    glutInitWindowSize(windowWidth, windowHeight);
    glutInitWindowPosition(100, 100);
    glutCreateWindow("Interactive 3D Museum and Art Gallery Explorer");

    init();

    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutIdleFunc(update);
    glutKeyboardFunc(keyboardDown);
    glutKeyboardUpFunc(keyboardUp);
    glutPassiveMotionFunc(mouseMotion);
    glutMotionFunc(mouseDrag);
    glutSpecialFunc(specialDown);
    glutMouseFunc(mouseButton);
    menus = createMenus(menuSelected);
    glutMenuStatusFunc(menuStatus);

    glutMainLoop();

    return 0;
}
