# PinkRoseLittlePixel2DEngine V5 - Auto-codec assets

V5 replaces the old fixed TGA-only loader with the `imgcc0` umbrella loader compiled directly into the engine.

## Runtime goal

- No codec DLLs.
- No external zlib DLL.
- `zragflib` is compiled as the internal zlib-compatible shim used by compressed image formats.
- Assets are loaded through one GameMaker-like command: `sprite_auto`.

## Script syntax

```ddsl2
sprite_auto = "spr_player_ext assets/sprites/player_ext.png 16 16"
sprite_auto = "spr_zombie_ext assets/sprites/zombie_ext.gif 16 16"
sprite_auto = "spr_wall_ext assets/sprites/wall_ext.bmp 16 16"
```

Aliases accepted by the engine:

```txt
sprite_auto, asset_auto, sprite_asset, sprite_image, sprite_img,
sprite_tga, sprite_png, sprite_apng, sprite_gif, sprite_jpg, sprite_jpeg,
sprite_bmp, sprite_pcx, sprite_qoi, sprite_webp, sprite_dds,
sprite_tif, sprite_tiff, sprite_psd
```

All of them call the same `imgcc0_open_file()` path; the file signature decides the real codec.

## Codec sources compiled into the executable

```txt
BMP, PCX, JPEG, TGA, GIF, PNG/APNG, QOI, DDS, WEBP/animated WEBP,
TIFF, PSD, ZRAGF/zragflib zlib shim
```

## Animated images

Animated formats are decoded into a temporary sprite atlas internally. For example, an animated GIF with four 16x16 frames becomes a 64x16 atlas with `frame_count = 4`.

Frame delays are converted to engine ticks, so GIF/APNG/animated formats can drive `image_speed` instead of using only a fixed value.

## Safety limits

```txt
max sprite assets: 64
max frames per sprite: 64
max decoded image dimension: 2048x2048
texture arena: 16 MiB
```

These limits keep the runner predictable and self-contained while still allowing real asset formats.

## Smoke test used for this package

The default demo loads:

```txt
player_ext.png  -> PNG
zombie_ext.gif  -> GIF animated, packed as 4 frames
wall_ext.bmp    -> BMP
```

Linux/headless smoke command:

```sh
./build_linux_smoke.sh
```

MSYS2/MinGW32 Win32 build command:

```sh
./build_msys2_mingw32.sh
```

or:

```sh
cmd //c build_win32_mingw32.bat
```
