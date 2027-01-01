// The buttons on a touch screen: what fingers hold down, and where everything is drawn. Player 1 has them, beside the keyboard. Nothing of the window or the graphics is in here.
#pragma once
#include "canvas.h"

#include <cstdint>
#include <vector>

namespace app {
struct TouchRoom { int width = 0, height = 0, left = 0, right = 0; bool operator==(const TouchRoom &) const = default; };      // the window in pixels, and how much at its two ends is not free (a camera)
enum class Finger { DOWN, MOVES, UP };
struct TouchSprite { int picture; float x, y, size; };          // x, y: its middle

void touchRoom(const TouchRoom &room);
void touchFinger(uint64_t finger, Finger what, float x, float y);
void touchClear();                          // no finger counts any more, until it is put down again
unsigned touchHeld(float *axes);            // the buttons; axes as in buttonsOf(): right x, y, left x, y
int touchSize();                            // of every picture, for this room; changes with it
std::vector<Canvas> touchPictures();
std::vector<TouchSprite> touchSprites();    // what is where now
}  // namespace app
