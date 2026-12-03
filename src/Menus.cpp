#include "Menus.h"
#include <GL/freeglut.h>

Menus createMenus(void (*handler)(int command)) {
    // Submenus must exist before the menu that contains them.
    const char* rooms[] = { "Main Hall", "Modern Art", "Classical Art", "Sculpture",
                            "Impressionist", "Renaissance", "Algorithm Lab", "Sculpture Garden",
                            "3-D and VR Lab" };
    const int goTo = glutCreateMenu(handler);
    for (int i = 0; i < 9; ++i) glutAddMenuEntry(rooms[i], CMD_GOTO + i);

    const char* exhibits[] = { "Line drawing", "Mid-point circle", "Area filling", "Line clipping",
                               "Polygon clipping", "2-D transformations", "Window to viewport" };
    const int openLab = glutCreateMenu(handler);
    for (int i = 0; i < 7; ++i) glutAddMenuEntry(exhibits[i], CMD_EXHIBIT + i);
    const char* exhibits2[] = { "Indexed colour", "Input modes", "VR input: tracker, gestures", "3-D clipping",
                                "Scan-line, area subdivision", "BSP tree, octree", "Haptic texture" };
    const int openLab2 = glutCreateMenu(handler);
    for (int i = 0; i < 7; ++i) glutAddMenuEntry(exhibits2[i], CMD_EXHIBIT + 7 + i);
    const int open = glutCreateMenu(handler);
    glutAddSubMenu("Algorithm Lab", openLab);
    glutAddSubMenu("3-D and VR Lab", openLab2);

    const int floor = glutCreateMenu(handler);
    glutAddMenuEntry("Polished marble", CMD_FLOOR_MARBLE);
    glutAddMenuEntry("Hardwood", CMD_FLOOR_WOOD);

    const int view = glutCreateMenu(handler);
    glutAddMenuEntry("1st person", CMD_PERSON + 0);
    glutAddMenuEntry("2nd person", CMD_PERSON + 1);
    glutAddMenuEntry("3rd person", CMD_PERSON + 2);
    const char* projections[] = { "Perspective", "Orthographic", "Top view", "Isometric", "Oblique" };
    for (int i = 0; i < 5; ++i) glutAddMenuEntry(projections[i], CMD_PROJECTION + i);
    glutAddMenuEntry("Stereo off", CMD_STEREO + 0);
    glutAddMenuEntry("Stereo side by side", CMD_STEREO + 1);
    glutAddMenuEntry("Stereo red-cyan", CMD_STEREO + 2);
    glutAddMenuEntry("Minimap on / off", CMD_MINIMAP);
    glutAddMenuEntry("Floor reflections on / off", CMD_REFLECTIONS);
    glutAddMenuEntry("Garden: day", CMD_TIME + 0);
    glutAddMenuEntry("Garden: sunset", CMD_TIME + 1);
    glutAddMenuEntry("Garden: night", CMD_TIME + 2);

    const int demos = glutCreateMenu(handler);
    glutAddMenuEntry("Gasket: next level", CMD_GASKET);
    glutAddMenuEntry("Bench: visibility method", CMD_VISIBILITY);
    glutAddMenuEntry("Bench: back-face culling", CMD_CULLING);
    glutAddMenuEntry("Bench: wireframe", CMD_WIREFRAME);

    Menus menus;
    menus.walking = glutCreateMenu(handler);
    glutAddSubMenu("Go to", goTo);
    glutAddSubMenu("Open exhibit", open);
    glutAddSubMenu("View", view);
    glutAddSubMenu("Graphics demos", demos);
    glutAddSubMenu("Floor", floor);
    glutAddMenuEntry("Guided tour start / end", CMD_TOUR);
    glutAddMenuEntry("Sound on / off", CMD_SOUND);
    glutAddMenuEntry("Help", CMD_HELP);
    glutAddMenuEntry("Lights on / off", CMD_LIGHTS);
    glutAddMenuEntry("Exit museum", CMD_EXIT);

    menus.exhibit = glutCreateMenu(handler);
    glutAddMenuEntry("Previous method", CMD_PREVIOUS);
    glutAddMenuEntry("Next method", CMD_NEXT);
    glutAddMenuEntry("Increase size", CMD_INCREASE);
    glutAddMenuEntry("Decrease size", CMD_DECREASE);
    glutAddMenuEntry("Pause / play", CMD_PAUSE);
    glutAddMenuEntry("Single step", CMD_STEP);
    glutAddMenuEntry("Restart", CMD_RESTART);
    glutAddMenuEntry("Back to museum", CMD_CLOSE);
    return menus;
}
