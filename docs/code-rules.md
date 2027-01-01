# Rules for changes to the code

## General

- Put code for the port in `src/` between `#ifdef FAYDARK_PC` and `#endif`. Keep the original code adjacent to it.
- Do not add code with a GPL license, code from the Sony development kit, or game data.
- Run the [tests](testing.md) after each change.

## Classes

- A class must be the same in all files. Also, a small difference, such as a copy constructor, causes errors on ARM.
- The table of virtual functions is at the start of an object, not at the end. Use `LINKS(object)` from `src/main/list.h`, not `(ListHead *)object`.
- Sizes in members such as `char pad[0x20]` are for 4-byte pointers. Calculate them again for the port.

## Pointers

The game keeps addresses in 4 bytes. The port uses 8 bytes. `src/ptrint.h` contains these types:

| Name | Use |
|---|---|
| `ptrint`, `uptrint` | A number that can contain an address |
| `FILE_POINTER(T)` | A pointer in a structure that comes from a file. It stays 4 bytes long. |
| `TEXT_ARGUMENT(p)` | The address of a text as an argument of `usprintf` |

The comment `// PC64:` shows code that does not work in 64 bits yet.

## Numbers

Small differences in calculations change prices, random levels and fights. Thus, the port calculates as the PlayStation 2 does:

- Results are cut off, not rounded. `PS2Numbers` in `port/platform/platform.h` sets this.
- Division and square root of `float` values are rounded (`port/platform/numbers.cpp`).
- The port uses the original values of constants and the original sequence of the steps (`port/cc.py` and `port/oldfold.py`).
- The compiler must not join a multiplication and an addition (`-ffp-contract=off`).

Always build with `port/link.py`, because it applies these rules.

## Data of the game

`port/data/tables.inc` describes the variables that the port reads from the executable on the disc. Do not change it by hand. If a class or a variable of the original changes, make it again in the decompilation project: `tools/port_tables.py KELETHIN`.
