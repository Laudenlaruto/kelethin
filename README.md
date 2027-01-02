# Kelethin

Kelethin is a native port of *Champions of Norrath* (PlayStation 2, 2004) for Mac, Linux and Android. It does not use an emulator. One to four players can use one screen.

**This repository does not contain game data.** You must have your own disc of the American version (SLUS-20565) as an `.iso` file.

The game operates on a Mac with Apple silicon. No person has completed it from start to end. [Status](docs/status.md) gives the details.

## Download

The page [Releases](https://github.com/Laudenlaruto/kelethin/releases) has the finished program for Mac, Linux and Android. If there is no release for your system, build the program as shown below.

## Start on a Mac

[Build the program](docs/building.md) lists the necessary tools.

1. Install the tools with [Homebrew](https://brew.sh):

   ```bash
   brew install sdl3 pkgconf
   ```

2. Build the program in the folder of this repository:

   ```bash
   port/app/bundle.sh
   ```

3. Open `build/Champions of Norrath.app`.
4. Select **Disc Image**. Then select your `.iso` file.
5. Select **Play**.

## Start on Linux

You must have a computer with an x86-64 processor and a Vulkan driver. We tested the program on Ubuntu 26.04 only, without a real graphics card.

1. Install the tools:

   ```bash
   sudo apt install clang libsdl3-dev pkg-config python3
   ```

2. Build the program in the folder of this repository:

   ```bash
   port/app/build.sh
   ```

3. Start the program:

   ```bash
   build/port/champions
   ```

4. Select **Disc Image**. Then select your `.iso` file.
5. Select **Play**.

## Documentation

- [Build the program](docs/building.md)
- [Android](docs/android.md)
- [Controls](docs/controls.md)
- [Character editor](docs/character-editor.md): change the level, the skills, the equipment and more
- [Warp](docs/warp.md): go to each place of the story
- [Story](docs/story.md): check or uncheck the events of the story
- [Balance](docs/balance.md): stronger attributes, spells and skeleton, if you want them
- [Co-op](docs/co-op.md)
- [Your files](docs/files.md) and [replacement textures](docs/textures.md)
- [Status and features](docs/status.md)
- [Roadmap](docs/roadmap.md)
- [Releases](docs/releases.md): how to make one
- For developers: [the port](port/README.md), [tests](docs/testing.md), [code rules](docs/code-rules.md)

## License

The work of this project is in the public domain ([CC0](LICENSE)). CC0 does not apply to the game or to the parts that other persons made. Refer to [NOTICE.md](NOTICE.md).

The owners of *Champions of Norrath* did not make or approve this project.
