Kelethin runs *Champions of Norrath* (PlayStation 2, 2004) as a native program on Mac, Linux and Android. It does not use an emulator.

**You need your own disc of the American version (SLUS-20565) as an `.iso` file.** These files contain no game data.

## Features

**Play**
- One to four players on one screen. A player can join during a game.
- Controllers, keyboard, and [buttons on a touch screen](https://github.com/Laudenlaruto/kelethin/blob/main/docs/controls.md).
- A start screen for the disc image, the settings and your saved games.

**Picture**
- Resolutions up to 4K and the full width of your display.
- More than 60 images each second, if your display can show them. The game speed stays the same.
- Smooth edges, fine shadows and a camera that can stand further away.
- [Your own textures](https://github.com/Laudenlaruto/kelethin/blob/main/docs/textures.md) as PNG files.
- You can turn off each improvement to get the picture of the PlayStation 2.

**More than the original**
- [Balance](https://github.com/Laudenlaruto/kelethin/blob/main/docs/balance.md): select **Improved** to make Stamina, Intelligence and Strength count for more. Spells become stronger with your character, and so does the skeleton of the Shadow Knight. The original balance is the default.
- [Character editor](https://github.com/Laudenlaruto/kelethin/blob/main/docs/character-editor.md): change the level, skills, equipment, magic powers, potions and gems.
- [Warp](https://github.com/Laudenlaruto/kelethin/blob/main/docs/warp.md): go to each place of the five acts.
- [Story](https://github.com/Laudenlaruto/kelethin/blob/main/docs/story.md): check or uncheck the events of the story.
- A performance display with the frame rate and the cause of delays (F3).

## Install

| System | File | First start |
|---|---|---|
| Mac with Apple silicon, macOS 26 or later | `macos-arm64.zip` | Unpack it and open the app. macOS stops it, because it is not signed by a registered developer. Then go to **System Settings > Privacy & Security** and select **Open Anyway**. |
| Linux, x86-64, from 2024 or later (glibc 2.39, for example Ubuntu 24.04 or Debian 13), with a Vulkan driver | `linux-x86_64.AppImage` | `chmod +x` the file, then start it. |
| Android 10 or later, 64-bit ARM, with Vulkan | `android-arm64.apk` | Open the file on the device and allow the installation. |

On the start screen, select **Disc Image** and then your `.iso` file. Then select **Play**.

## Known limits

- No person has completed the game from start to end. A test program completed all 63 story levels. Keep more than one saved game.
- Linux: no person has used it with a real graphics card.
- Android: tested in an emulator only, not on a real device.
- There is no Windows version and no internet game.

If you find an error, [open an issue](https://github.com/Laudenlaruto/kelethin/issues) and add `log.txt` from [the folder of your files](https://github.com/Laudenlaruto/kelethin/blob/main/docs/files.md). Do not add game data.

The owners of *Champions of Norrath* did not make or approve this project.
