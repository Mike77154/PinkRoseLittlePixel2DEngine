# Backend usage guide

## Console tree layout

Console backends now have two entry styles:

- **Canonical sources** under status folders (`public_native/`, `experimental_public/`, `gated/`)
- **Compatibility wrappers** in the old flat filenames

For new integrations, prefer the canonical lists in:

- `grapix/gr-apix/backends/consoles/CONSOLE_BACKEND_SOURCES.mk`
- `rendimental/rendimental/backends/Console/CONSOLE_BACKEND_SOURCES.mk`

## gr-apix console backends

Public API stays the same:

```c
#include "backends/consoles/gr_console_backends.h"
```

Typical setup:

```c
GR_HostedProfileTarget target;
GR_ContextConfig cfg;

gr_hosted_profile_target_init(&target, 320, 240, 0, 0, "psx");
memset(&cfg, 0, sizeof(cfg));
cfg.width = 320;
cfg.height = 240;
cfg.submit = gr_backend_psx();
cfg.user_data = &target;
cfg.get_caps = gr_backend_psx_get_caps;
```

The backend body still renders through the shared hosted software path while preserving the platform capability profile.

## rendimental console backends

Typical setup:

```c
ren_register_window_backend(REN_WIN_BACKEND_DEFAULT,
                            rendimental_ps2_window_vtable());

params.win_backend = REN_WIN_BACKEND_DEFAULT;
params.gfx_backend = REN_GFX_BACKEND_SOFT_FB;
```

The profiled window receives the soft framebuffer through `REN_IID_SOFTFB_ATTACH`, so the backend participates in the regular `ren_begin_frame` / `ren_end_frame` lifecycle.
