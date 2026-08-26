# rendimental console backends

Canonical console sources are organized by support status:

- `public_native/`: public SDK + reasonable native presenter/backend path today
- `experimental_public/`: public SDK/toolchain exists, but docs or SDK maturity still explicitly incomplete
- `gated/`: console path still depends on NDA/private graphics access, or only payload-style bring-up exists

Flat source files in this directory are now **compatibility wrappers** that include the canonical source from the taxonomy tree. Existing build scripts can keep using them, but new integration should prefer the canonical source lists in `CONSOLE_BACKEND_SOURCES.mk`.

Use `rend_profiled_backends.h` for declarations; source classification only affects file layout, not the public API.
