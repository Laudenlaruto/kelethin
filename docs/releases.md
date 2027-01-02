# Releases

GitHub builds the program for Mac, Linux and Android when a version tag arrives. It also runs the tests that do not use the game. It does not build for usual commits. The file is [release.yml](../.github/workflows/release.yml).

## Before the first release: the Android key

Android installs an update only if it has the same signature as the installed app. Thus, GitHub needs your key as the secret `ANDROID_KEY`. Do this one time:

```bash
base64 -i build/android/key.jks | gh secret set ANDROID_KEY
```

`port/app/apk.sh` makes this key when it runs the first time. Keep a copy of the file in a safe place. Do not put it in the repository.

## Make a release

1. Push a tag with the version number:

   ```bash
   git tag v0.1.0 && git push origin v0.1.0
   ```

2. Wait for the workflow **Release** on the page **Actions**. It makes a draft release with these files:

   - `Kelethin-v0.1.0-macos-arm64.zip`
   - `Kelethin-v0.1.0-linux-x86_64.AppImage`
   - `Kelethin-v0.1.0-android-arm64.apk`
   - `SHA256SUMS.txt`

   The text comes from [release.md](../.github/release.md). Update its features and limits before you push the tag.

3. Open the draft on the page **Releases**, try the files, change the text, and select **Publish release**.

You can also make the release on the page **Releases** with a new tag. Then the workflow adds the files to that release.

The version number must increase each time. Android does not install an older version on top of a newer one.

## Build the same files yourself

| File | Command |
|---|---|
| Mac app | `port/app/bundle.sh` |
| AppImage | `APPIMAGETOOL=… RUNTIME=… port/app/appimage.sh` |
| Android app | `port/app/apk.sh` ([Android](android.md)) |

`VERSION=1.2.3` in front of the first and the last command sets the version number. `release.yml` shows where to get the two files for the AppImage. If SDL is not from a package of Debian or Ubuntu, set `SDL_LICENCE` to its licence file, too.
