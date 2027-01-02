# Tests

Most tests do the same work two times: with the port, and with the original PlayStation 2 code in an interpreter. Then they compare the results. You must have your disc image. In the examples, `IMAGE` is its path.

Do not add game data or images of the game to the repository.

GitHub runs the tests that do not use the game only for a [release](releases.md). Thus, run the tests yourself before you push.

## Usual tests

Run this test after each change. It draws 24 frames of each level and compares all the draw lists:

```bash
port/drawtest/run.sh IMAGE 24
```

The correct result is `58 of 58 levels draw the same for 24 frames`.

After a change to the game code, also compare each object during play. `1234` sets the random numbers:

```bash
port/reference/layout.py
```

```bash
port/link.py playtest port/playtest/*.cpp port/reference/*.cpp
```

```bash
FIGHT=1 port/playtest/run.sh IMAGE 600 1234
```

To find program stops, let a test player push random buttons in all levels. This example shows 1500 frames with random number 7 and two players:

```bash
port/app/everything.sh IMAGE 1500 7 2
```

After a change to the setting [Balance](balance.md) or to a spell, test health, mana and all spells. With `duels` at the end, the test also shows fights of the skeleton:

```bash
port/balancetest/run.sh IMAGE
```

## Other tests

Run `leveltest` first. It writes `build/port/program.elf`, which other tests use.

The world of each level:

```bash
port/link.py leveltest port/leveltest/*.cpp && port/leveltest/run.sh IMAGE
```

All objects of each level after the load:

```bash
port/link.py objecttest port/objecttest/*.cpp port/reference/*.cpp && port/objecttest/run.sh IMAGE 1234
```

Items from the same random numbers:

```bash
port/link.py itemtest port/itemtest/*.cpp && build/port/itemtest build/port/program.elf 1000
```

Texts that the game makes:

```bash
port/link.py texttest port/texttest/*.cpp port/reference/*.cpp && build/port/texttest IMAGE
```

All files on the disc, and the memory manager:

```bash
port/link.py disctest port/disctest/*.cpp && port/disctest/check.py IMAGE
```

The engine math, compared with the original code. `FAYDARK` is the folder of the decompilation project after a build:

```bash
port/mathtest/build.sh FAYDARK && build/port/mathtest-newlib build/port/program.elf 1000 ps2
```

Saved games when the disk is full (this test does not use the game):

```bash
clang++ -std=c++20 -I. port/platform/test/card_test.cpp port/platform/whole.cpp -o build/card_test && build/card_test
```

The [buttons on a touch screen](controls.md#touch-screen), without a screen: the command is in the first line of `port/app/test/touch.cpp`. The menu: `port/app/test/menu.cpp`.

## Memory errors

`SANITIZE=address port/app/build.sh` makes `build/port-address/champions`, which finds memory errors.

## Run the program without a window

This example shows 1100 frames of one level with two simulated controllers and saves the last frame:

```bash
build/port/champions IMAGE --hidden --fast --saves build/card --level kelethin --players 2 --frames 1100 --press "5 plug1, 5 plug2, 900 walkleft2 100" --shot build/last.png
```

| Option | Function |
|---|---|
| `--hidden` | Shows no window |
| `--fast` | Does not wait between frames |
| `--saves FOLDER` | Keeps saved games and settings in a different folder. Always use it in tests. |
| `--press "FRAME BUTTON LENGTH, ..."` | Pushes buttons. Add a number from 1 to 4 for a simulated controller. `plug` and `pull` connect and disconnect it. |
| `--random N` | Pushes random buttons |
| `--start` | Shows the start screen |

The start of `port/app/main.cpp` lists all options.
