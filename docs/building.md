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
   port/app/bundle.sh
   ```

   The first build takes approximately two minutes on an M2 Pro.

3. Open `build/Champions of Norrath.app`.
4. Select **Disc Image**. Then select your `.iso` file.
5. Select **Play**.

## Linux

You must have:

- A computer with an x86-64 processor.
- A Vulkan driver for your graphics card.
- Clang, SDL 3, `pkg-config` and Python 3.

We tested the program on Ubuntu 26.04 only. The test computer did not have a real graphics card.

1. Install the tools:

   ```bash
   sudo apt install clang libsdl3-dev pkg-config python3
   ```

   Other distributions can have different package names.

2. Go to the folder of this repository. Then build the program:

   ```bash
   port/app/build.sh
   ```

3. Start the program:

   ```bash
   build/port/champions
   ```

4. Select **Disc Image**. Then select your `.iso` file.
5. Select **Play**.

If the file window does not open, give the disc image on the command line. The game then starts without the start screen:

```bash
build/port/champions "/path/to/your game.iso"
```

## Repository contents

| Folder | Contents |
|---|---|
| `src/` | The decompiled game code, and the parts of its C library that the port uses |
| `port/` | The port: graphics, sound, controls, start screen and tests |
| `docs/` | Instructions for players and builders |
| `config/` | Names, addresses and compiler settings for the build |

Some comments in `src/` refer to files in `tools/` and `docs/`. Those files are in the decompilation project, not in this repository. We did not include the online lobby, the login, the encryption, the network libraries or the PlayStation 2 system libraries.

Refer to [port/README.md](../port/README.md) for the parts of the port.
