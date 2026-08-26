# PinkRoseLittlePixel2DEngine v6.44 — Audio + Text Stack

v6.44 vendors and integrates the uploaded **GoldieAudio89 v0.3.0 True Matryoshka** runtime and **Monika FontCore** package as engine services rather than runner-local features.

## Audio

`PRLP2DAudioStack89` owns a fixed-memory Goldie runtime and creates this recursive console tree at boot:

```text
MASTER
├─ Dialogue
├─ SFX
├─ Weapons
├─ UI
├─ Ambience
│  ├─ Air
│  ├─ Biofauna
│  └─ Crowd
└─ Music
   ├─ Rhythm
   │  └─ Drums
   ├─ Bass
   └─ Harmony
```

Audio requests are resolved through `AssetRoute89` and cached into a static PCM pool. WAV is available cross-platform through Goldie. Goldie's Win32 MP3 ACM path is included in the Win32 source list.

Initial word/DDSL actions:

```text
audio_play <asset> [bus]
sound <asset> [bus]
music <asset>
weapon_sound <asset>
ui_sound <asset>
dialogue_audio <asset>
ambient_sound <asset>
audio_bus_gain <bus> <percent>
audio_bus_mute <bus> <0|1>
audio_pause
audio_resume
audio_stop_all
```

## Text

`PRLP2DTextStack89` owns the uploaded Monika FontCore facade and fixed caller-owned font/scratch/atlas buffers. It replaces the runner-local 5x7 drawing path for both the UI draw API and the existing TextOverlay backend.

No font binary is bundled by this integration. With `[Text] Font=` blank, the service uses the built-in 5x7 fallback. If a caller supplies a supported font file path, Monika FontCore loads it into caller-owned memory; TTF/glyf fonts can use the real-time atlas raster path.

Text also registers a high-priority `DroVerb89.show` provider:

```text
show text HELLO_WORLD
show text:portrait HELLO_WORLD
```

`text HELLO_WORLD` and `hide_text` are available as direct word actions as well.

## Configuration

`game/config/GeneralConfig.cfg` now has independent `[Audio]` and `[Text]` sections. Audio bus gains are percentages. Text configuration controls optional font path, pixel size, sampling and fallback.

## Validation

- Goldie upstream null/WAV/Matryoshka tests: PASS.
- full engine clean build and 240-frame smoke: PASS.
- 1000-frame engine run: PASS with gameplay parity.
- `--audio-audit`: resolves/decodes `ui_beep.wav`, plays it on UI, services the recursive tree and verifies Goldie graph renders.
- `--text-audit`: draws direct text + `DroVerb89 show text`, writes a framebuffer preview and verifies counters.
- temporary DDSL integration probe (`ui_sound` + `show text`) produced one audio play and one text show; `actor_motion.ddsl2` was restored to its original SHA-256.
- focused AddressSanitizer + UndefinedBehaviorSanitizer harness for both new services: PASS.

The baseline Nakama package's pre-existing missing `nkd_build.h` behavior remains unchanged; the build script continues to skip only that broken vendor path instead of deleting it.
