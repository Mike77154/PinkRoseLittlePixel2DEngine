# Public-native wave 2 results

## Commands run locally

```sh
sh run_final_backend_suite.sh
sh run_public_native_wave2_suite.sh
```

## Outcome

- final backend suite: **OK**
- wave2 console target suite: **OK**
- wave2 console presenter suite: **OK**

## Logs

- `build/tests/logs/run_final_backend_suite_wave2.log`
- `build/tests/logs/test_wave2_console_targets.log`
- `build/tests/logs/test_wave2_console_presenters.log`

## What was validated here

This environment validated the **hosted/fallback path** and the canonical backend wiring for:

- `public_native/ps1`
- `public_native/ps2`
- `public_native/gamecube`
- `public_native/wii`

That means:

- the new source files compile in the host suite
- the target helpers present correctly through the staged framebuffer path
- the `rendimental` presenter vtables attach to `SOFT_FB`, expose profile names, and present through the normal core flow

## What remains platform-local

The actual cross-build against the console SDKs is still platform-local because this container does not ship with:

- `PSn00bSDK`
- `PS2SDK + gsKit`
- `devkitPro/libogc`

The native code paths are already wired behind these macros:

### gr-apix

- `GR_APIX_CONSOLE_USE_PSN00BSDK`
- `GR_APIX_CONSOLE_USE_PS2SDK`
- `GR_APIX_CONSOLE_USE_LIBOGC`

### rendimental

- `RENDIMENTAL_CONSOLE_USE_PSN00BSDK`
- `RENDIMENTAL_CONSOLE_USE_PS2SDK`
- `RENDIMENTAL_CONSOLE_USE_LIBOGC`
