# Display Sextet v6.38 manifest

## New vendors

75. GenWinConfigC89 — native window configuration/state
76. GWinVrbs89 — generic window actions and conditions
77. GeneralVideoConfigC89 — render-resolution/output/presentation state
78. GenVidVerbs89 — generic video actions and conditions
79. GameplayScreenSizeC89 — logical camera/scene screen state
80. GmplySS89 — generic gameplay-screen actions and conditions

## New engine bridge

- `src/prlp2d_display_stack89.h`
- `src/prlp2d_display_stack89.c`

## New configuration

- `game/config/GeneralConfig.cfg`
- `game/config/GeneralConfig.reference.cfg`

## New tests/tools

- `tests/test_g2_display_stack89.c`
- `tools/test_display_sextet89.sh`
- `tools/test_display_ddsl89.sh`
- `tools/validate_v638_sanitizers.sh`

## Key integration changes

- room width/height now feed SceneScreenSize
- active render dimensions come from GeneralVideoConfigC89
- camera draw/scene dimensions come from GameplayScreenSizeC89
- Win32 resize updates observed window/output only
- Win32 StretchDIBits uses the video presentation rectangle
- display actions/conditions route through the shared word layer
- DDSL2 official source generation now preserves string action values and compound two-value display verbs
- historical framebuffer remains fixed-capacity; requests above 640x360 are rejected by the engine video provider
