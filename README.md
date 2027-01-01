# Kelethin

Kelethin is a native port of *Champions of Norrath* (PlayStation 2, 2004) for Mac and Linux. It does not use an emulator. One to four players can use one screen.

**This repository does not contain game data.** You must have your own disc of the American version (SLUS-20565) as an `.iso` file.

The game operates on a Mac with Apple silicon. No person has completed it from start to end. [Status](docs/status.md) gives the details.

## Start on a Mac

[Build the program](docs/building.md) lists the necessary tools.

1. Install the tools with [Homebrew](https://brew.sh):

   ```bash
   brew install sdl3 pkgconf
   ```

2. Build the program in the folder of this repository:

   ```bash
   pc/app/bundle.sh
   ```

3. Open `build/Champions of Norrath.app`.
4. Select **Disc Image**. Then select your `.iso` file.
5. Select **Play**.

## Documentation

- [Build the program](docs/building.md)
- [Controls](docs/controls.md)
- [Co-op](docs/co-op.md)
- [Your files](docs/files.md): saved games, settings and textures
- [Status and features](docs/status.md)
- [How the port operates](pc/README.md)

## License

The work of this project is in the public domain ([CC0](LICENSE)). CC0 does not apply to the game or to the parts that other persons made. Refer to [NOTICE.md](NOTICE.md).

The owners of *Champions of Norrath* did not make or approve this project.
