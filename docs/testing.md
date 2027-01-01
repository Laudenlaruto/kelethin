# Tests

Most tests do the same work two times: with the port, and with the original PlayStation 2 code in an interpreter. Then they compare the results. You must have your disc image. In the examples, `IMAGE` is its path.

Do not add game data or images of the game to the repository.

## Usual tests

Run this test after each change. It draws 24 frames of each level and compares all the draw lists:

```bash
pc/drawtest/run.sh IMAGE 24
```

The correct result is `58 of 58 levels draw the same for 24 frames`.

After a change to the game code, also compare each object during play. `1234` sets the random numbers:

```bash
pc/reference/layout.py
```

```bash
pc/link.py playtest pc/playtest/*.cpp pc/reference/*.cpp
```

```bash
FIGHT=1 pc/playtest/run.sh IMAGE 600 1234
```

To find program stops, let a test player push random buttons in all levels. This example shows 1500 frames with random number 7 and two players:

```bash
pc/app/everything.sh IMAGE 1500 7 2
```

## Other tests

Run `leveltest` first. It writes `build/pc/program.elf`, which other tests use.

The world of each level:

```bash
pc/link.py leveltest pc/leveltest/*.cpp && pc/leveltest/run.sh IMAGE
```

All objects of each level after the load:

```bash
pc/link.py objecttest pc/objecttest/*.cpp pc/reference/*.cpp && pc/objecttest/run.sh IMAGE 1234
```

Items from the same random numbers:

```bash
pc/link.py itemtest pc/itemtest/*.cpp && build/pc/itemtest build/pc/program.elf 1000
```

Texts that the game makes:

```bash
pc/link.py texttest pc/texttest/*.cpp pc/reference/*.cpp && build/pc/texttest IMAGE
```

All files on the disc, and the memory manager:

```bash
pc/link.py disctest pc/disctest/*.cpp && pc/disctest/check.py IMAGE
```

## Memory errors

`SANITIZE=address pc/app/build.sh` makes `build/pc-address/champions`, which finds memory errors.

## Run the program without a window

This example shows 1100 frames of one level with two simulated controllers and saves the last frame:

```bash
build/pc/champions IMAGE --hidden --fast --saves build/card --level kelethin --players 2 --frames 1100 --press "5 plug1, 5 plug2, 900 walkleft2 100" --shot build/last.png
```

| Option | Function |
|---|---|
| `--hidden` | Shows no window |
| `--fast` | Does not wait between frames |
| `--saves FOLDER` | Keeps saved games and settings in a different folder. Always use it in tests. |
| `--press "FRAME BUTTON LENGTH, ..."` | Pushes buttons. Add a number from 1 to 4 for a simulated controller. `plug` and `pull` connect and disconnect it. |
| `--random N` | Pushes random buttons |
| `--start` | Shows the start screen |

The start of `pc/app/main.cpp` lists all options.
