# v6.35 Sprite Render Manifest

- `src/prlp2d_runner.c`
  - installs `SA89_RenderProvider`
  - binds GFO sprite paths on spawn
  - stores `sprite_asset`/`sprite_player` per entity
  - renders SpriteAsset89 players in the entity render loop
  - releases sprite players on entity deactivation
  - ticks SpriteAsset89 independently of UI readiness
- `src/prlp2d_sprite_stack_services.[ch]`
  - adds `prlp2d_sprite_stack_resolve_asset()`
  - resolves game-root-relative GFO paths and AssetRoute89 logical names
- `third_party/SpriteAsset89` v0.1.1
  - imgcc0 adapter now exposes fixed multi-source handles
  - shared decode workspace is reloaded when a different handle is requested
  - no heap introduced
