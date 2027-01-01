# Kelethin

*Champions of Norrath* (PlayStation 2, 2004) as a native program: no emulator, the game's own code compiled for today's computers.

**You need your own disc**, as an image (`.iso`) of the American version, SLUS-20565. Nothing of the game is in here.

What it does so far, on a Mac with Apple silicon:

- the whole game runs: every level, menus, sound and music, saved games
- sharp at any resolution, with smooth edges, in widescreen, with up to 120 pictures a second
- a start screen for the disc image and the settings; each improvement can be switched off for the original look
- two to four players at one screen, each with a controller, or one of them at the keyboard; they can join in the middle of a game
- own textures in place of the game's

Not done yet: nobody has played it from start to end; Linux builds and runs, but without having been tried on a real graphics card; Windows is next; playing online is not possible.
The plan is in [pc/ROADMAP.md](pc/ROADMAP.md).

## Build it on a Mac

Needs Apple's command line tools, Python 3 and SDL 3:

```bash
brew install sdl3
```

```bash
pc/app/bundle.sh
```

Then open `build/Champions of Norrath.app` and choose the image of your disc. The first build takes about two minutes, later ones only what changed.

## Keys

| | |
|---|---|
| walk | W A S D |
| cross, square, triangle, circle | Space, K, I, L |
| start, select | Return, Tab |
| settings | Command and comma, F1, or both sticks pressed |
| whole screen | Command and F, or F11 |

## What is where

- `src/`: the game's code, recreated by decompiling it, and the parts of its C library that it needs. Comments in it about matching, `tools/` and `docs/` speak of that project, which builds
  the PS2 version again, byte for byte. Left out: the online lobby, the network libraries, the PS2's own libraries.
- `pc/`: the port. [pc/README.md](pc/README.md) explains its parts, tests and rules.
- `config/`: names, addresses and compiler settings that the build reads.

## Licence

The project's own work is in the public domain ([CC0](LICENSE)). The game is not, and some parts are other people's: [NOTICE.md](NOTICE.md).
