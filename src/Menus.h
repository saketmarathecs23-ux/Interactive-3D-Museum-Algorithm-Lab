#ifndef MENUS_H
#define MENUS_H

// Right-click pop-up menus (GLUT). Every entry sends one of these commands to
// the handler given to createMenus.
enum MenuCommand {
    CMD_GOTO = 100,    // + room number
    CMD_EXHIBIT = 200, // + exhibit number
    CMD_LIGHTS = 300,
    CMD_FLOOR_MARBLE,
    CMD_FLOOR_WOOD,
    CMD_EXIT,
    CMD_PREVIOUS = 400, // control the full-screen exhibit
    CMD_NEXT,
    CMD_INCREASE,
    CMD_DECREASE,
    CMD_PAUSE,
    CMD_STEP,
    CMD_RESTART,
    CMD_CLOSE,
    CMD_PROJECTION = 500, // + Projection
    CMD_STEREO = 600,     // + Stereo
    CMD_MINIMAP = 700,
    CMD_TOUR,
    CMD_SOUND,
    CMD_HELP,
    CMD_GASKET,
    CMD_VISIBILITY,
    CMD_CULLING,
    CMD_WIREFRAME,
    CMD_PERSON = 800,  // + PersonView
    CMD_REFLECTIONS = 900,
    CMD_TIME = 1000    // + Garden::TimeOfDay
};

struct Menus {
    int walking; // used while walking round the museum
    int exhibit; // used on a full-screen exhibit
};

Menus createMenus(void (*handler)(int command));

#endif // MENUS_H
