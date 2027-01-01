# What belongs to whom

**CC0 covers only the work done for this project** (see [LICENSE](LICENSE)): the port in `port/`, and whatever in `src/` and `config/` is its contributors' own to give. It does not cover the following.

## The game

*Champions of Norrath*, its code, story, names, pictures, music and trademarks belong to their owners. `src/` is code recreated by studying the published game; rights in the
original stay with them, and nothing here grants any. This project is not made, approved or supported by them.

No data of the game is in this repository. Players need their own disc.

## Work of others in this repository

| What | Where | Terms |
|---|---|---|
| Newlib, with Sun Microsystems' mathematics | `src/lib/newlib-*` | the notices at the top of the files, which have to stay; for finished programs in [LICENSES/newlib.txt](LICENSES/newlib.txt) |
| Parts adapted from [eqoa-decomp](https://github.com/DabDavis/eqoa-decomp) at commit e803a6a | some of `src/engine` | MIT: [LICENSES/eqoa-decomp-MIT.txt](LICENSES/eqoa-decomp-MIT.txt). Its later versions are under the AGPL: nothing may be copied from those |
| The [Champions of Norrath decompilation project](https://github.com/ensapra/champions-of-norrath), a reference for some functions | some of `src/main` and `src/engine` | MIT for its contributors' own work: [LICENSES/champions-of-norrath-decomp-MIT.txt](LICENSES/champions-of-norrath-decomp-MIT.txt). Reconstructed game code is not covered by it |
| Libre Caslon Display | `port/app/fonts` | SIL Open Font License: [LibreCaslonDisplay-OFL.txt](port/app/fonts/LibreCaslonDisplay-OFL.txt) |
| Sorts Mill Goudy | `port/app/fonts` | SIL Open Font License: [SortsMillGoudy-OFL.txt](port/app/fonts/SortsMillGoudy-OFL.txt) |

[SDL 3](https://libsdl.org) (zlib licence) is not in the repository; the finished program brings it along, with its licence.

## For contributors

No code under the GPL or AGPL, no code from Sony's development kit, nothing taken from the disc: no textures, sounds, texts, pictures of the game.
