# Kelethin

Kelethin is a native port of *Champions of Norrath* (PlayStation 2, 2004). It does not use an emulator. The game code comes from a decompilation and is compiled for your computer.

**This repository does not contain game data.** You must have your own disc of the American version (SLUS-20565) as an `.iso` file. The program does not accept other versions.

## Status

| Item | Status |
|---|---|
| Mac with Apple silicon | The game operates, with sound, saved games and co-op (one to four players on one screen). |
| Linux (x86-64) | The program compiles and passes the tests. No person has used it with a real graphics card. |
| Windows | Not started. |
| Internet game | Not available. The original servers are closed. |

A test program completed all 63 story levels in one session. No person has completed the game from start to end. Thus, there can be errors that the tests did not find.

## Features

- You can use the resolution and the full width of your display.
- The program can show more than 60 images each second. The game speed does not change.
- A player can join during a game.
- The start screen lets you select the disc image, the settings and the saved games.
- You can replace game textures with your own PNG files.
- You can turn off each image improvement to get the original appearance.

## Build the program on a Mac

You must have:

- A Mac with Apple silicon. We built and tested the program on macOS 27.2 only.
- The Apple command line tools.
- Python 3.
- [Homebrew](https://brew.sh).

1. Install SDL 3 and `pkg-config`:

   ```bash
   brew install sdl3 pkgconf
   ```

2. Go to the folder of this repository. Then build the program:

   ```bash
   pc/app/bundle.sh
   ```

   The first build takes approximately two minutes on an M2 Pro.

3. Open `build/Champions of Norrath.app`.
4. Select **Disc Image**. Then select your `.iso` file.
5. Select **Play**.

For Linux, refer to [pc/README.md](pc/README.md).

## Controls

Connect a controller before or during the game. Each controller keeps its player. If a controller disconnects, the game stops until you connect it again.

You can also use the keyboard:

| PlayStation 2 control | Key |
|---|---|
| Left stick | W, A, S, D |
| Right stick | T, F, G, H |
| Direction buttons | Arrow keys |
| Cross | Space or J |
| Circle | L or Esc |
| Square | K |
| Triangle | I |
| L1, R1 | Q, E |
| L2, R2 | 1, 3 |
| L3, R3 | Z, C |
| Start | Return |
| Select | Tab |

These keys control the program:

| Function | Mac | Linux |
|---|---|---|
| Open the settings | Command + comma, or F1 | F1 |
| Change between window and full screen | Command + F, or F11 | F11 |

To open the settings with a controller, push the two sticks at the same time.

## Co-op

Connect one controller for each player. Then select the number of players when you start a new game.

To add a player during a game:

1. Connect the controller.
2. Push Start.
3. Select **Add/Remove Players**.

Two persons can also play with one controller and the keyboard. To do this, set **Keyboard** to **A player of its own** in the settings.

## Your files

On a Mac, the program keeps your files in `~/Library/Application Support/Champions of Norrath`:

| File or folder | Contents |
|---|---|
| `memory card` | Your saved games |
| `settings.txt` | Your settings |
| `textures` | Your replacement textures |
| `log.txt` | Messages from the last session |

If you report an error, include `log.txt`. Do not include game data.

## Repository contents

| Folder | Contents |
|---|---|
| `src/` | The decompiled game code, and the parts of its C library that the port uses |
| `pc/` | The port: graphics, sound, controls, start screen and tests |
| `config/` | Names, addresses and compiler settings for the build |

Some comments in `src/` refer to `tools/` and `docs/`. Those folders are in the decompilation project, not in this repository. We did not include the online lobby, the network libraries or the PlayStation 2 system libraries.

- [pc/README.md](pc/README.md) tells you how the port and its tests operate.
- [pc/ROADMAP.md](pc/ROADMAP.md) shows the plan.

## License

The work of this project is in the public domain ([CC0](LICENSE)). CC0 does not apply to the game or to the parts that other persons made. [NOTICE.md](NOTICE.md) gives the details.

The owners of *Champions of Norrath* did not make or approve this project.
