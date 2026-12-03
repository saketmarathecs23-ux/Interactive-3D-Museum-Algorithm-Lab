#ifndef FEEDBACK_H
#define FEEDBACK_H

#include "Camera.h"

// Stand-ins for VR output devices: sound (with direction and distance) and a
// visual/shake cue in place of haptic force when the visitor bumps into things.
class Feedback {
public:
    Feedback();

    void update(float deltaTime, bool touching); // touching: movement is blocked

    float shake() const;  // sideways camera offset in metres
    float flash() const;  // 0..1 strength of the bump highlight

    void playTouch();                              // soft ball contact
    void playChime(const Vector3& source, const Vector3& listener,
                   const Vector3& forward);        // positioned sound

    void toggleSound();
    bool isSoundOn() const { return soundOn; }

private:
    bool soundOn, wasTouching;
    float bump; // seconds left of the bump effect

    void play(float frequency, float seconds, float leftGain, float rightGain);
};

#endif // FEEDBACK_H
