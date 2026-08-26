# API Telecom (C89) 📞💾

A tiny, **agnostic** command registry + reflection + dispatch bridge.

- ✅ No parsing (your DSL/console does that)
- ✅ No IO/logging (hooks let *you* observe)
- ✅ No dependency on external libraries
- ✅ C89-friendly, no dynamic allocation required
- ✅ Designed for "bind layers" (wrappers) to expose APIs as string commands

## Files

- `api_telecom.h/.c` — core registry/reflection/invoke
- `api_telecom_bind.h` — helper macros to reduce bind boilerplate
- `demo/` — example showing how a wrapper module registers commands

## Core idea

Bind modules expose commands by creating `api_tc_entry` objects:

- command name (string)
- signature metadata (params + types)
- a wrapper function `api_tc_callable`
- optional `user_data` closure pointer

Your DSL parses text into:

- `command` string
- `api_tc_value args[]`

Then calls:

```c
api_tc_invoke(&telecom, command, args, argc, out_ret_or_null);
```

## Build demo

```sh
cd demo
make
./demo
```
