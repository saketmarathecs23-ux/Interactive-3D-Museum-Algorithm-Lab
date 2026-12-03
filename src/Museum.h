#ifndef MUSEUM_H
#define MUSEUM_H

#include <vector>
#include <string>
#include "Artwork.h"
#include "Sculpture.h"
#include "Camera.h" // For BoundingBox and Vector3

struct Room {
    std::string name;
    float minX, minZ;
    float maxX, maxZ;
    
    bool contains(float x, float z) const {
        return x >= minX && x <= maxX && z >= minZ && z <= maxZ;
    }
};

class Museum {
public:
    Museum();
    
    void init();
    void updateAnimations(float deltaTime);
    // ceiling = false opens the roof for the overhead projections.
    void draw(const Vector3& playerPos, const float sculptureLightPos[4] = nullptr,
              bool ceiling = true, bool floor = true) const;
    // The floor alone; alpha < 1 blends it over a reflection.
    void drawFloors(float alpha = 1.0f) const;
    void addCollisionBoxes(const std::vector<BoundingBox>& extra) {
        collisionBoundaries.insert(collisionBoundaries.end(), extra.begin(), extra.end());
    }
    
    void toggleFloorStyle();
    int getFloorStyle() const { return floorStyle; }

    void trackVisitor(const Vector3& p) { updateCurrentRoom(p); } // for the location banner
    std::string getCurrentRoomName() const;
    const std::vector<BoundingBox>& getCollisionBoundaries() const { return collisionBoundaries; }
    
    // Nearest painting the ray hits, within range and in the visitor's room.
    bool pickArtwork(const Vector3& eye, const Vector3& dir, float range, ArtInfo& info) const;
    // True if both points (x, z) lie in one room, so no wall separates them.
    bool inSameRoom(float ax, float az, float bx, float bz) const;

private:
    std::vector<Room> rooms;
    std::vector<Artwork> artworks;
    std::vector<Sculpture> sculptures;
    std::vector<BoundingBox> collisionBoundaries;
    
    int currentRoomIndex;
    int floorStyle; // 0 = Polished Marble, 1 = Rich Hardwood
    // Display lists for the parts of the building that never change
    mutable unsigned int wallList, ceilingList, floorList;
    
    // Artwork textures
    unsigned int texRenaissance;
    unsigned int texImpressionist;
    unsigned int texModern;
    unsigned int texSurrealism;
    unsigned int texMonaLisa;
    unsigned int texStarryNight;
    unsigned int texGreatWave;
    unsigned int texMondrian;
    unsigned int texPearlEarring;
    unsigned int texKandinsky;
    unsigned int texVenus;
    
    // Architectural & Frame textures
    unsigned int texFloorMarble;
    unsigned int texFloorWood;
    unsigned int texWallPlaster;
    unsigned int texBaseboard;
    unsigned int texFrameGold;
    unsigned int texFrameWood;

    void updateCurrentRoom(const Vector3& playerPos);
    void buildArchitecture(bool ceiling, bool floor) const;
    void drawWalls() const;
    void drawBaseboards() const;
    void drawCeilings() const;
    void createCollisionBoundaries();
};

#endif // MUSEUM_H
