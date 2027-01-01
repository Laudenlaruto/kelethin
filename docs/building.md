# Build the program

## Mac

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

## Linux

Refer to [pc/README.md](../pc/README.md).

## Repository contents

| Folder | Contents |
|---|---|
| `src/` | The decompiled game code, and the parts of its C library that the port uses |
| `pc/` | The port: graphics, sound, controls, start screen and tests |
| `docs/` | Instructions for players and builders |
| `config/` | Names, addresses and compiler settings for the build |

Some comments in `src/` refer to files in `tools/` and `docs/`. Those files are in the decompilation project, not in this repository. We did not include the online lobby, the network libraries or the PlayStation 2 system libraries.

- [pc/README.md](../pc/README.md) tells you how the port and its tests operate.
- [pc/ROADMAP.md](../pc/ROADMAP.md) shows the plan.
