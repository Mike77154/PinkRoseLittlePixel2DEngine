# SpriteVerbsMicroBridge89 v0.1.0

A C89/no-heap lazy bridge that lets **SpriteVerbs89** consume multiple agnostic sprite authoring microvendors without teaching DSLs about their formats.

Supported sources:

- StaticSprite89
- ImageSequencer89
- RenList89
- TileCell89 strips
- GMSpritestrip89

The bridge materializes these sources into the host's existing **SpriteAsset89** registry only when a SpriteVerbs89 command first asks for the logical asset.

```text
DSL -> SpriteVerbs89 -> SpriteVerbsMicroBridge89 -> authoring source
                                        |
                                        v
                                  SpriteAsset89
                                        |
                              image/render providers
```

It preserves the previous SpriteVerbs89 lazy provider as a fallback, so AssetRoute89 or another resolver may continue handling ordinary assets.

The bridge also accepts a request-resolution provider. This lets opaque microvendor image requests be resolved by AssetRoute89, a package filesystem, ROM bank, virtual filesystem, etc.
