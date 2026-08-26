# API

The common setup is:

```c
sv89_init(&verbs, &assets);
sv89_set_lazy_asset_provider(&verbs, old_lazy, old_user);
svmb89_init(&bridge, &verbs, &assets);
svmb89_set_request_provider(&bridge, &resolver);
svmb89_install_lazy_bridge(&bridge);
```

After registration, normal SpriteVerbs89 commands work unchanged:

```text
sprite_play hero:run
sprite_frame 3
image_speed 1.25
```

## Registrations

- `svmb89_register_staticsprite`
- `svmb89_register_imagesequence`
- `svmb89_register_renlist_animation`
- `svmb89_register_renlist_all`
- `svmb89_register_tile_strip`
- `svmb89_register_gmstrip`
- `svmb89_register_gmstrip_auto`

## Semantic notes

SpriteAsset89 currently represents image/source rectangle, integer origin/offset, frame timing and loop mode. Microvendor properties that have no SpriteAsset89 equivalent (for example tint and per-frame scale hints) remain in their source microvendor and are not silently reinterpreted.
