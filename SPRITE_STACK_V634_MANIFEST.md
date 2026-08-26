# v6.34 Sprite Stack manifest

## Vendored

- `third_party/SpriteAsset89`
- `third_party/SpriteVerbs89`
- `third_party/AssetRoute89`

## Engine bridge

- `src/prlp2d_sprite_stack_services.c`
- `src/prlp2d_sprite_stack_services.h`

## Provider wiring

- AssetRoute89 filesystem: POSIX on Unix, Win32 on Windows.
- SpriteAsset89 image provider: imgcc0 0.6 ZRAGF cutover adapter.
- SpriteAsset89 renderer: intentionally host-provided.
- SpriteVerbs89 lazy image name resolution: AssetRoute89 adapter.
- DDSL2: optional registry adapter compiled, not injected into the didactic MMX script.

## Automatic roots used by PinkRoseLittlePixel2DEngine

- `<game_root>/images`
- `<game_root>/assets/sprites`
- `<game_root>/audio`
- `<game_root>/assets/audio`

Only existing roots are added. Scans are recursive.

## Key semantic examples

- `sprite_play hero:run`
- `image_index 3`
- `image_speed 0.5`
- `sprite_show eileen happy`

Aseprite `frameTags` are imported as clip names.
