#include <GL/freeglut.h>
#ifndef GL_MULTISAMPLE
#define GL_MULTISAMPLE 0x809D // not in the OpenGL 1.1 header shipped with Windows
#endif
#include <iostream>
#include "Camera.h"
#include "Museum.h"
#include "UI.h"
#include "Lighting.h"
#include "Input.h"
#include "AlgoRoom.h"
#include "Menus.h"

// Global instances
Camera camera(0.0f, 1.7f, 3.0f); // Player starts inside the museum, away from the back wall
Museum museum;
UI ui;
Lighting lighting;
Input input;
AlgoRoom algoRoom;

// Window size
int windowWidth = 1280;
int windowHeight = 720;

// Timing
int lastTime = 0;

// State
bool gameStarted = false;
ArtInfo panelInfo; // painting shown by the info panel

// Menus and cursor
Menus menus = {0, 0};
int attachedMenu = 0;
bool menuInUse = false;
bool cursorHidden = false;

// How far away something can be picked with the crosshair, in metres
const float PICK_RANGE = 7.0f;

// What the crosshair is on: an exhibit screen, a painting, or nothing.
struct Target {
    int station;  // exhibit number, or -1
    bool artwork; // true if info holds a painting
    ArtInfo info;
};

Target pickTarget() {
    Target target = {-1, false, ArtInfo()};
    const Vector3 eye = camera.getPosition();
    const Vector3 dir = camera.getLookDirection();
    target.station = algoRoom.pickStation(eye, dir, PICK_RANGE);
    if (target.station < 0) {
        target.artwork = museum.pickArtwork(eye, dir, PICK_RANGE, target.info);
    }
    return target;
}

// Used by both the E key and the left mouse button.
void activateTarget() {
    const Target target = pickTarget();
    if (target.station >= 0) {
        algoRoom.open(target.station);
    } else if (target.artwork) {
        panelInfo = target.info;
        ui.openInteractionPanel();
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

void display() {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);

    if (!gameStarted) {
        ui.drawStartScreen(windowWidth, windowHeight);
        glutSwapBuffers();
        return;
    }

    // 3D Projection
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(60.0, (double)windowWidth / (double)windowHeight, 0.1, 100.0);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    // Apply camera transformation
    camera.applyView();

    // Apply lighting before drawing objects
    lighting.apply();

    // Pass sculpture gallery light position for planar dynamic shadows
    const float* sculpLight = lighting.isEnabled() ? lighting.getLightPos(3) : nullptr;

    // Draw the museum architecture, artworks, and sculptures with dynamic planar shadows
    museum.draw(camera.getPosition(), sculpLight);

    // Draw glowing ceiling track lights and spotlights
    lighting.drawFixtures();

    // Algorithm Lab wall screens
    algoRoom.drawScreens();

    // A full-screen exhibit replaces the HUD
    if (algoRoom.isOpen()) {
        algoRoom.drawOverlay(windowWidth, windowHeight);
        glutSwapBuffers();
        return;
    }

    // Draw 2D HUD
    const Target target = pickTarget();
    ui.drawHUD(windowWidth, windowHeight, museum.getCurrentRoomName(),
               target.station >= 0 || target.artwork,
               museum.getFloorStyle(),
               target.station >= 0 ? "OPEN EXHIBIT" : "VIEW ARTWORK");

    // Draw interaction panel if active
    if (ui.isInteractionPanelOpen()) {
        ui.drawInteractionPanel(windowWidth, windowHeight, panelInfo);
    }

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

void update() {
    int currentTime = glutGet(GLUT_ELAPSED_TIME);
    float deltaTime = (currentTime - lastTime) / 1000.0f;
    lastTime = currentTime;

    syncInputState();

    if (gameStarted && !menuInUse && !ui.isInteractionPanelOpen() && !algoRoom.isOpen()) {
        camera.update(input, deltaTime, museum.getCollisionBoundaries());
    }

    museum.updateAnimations(deltaTime);
    algoRoom.update(deltaTime);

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

    if (command >= CMD_GOTO && command < CMD_EXHIBIT) {
        goToRoom(command - CMD_GOTO);
    } else if (command >= CMD_EXHIBIT && command < CMD_LIGHTS) {
        algoRoom.open(command - CMD_EXHIBIT);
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
        }
    }
    glutPostRedisplay();
}

void menuStatus(int status, int x, int y) {
    menuInUse = (status == GLUT_MENU_IN_USE);
    if (menuInUse) {
        input.clear(); // key releases can be lost while a menu is open
        glutSetCursor(GLUT_CURSOR_LEFT_ARROW);
        cursorHidden = false;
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
        if (ui.isInteractionPanelOpen()) {
            ui.closeInteractionPanel();
        } else {
            exit(0);
        }
    } else if (key == 'e' || key == 'E') {
        if (ui.isInteractionPanelOpen()) {
            ui.closeInteractionPanel();
        } else {
            activateTarget();
        }
    } else if (key == 'l' || key == 'L') {
        toggleLights();
    } else if (key == 'f' || key == 'F') {
        toggleFloor();
    } else {
        input.setKeyDown(key);
    }
}

void keyboardUp(unsigned char key, int x, int y) {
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
    if (!gameStarted || button != GLUT_LEFT_BUTTON || state != GLUT_DOWN) return;

    if (algoRoom.isOpen()) {
        algoRoom.mouseClicked(x, y, windowWidth, windowHeight);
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
