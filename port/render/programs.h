// The VU1 programs that take nearly all the time, as code for this machine: meshSkin and refmeshSkin (0x42, 0x44: characters and things), worldMesh and refworldMesh (0x46, 0x48),
// drawWater (0x38), particleList (0x17, 0x18), a row of the map (0x79C),
// bones (0x0C, 0x1E, 0x3A) and shadows (0x2C, 0x2E, 0x30). They leave the same packet in the VU's memory as the
// originals, bit for bit; port/graphics/PROGRAMS.md says what they calculate. All others still run in the interpreter (port/graphics/vu1.cpp).
#pragma once
#include "../graphics/ps2draw.h"

namespace render {

// Lets a program run; true when it was done here (with its kick), false when it is one for the interpreter
bool program(ps2::Vu1 &vu, int start);

// For tests: everything runs twice, and a packet that differs is reported
extern bool check;
extern long done, left, wrong;
}  // namespace render
