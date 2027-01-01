# Roadmap

The goal: *Champions of Norrath* as a native game on most devices, with better graphics and mods, in the way
[Dusklight](https://github.com/TwilitRealm/dusklight) does it for Twilight Princess.

| Stage | What gets done | Finished when |
|---|---|---|
| 1. Foundation | one definition per class, 64-bit cleanup, data tables | all game code compiles for the Mac and the PS2 build is still identical |
| 2. Game without a picture | read the disc image, load levels, run scripts, items, monsters and combat | a level runs on the Mac and gives the PS2's results |
| 3. First picture | window, controller, models, textures, text | you can walk around the first level |
| 4. Playable | effects, lighting, water, menus, sound, music, saves; local co-op (the disc has no films) | the game can be finished from start to end on the Mac |
| 5. Most devices | Windows, Linux and Steam Deck first, then Android and iOS with touch controls | ready-made downloads for each |
| 6. Better than the original | high resolution, widescreen, more than 60 fps, better shadows, texture packs, camera and comfort options | each can be switched off for the original look |
| 7. Mods | replace textures, models and sounds; change items, monsters and skills; then scripts | mods install without rebuilding the game |
| 8. Online | a new system for playing online: the original login (DNAS) cannot be reused | friends can play together online |

## Rules

1. **No game data in the project.** Players bring their own disc.
2. **Playable before better.** Extras too early hide real bugs.
3. **Prepare for mods from stage 3 on:** files are loaded through one layer that something else can replace.
4. **Code for the port stands behind `FAYDARK_PC`** (see [code-rules.md](../docs/code-rules.md)), next to the original's, so that corrections can go back and forth with the decompilation.

## Decisions

- **The game's data comes from the player's executable.** Tables such as the items are not written out as code: the project holds their places and layouts, the port reads the contents
  when it starts (`port/data`).
- **64-bit from the start:** macOS on Apple silicon runs nothing else.
- **SDL3** for windows, input, sound output and graphics: its GPU interface is one renderer for Metal, Vulkan and Direct3D 12. (The plan was WebGPU, as Dusklight does it; SDL's does the same
  without another library.) The renderer itself is our own (`port/render`).
- **A repository of its own,** without what the port does not need (the PS2's libraries, encryption, the online lobby and login) and without any GPL code. Its own work is CC0.

## What is hard

- **Graphics.** The PS2 draws through small programs on its second vector unit (VU1), and the 1,617 model files (`.vif`) are packets for them. They are identified, not decoded.
  About 55 source files talk to the graphics hardware or its DMA directly.
- **Sound.** Part of it ran on the PS2's second processor (`SNDDRV.IRX`) and has to be replaced.
- **Pointers in 32 bits.** About 890 lines keep an address in an `int`, and some data files probably hold such addresses too.

## What helps

- All of the game's own code is readable, and single functions can be checked against the original (`port/ee`).
- The level scripts are Pawn, a language with public documentation: a natural start for script mods.
