# Towards a native build

The game on a PC (first target: macOS on Apple silicon, so 64-bit from the start). The way there is in [ROADMAP.md](ROADMAP.md). What is here:

- `ee/`: a small interpreter of the PS2's processor. It runs single functions of the retail executable, as the reference for our own build of them.
- `engine/`: what replaces the PS2's assembly.
- `platform/`: what stands between the game and this machine: the start of the game's memory, small library functions, the PS2's way of calculating, a report when the program crashes.
  `silent.cpp` stands in for the chips that the port does not have yet: it takes what the game gives them and does nothing (graphics come in stage 3, sound in stage 4).
  `disc.cpp` is the drive: it reads the image of the disc, both layers. All files come through it, so this is where files of a mod will take the place of the disc's.
- `disctest/`: the game's memory manager under load, and every file of the disc read with the game's own functions, compared with a separate reading of the image.
- `leveltest/`: the worlds of all levels, set up here and by the PS2's instructions, compared word by word (a pointer is the same when it points to the same place).
- `objecttest/`: every level loaded as the game does it (`gameLoadWorld`: world, scripts, objects) here and by the PS2's instructions. Every object must have the same class, name,
  place, tags, state of its random numbers; and every creature the same bones in three poses.
- `playtest/`: a new game in a level, played frame by frame here and by the PS2's instructions with the same controller. After every frame every member of every object must be the same, the
  player's record and both generators of random numbers. With `FIGHT=1` the player is put in front of enemies, or there is little combat; the summary counts the hits.
