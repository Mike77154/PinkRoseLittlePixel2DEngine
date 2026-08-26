# PinkRoseLittlePixel2DEngine v6.34 - Sprite Asset Stack

v6.34 vendors three independent C89 modules:

- SpriteAsset89: provider-driven sprite source/frame/clip/player runtime.
- SpriteVerbs89: semantic verb layer for arbitrary DSLs plus Aseprite JSON import.
- AssetRoute89: RenPy-like automatic image/audio naming and path routing.

The stack is intentionally layered:

DSL -> SpriteVerbs89 -> SpriteAsset89 -> image/render providers
                         ^
                         |
                    AssetRoute89
                         |
                      imgcc0

SpriteAsset89 core has no filesystem, decoder, renderer, DSL or Aseprite dependency.
AssetRoute89 core has no OS dependency; POSIX and Win32 are providers.
SpriteVerbs89 core has no DSL dependency; DDSL2 is an optional adapter.

The engine binds imgcc0 0.6 as the image provider with static caller-owned workspaces.
No render provider is forced by the service: the host can bind any renderer.

Authoring paths included:

1. RenPy-like list/pause source via spriteasset89_renlist89.
2. GameMaker-like grid/subimages via sa89_define_grid and image_index/image_speed verbs.
3. Aseprite sheet JSON via SpriteVerbs89 adapter; frame durations and frameTags become clips.
4. Direct logical names resolved by AssetRoute89.
5. Generic DSL semantic calls through sv89_execute().
6. Optional DDSL2 registry adapter for sprite_show/sprite_play/etc.
