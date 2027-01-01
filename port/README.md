# The port

This folder contains all the code that lets the game operate on a computer. The game code is in `src/`.

| Folder | Contents |
|---|---|
| `app/` | The program: window and start screen (`main.cpp`), controllers (`pads.cpp`), settings, and options for tests (`testing.cpp`) |
| `render/` | The renderer, which uses SDL 3 (Metal or Vulkan) |
| `platform/` | Disc image, sound, saved games, memory and the number rules of the PlayStation 2 |
| `engine/` | Replacements for the assembly code of the game |
| `data/` | Loads the tables of the game from the executable on your disc |
| `graphics/` | Reads the draw lists of the game. It is also a slow, exact reference renderer. |
| `textures/` | Tools to make replacement textures |
| `ee/`, `reference/` | An interpreter for the PlayStation 2 processor, which the tests compare with |
| `*test/` | Tests |

`link.py` builds a program with all the game code. It compiles only the files that changed. `cc.py` is its compiler step: it changes calculations to the rules of the PlayStation 2.

## Documents

- [Build the program](../docs/building.md)
- [Tests](../docs/testing.md)
- [Rules for changes to the code](../docs/code-rules.md)
- [Replacement textures](../docs/textures.md)
- [How the game draws an image](graphics/FRAME.md) and [its VU1 programs](graphics/PROGRAMS.md)
- [Roadmap](../docs/roadmap.md)
