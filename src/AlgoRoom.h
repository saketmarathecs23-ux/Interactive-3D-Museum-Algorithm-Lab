#ifndef ALGOROOM_H
#define ALGOROOM_H

#include <memory>
#include <vector>
#include "Camera.h" // Vector3
#include "Exhibits.h"

// The Algorithm Lab: wall screens in the 3-D room, plus a full-screen view of
// one exhibit with keyboard and mouse control. The walls themselves are built
// by Museum, like every other room.
class AlgoRoom {
public:
    AlgoRoom();

    void update(float deltaTime);
    void drawScreens() const; // 3-D pass

    // Exhibit whose screen the ray hits within range, or -1.
    int pickStation(const Vector3& eye, const Vector3& dir, float range) const;

    bool isOpen() const { return active >= 0; }
    void open(int station) {
        if (station >= 0 && station < (int)exhibits.size()) active = station;
    }
    void close() { active = -1; }

    void drawOverlay(int width, int height) const;
    void keyPressed(unsigned char key);
    void specialPressed(int key);
    void mouseClicked(int x, int y, int width, int height);

private:
    struct Station {
        float x, z, rotY; // centre of the screen and the way it faces
    };

    std::vector<std::unique_ptr<Exhibit> > exhibits;
    std::vector<Station> stations;
    int active;

    void drawSign() const;
};

#endif // ALGOROOM_H
