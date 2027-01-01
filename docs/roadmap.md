# Roadmap

The goal is *Champions of Norrath* as a native game on most devices, with better graphics and mods.

| Stage | Status | Remaining work |
|---|---|---|
| 1. Foundation: all game code compiles for 64 bits | Done | |
| 2. Game without images: levels, scripts, items and combat | Done | |
| 3. First images: window, controller, models and textures | Done | |
| 4. Playable: sound, menus, saved games and co-op | Almost done | A person must complete the game from start to end. |
| 5. Most devices | In progress | Linux: test on a real graphics card and a Steam Deck, and make a package. Android: buttons on the screen, and test on a real device. Then Windows and iOS. |
| 6. Better than the original: resolution, widescreen, frame rate, edges and textures | Almost done on the Mac | Sharper textures for the ground and the walls. |
| 7. Mods | Started | Replacement textures operate. Then models, sounds, items, monsters and scripts. |
| 8. Internet game | Not started | A new system, because the original login cannot be used. |

## Rules

- Do not add game data. Players use their own disc.
- Make the game playable before you make it better.
- Each improvement can be turned off to get the original appearance.
- Load files through one layer (`port/platform/disc.cpp`), so that mods can replace them.
