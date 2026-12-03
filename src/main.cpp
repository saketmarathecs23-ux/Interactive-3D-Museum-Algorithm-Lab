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

Target pickTarget() {
    Target target = {-1, false, false, false, ArtInfo()};
    if (projection != PERSPECTIVE) return target; // the crosshair ray assumes perspective

    const Vector3 eye = camera.getPosition();
    const Vector3 dir = camera.getLookDirection();

    // Free-standing things come first: they are in front of the walls.
    const Vector3 guide = robot.getPosition();
    if (museum.inSameRoom(eye.x, eye.z, guide.x, guide.z) && robot.isHitBy(eye, dir, PICK_RANGE)) {
        target.robot = true;
    } else if (museum.inSameRoom(eye.x, eye.z, 3.2f, -8.0f) && installations.pickBall(eye, dir, 4.0f)) {
        target.ball = true;
    } else {
        target.station = algoRoom.pickStation(eye, dir, PICK_RANGE);
        if (target.station < 0) {
            target.artwork = museum.pickArtwork(eye, dir, PICK_RANGE, target.info);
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
        installations.press(camera.getPosition(), camera.getLookDirection());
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

    // Ignore key repeat to ensure smooth WASD movement
    glutIgnoreKeyRepeat(1);
}

// Everything in the 3-D world. Called once per eye.
void drawWorld() {
    // Apply lighting after the view transform, so lights stay fixed in the world
    lighting.apply();

    const bool overhead = isOverhead(projection);

    // Pass sculpture gallery light position for planar dynamic shadows
    const float* sculpLight = lighting.isEnabled() ? lighting.getLightPos(3) : nullptr;

    // Draw the museum architecture, artworks, and sculptures with dynamic planar shadows
    museum.draw(camera.getPosition(), sculpLight, !overhead);

    // Draw glowing ceiling track lights and spotlights
    if (!overhead) lighting.drawFixtures();

    // Algorithm Lab wall screens
    algoRoom.drawScreens();

    robot.draw();
    installations.draw(!overhead && camera.getPosition().z > 5.0f, camera.getPosition());
    if (overhead) drawWallTops(museum.getCollisionBoundaries());
}

void drawHud() {
    const bool split = stereo == SIDE_BY_SIDE && projection == PERSPECTIVE;

    if (split) {
        overlay::stereoCrosshairs(windowWidth, windowHeight);
    } else {
        const Target target = pickTarget();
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

    renderViews(camera, windowWidth, windowHeight, projection, stereo, feedback.shake(), drawWorld);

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

        camera.update(input, deltaTime, obstacles); // collision detection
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
    static const float spots[7][3] = {
        {   0.0f,  2.0f, -90.0f }, // Main Hall
        {  -8.0f,  0.0f, 180.0f }, // Modern Art
        {   8.0f,  0.0f,   0.0f }, // Classical Art
        {   0.0f, -7.0f, -90.0f }, // Sculpture
        { -12.5f, -9.0f, -90.0f }, // Impressionist
        {  12.5f, -9.0f, -90.0f }, // Renaissance
        {   0.0f,  8.0f,  90.0f }  // Algorithm Lab
    };
    if (room < 0 || room >= 7) return;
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

void mouseMotion(int x, int y) {
    if (!gameStarted || menuInUse || ui.isInteractionPanelOpen() || algoRoom.isOpen()) return;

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
    glutSpecialFunc(specialDown);
    glutMouseFunc(mouseButton);
    menus = createMenus(menuSelected);
    glutMenuStatusFunc(menuStatus);

    glutMainLoop();

    return 0;
}
