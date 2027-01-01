# Replacement textures

The program can use your PNG files as an alternative to the textures of the game.

## Use replacement textures

1. Put the files in the `textures` folder. [Your files](files.md) shows where it is.
2. Set **Textures** to **Sharp** in the settings.

A replacement file must have the name of the original texture, for example `128x128-0a8ed914d3654587.png`. It can have a different size.

## Get the original textures

Start the program with `WRITE_TEXTURES`. It writes each texture that it draws into the folder:

```bash
mkdir -p build/written && WRITE_TEXTURES="$PWD/build/written" build/port/champions
```

Add `WRITE_OBJECTS=1` to write only characters, items and the interface. The textures of the ground and the walls are 4.8 GB on the disc.

## Make larger textures

`port/textures/make.sh` makes textures that are four times larger in each direction. It uses [Real-ESRGAN](https://github.com/xinntao/Real-ESRGAN), which you must download:

```bash
port/textures/make.sh build/written path/to/realesrgan build/sharp
```

The tool keeps the colors, shapes and transparency of the original. It adds only fine detail.

**Do not publish these files.** They contain the art of the game.
