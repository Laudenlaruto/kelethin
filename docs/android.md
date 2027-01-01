# Android

The port runs on Android 10 or later, on a 64-bit ARM device with Vulkan. This version is new: we tested it in Google's emulator only. There, all 58 levels of the comparison draw the same as on the PS2, and a test program completed all 63 story levels.

## Play

1. Copy the image of your own disc (`.iso`, American version) to the device.
2. Install `Champions of Norrath.apk`. Android asks you to allow the installation.
3. Start the app, select **Disc Image**, and select your image. The app remembers it.
4. Select **Play**. Use the [buttons on the screen](controls.md#touch-screen), or connect a controller with Bluetooth or a cable.

The back gesture opens the settings. The app starts with 720 lines and jagged edges, because a phone is slower than a computer. You can change this in the settings.

The saved games, the log and the folder for your own textures are in `Android/data/faydark.champions/files`. Use a cable and a computer to open this folder. When you remove the app, Android asks if you want to keep the data.

## Build

You need a Java development kit and these packages in `build/android`:

| Package | Folder |
|---|---|
| Android NDK r29 | `sdk/ndk/29` |
| Android build tools 36 | `sdk/build-tools/36` |
| Android platform 36 | `sdk/platforms/android-36` |
| `SDL3-devel-3.4.22-android.zip` | `sdl`, with the `.aar` file unpacked in `sdl/aar` |

```bash
port/app/apk.sh
```

The result is `build/Champions of Norrath.apk`. The script makes a key in `build/android/key.jks` and signs the app with it. Keep this key: Android installs an update only if the key is the same.

With `TESTS=1` the app accepts the arguments of `port/app/main.cpp`, with `|` between them:

```bash
adb shell "am start -n faydark.champions/.Kelethin --es args '--level|kelethin'"
```

`ANDROID=1 port/link.py picture …` builds the comparison with the PS2 (see [testing.md](testing.md)) as a program for `adb shell`.
