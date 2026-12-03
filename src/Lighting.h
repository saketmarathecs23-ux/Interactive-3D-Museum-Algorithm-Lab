#ifndef LIGHTING_H
#define LIGHTING_H

class Lighting {
public:
    Lighting();
    
    void init();
    void apply();
    void toggle();
    bool isEnabled() const { return enabled; }
    const float* getLightPos(int index) const;
    // visible: one flag per room (same order as the lights); null draws all.
    void drawFixtures(const bool* visible = nullptr) const;
    
private:
    bool enabled;
};

#endif // LIGHTING_H

