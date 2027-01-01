// VICameraEffect: Update.

#include "vicameraeffect.h"

void VICameraEffect::Update(float seconds)
{
    if (speed != 0.0f) {
        progress += speed * seconds;
        if (speed > 0.0f) {
            if (progress >= 1.0f) {
                progress = 1.0f;
                speed = 0.0f;
            }
        } else if (progress <= 0.0f) {
            progress = 0.0f;
            speed = 0.0f;
        }
    }
    if (shake && strengthSpeed != 0.0f) {
        strength += strengthSpeed * seconds;
        if (strengthSpeed > 0.0f) {
            if (strength >= strengthTo) {
                strength = strengthTo;
                strengthSpeed = 0.0f;
            }
        } else {
            if (strength <= strengthTo) {
                strength = strengthTo;
                strengthSpeed = 0.0f;
            }
        }
    }
}