- `reference/`: what these tests share: the start of the game on both sides, and `layout.py`, which lists where the members of all classes lie on the PS2 and here (checked against the
  2,124 offsets in the headers' comments).
- `app/`: the port as a program. `render/`: its renderer, on SDL 3 (`brew install sdl3`), with the vector unit's main programs as native code.
- `graphics/`: a reference renderer: it carries out the PS2's own drawing lists (DMA, VIF1, VU1, GIF, GS) and leaves a picture. Slow and exact; the port's renderer will be another one.
  [FRAME.md](graphics/FRAME.md) says how the game draws a frame, [PROGRAMS.md](graphics/PROGRAMS.md) what its VU1 programs do. `vudis.py` lists those programs.
- `drawtest/`: `picture` plays a level here, in `ee/`, or in both, and shows what is drawn; with both it compares every frame's lists, textures and the last picture. `run.sh` does that
  for all levels. `census` counts the drawing states the game uses; `sheet.py` puts pictures side by side.
- `itemtest/`: items made by the game's code here and by the PS2's own instructions in `ee/`, from the same random numbers; every field must be the same.
- `texttest/`: the texts that the game puts together (`usprintf`): all of the disc's that have a word in them, the skills' at every rank, the memory card's title, compared with the PS2's.
- `mathtest/same.py`: the engine's mathematics, the same results on two machines or after a change.
- `data/`: the game's own data (item tables, resource lists, texts...), read from the player's copy of the executable when the port starts. The project holds only
  the description: `gen.py` (in the decompilation's project, where the PS2 build runs; it is not here) compiles every source file with debug information, takes the type of each variable that no C file defines, and writes its
  name, address and layout into `tables.inc`. `data.cpp` defines those variables, fills them, and turns the 4-byte addresses in them into pointers. `gen.py` also lists what does
  not fit together (`build/pcdata/report.txt`): variables declared with several types, addresses hidden in numbers, words the splitter misreads.

```bash
pc/data/build.sh && build/pc/datatest iso/SLUS_205.65          # reads all data, turns it back into the PS2's form and compares every byte; makes mistakes on purpose too
pc/data/layout.py                                              # does this machine's compiler lay out the classes as tables.inc says?
```

`pc/check.py` compiles all of the game's code for this machine (syntax only, ten seconds) and groups what stops it.

Addresses in 64 bits (`src/ptrint.h`; on the PS2 all of it is `int`, a plain pointer, `<?` and `>?`):

- `ptrint`, `uptrint`: a number that can hold an address. A position in a `VIList` is one, and so are the values of messages and calls that carry a pointer.
- `FILE_POINTER(T)`: a pointer inside a structure that comes from a file or goes into one. It stays four bytes, counted from the start of the game's memory, so the structure keeps its layout.
- `TEXT_ARGUMENT(p)`: the address of a text as an argument of `usprintf`, which takes only floats. Here the float carries a number that stands for the address; a new call with `%s` or `%u` needs it, too.
- `// PC64:` marks a place that compiles but does not work here yet, with the reason. `grep -rn "PC64:" src` is the list.

```bash
pc/link.py itemtest pc/itemtest/main.cpp pc/itemtest/item_game.cpp   # a program with all of the game's code in it; only what changed is compiled
build/pc/itemtest iso/SLUS_205.65 1000 0 show                        # how many items, which run, print some
```

```bash
pc/link.py disctest pc/disctest/main.cpp pc/disctest/disc_game.cpp
pc/disctest/check.py "path/to/the image.iso"                         # a few seconds
```

```bash
pc/link.py leveltest pc/leveltest/main.cpp pc/leveltest/level_game.cpp
pc/leveltest/run.sh "path/to/the image.iso"                          # all worlds against the PS2's instructions; RANDOM_LEVEL=7 for other random levels
```

```bash
pc/link.py objecttest pc/objecttest/*.cpp pc/reference/*.cpp
pc/objecttest/run.sh "path/to/the image.iso" 1234                    # all levels in half a minute; another number, other random levels and monsters
```

```bash
pc/link.py texttest pc/texttest/*.cpp pc/reference/*.cpp
build/pc/texttest "path/to/the image.iso"                            # a few seconds; needs build/pc/program.elf, the disc's SLUS_205.65
```

```bash
pc/reference/layout.py                                               # ten seconds; again when a class changes
pc/link.py playtest pc/playtest/*.cpp pc/reference/*.cpp && pc/unused_virtuals.py
FIGHT=1 pc/playtest/run.sh "path/to/the image.iso" 600 1234          # all levels for 600 frames, under a minute
```

```bash
pc/link.py champions pc/app/main.cpp pc/app/settings.cpp pc/app/canvas.cpp pc/app/letters.cpp pc/render/{programs,gpu}.cpp pc/playtest/play_game.cpp pc/reference/start_game.cpp pc/graphics/{gs,vu1,chain,frame}.cpp
build/pc/champions "path/to/the image.iso"               # keys: WASD walk, Space cross, K square, I triangle, L circle, Return start, Tab select; F11 the whole screen
```

```bash
pc/drawtest/run.sh "path/to/the image.iso" 24           # every level, both sides
build/pc/picture "path/to/the image.iso" kelethin 70 build/pc/frames/kelethin.png        # 70 frames, so that the textures are there. Pictures of the game do not go into the project
c++ -std=c++20 -O2 -I. pc/graphics/gs.cpp pc/graphics/test_gs.cpp -lz -o build/pc/test_gs && build/pc/test_gs          # the same with vu1 and chain
```

On Linux (x86-64) everything is built and run the same way, with clang, the GNU linker and SDL 3; a copy of the tree without git will do. A machine without a graphics card can draw with Mesa's
lavapipe: `SDL_VIDEODRIVER=offscreen VK_ICD_FILENAMES=/usr/share/vulkan/icd.d/lvp_icd.json build/pc/champions ... --hidden`.

For players: the program begins with a screen of its own (`pc/app/settings.cpp`; `canvas.cpp` mixes its pictures, `letters.cpp` reads the typefaces): the image of the disc, the settings, the saved games. It can be switched off; Shift at the start brings it back, and
an image named on the command line goes straight into the game (`--start` shows the screen all the same). F1, or both sticks pressed, or Command and comma on a Mac, opens the settings: resolution, widescreen, pictures a second, shadows, camera and so on, and one line that puts everything back
to how the PS2 had it. Saved games, settings and the folder `textures` lie in `~/Library/Application Support/Champions of Norrath`. `pc/app/bundle.sh` makes a Mac program of it.

The typefaces in `pc/app/fonts`, Libre Caslon Display and Sorts Mill Goudy, are under the SIL Open Font License; they become part of the program when `letters.cpp` is compiled (from the project's folder, with `-I.`),
and their licences have to go with it. The menu's own test needs neither the game nor a window:

```bash
clang++ -std=c++20 -O2 -I. pc/app/test/menu.cpp pc/app/{settings,canvas,letters}.cpp -o build/pc/test_menu && build/pc/test_menu
```

Behind the start screen the game itself shows Kelethin: once it is set up, and before its first logo, `titleLevel()` in `pc/app/main.cpp` keeps all of its memory (`platform/keep.cpp`), has `gameLoop()` load
the level without players, and brings the memory back when somebody wants to play, so the game begins as if nothing had been. While it loads, `hostLoads()` keeps the menu going. The image of another disc starts
the program anew. Without a level (`BG/DATA/kelethin.gob` is not there, or the program ended twice while it was shown: `trying.txt` counts that, delete it for another try) only the night is there. With `--saves` nothing is written to the user's own folder.
For tests: `TITLE_UNTIL=300` plays at that picture, and `--press` and the numbers of the pictures count from the game's first one on; `TITLE_CUT=1` leaves without fading, also in the middle of loading; `STATE=50` prints
random numbers, memory and level every 50 pictures, `LATE=25` every picture that came more than so many milliseconds after the one before, `GAPS=33` every time that the menu did not answer for so many milliseconds, `FLAMES=100` what the night is told; `BARE=1` leaves the menu out; `CHOOSE=file` is the image that is chosen.

Edges are smooth through four measuring points in a pixel (`Gpu::Choice::smoothEdges`); where a texture has holes, it is read at each of them (`draw_each.frag`). Behind the start screen they are not:
the night needs the depths, which SDL cannot make plain again.

Controllers: each keeps its player (`seats` in `pc/app/main.cpp`). One that drops out leaves its seat free, for itself or the next that comes, and the game waits with its message. The keyboard plays with
the first player or, as the settings have it, is a player of its own. Tests pretend to have controllers: `--press "5 plug1, 5 plug2, 900 walkleft2 100, 1200 pull2, 1500 plug2"`.

Own textures: started with `WRITE_TEXTURES=folder`, the program writes every texture that it draws into the folder, named by size and contents (`128x128-0a8ed914d3654587.png`). A picture of the
same name in `textures`, of any size, takes its place. The game's own textures do not go into the project or into anything that is passed on. They are read beside the game, which shows its own until then. `WRITE_OBJECTS=1` leaves out the ground and the walls: those of all levels are 4.8 GB on the disc.
`pc/textures/make.sh` makes larger ones of what was written, with Real-ESRGAN (which everybody has to get for himself), and `pc/textures/mix.cpp` takes only the fine detail of its pictures, so that
colours, shapes and transparency stay the game's. `FLY=400` flies over a whole level, for collecting.

```bash
pc/app/everything.sh "path/to/the image.iso" 1500 7 2    # random buttons in every level: 1500 pictures, random number 7, 2 players. PROGRAM=build/pc-address/champions: with memory checks
build/pc/champions "path/to/the image.iso" --hidden --fast --level kelethin --tour 200 --random 2 --players 4 --saves build/pc/cards/tour        # all levels of the story one after the other
```

`unused_virtuals.py` finds functions of a class that its table does not have, because a header shows them to one file only.

The game's memory: its heap (`gameHeap`) and its pools of objects (`dataBlock`, blocks twice as large as on the PS2, since pointers are) are part of the program, as everything else that the
game's 4-byte pointers have to reach. The tables of `data/` come from the disc's own executable, so the image is all that a player needs.

`link.py` gives every name that nothing provides yet a stand-in that ends the program and says which function was called (`build/pc/NAME.missing` lists them).

Numbers. These have to be as on the PS2, or prices, chances and random levels come out differently, and everything after them:

- the constants: the old compiler cut them off, today's round (`cc.py` puts the original's values in; every program of the port is compiled with it). In the C library's functions of single
  precision that goes for constants without an `f`, too;
- the order of the steps: the old compiler (`-ffast-math`) made `a / 15.0f` a multiplication, put constants together and products of four into pairs. `oldfold.py` has its rules;
  `oldfold_test.py` puts random formulas to the compiler itself;
- the calculations: cut off as well, in single and double precision. `PS2Numbers` in `platform/platform.h` switches the processor to that;
- divisions and square roots of single precision, which the PS2 rounds (as PCSX2 has it): `platform/numbers.cpp`, put in by `cc.py`;
- the C library: the original's own newlib for the math and `qsort`, its `rand`, and numbers in texts untouched by the switch (but `sscanf` cuts them off to single precision) (`platform/library.cpp`). `link.py` has the list.

Rules:

- Code for the PC stands behind `#ifdef FAYDARK_PC` next to the original's. The matching build never defines it and stays byte-identical.
- One rounding per operation, as on the PS2: `-ffp-contract=off` (clang and GCC otherwise fuse a multiplication and an addition on arm64).
- The table of virtual functions lies at the end of an object on the PS2 and at its start here. `(ListHead *)object` therefore is `LINKS(object)` (`src/main/list.h`), which does not compile
  for a type whose first list it cannot name. A structure that shows an object with `char pad[0x..]` needs other numbers here.
- Texts in the program can be written to (`-fwritable-strings`): the game puts the names of tags into small letters where they stand.
- `dtorstub*.cpp` and `typeinfo*.cpp` are for the PS2 build only: they have stand-ins for classes, whose tables of functions the linker might take.
- A class must look the same in every file. Even a copy constructor that does nothing special changes how arm64 returns the class, so on a PC `vimath.h` has none.

The reference follows PCSX2's defaults (results cut off, div and sqrt rounded). The real FPU can differ from that in the last bit.
