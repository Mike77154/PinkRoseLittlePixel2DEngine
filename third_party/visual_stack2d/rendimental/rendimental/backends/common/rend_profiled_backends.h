#ifndef REND_PROFILED_BACKENDS_H
#define REND_PROFILED_BACKENDS_H

#include "../../rendimental_backend.h"

#ifdef __cplusplus
extern "C" {
#endif

const Ren_WindowVTable *rendimental_gb_window_vtable(void);
Ren_Result rendimental_register_gb_window_backend(Ren_WindowBackend id);

const Ren_WindowVTable *rendimental_gba_window_vtable(void);
Ren_Result rendimental_register_gba_window_backend(Ren_WindowBackend id);

const Ren_WindowVTable *rendimental_n64_window_vtable(void);
Ren_Result rendimental_register_n64_window_backend(Ren_WindowBackend id);

const Ren_WindowVTable *rendimental_nds_window_vtable(void);
Ren_Result rendimental_register_nds_window_backend(Ren_WindowBackend id);

const Ren_WindowVTable *rendimental_nes_window_vtable(void);
Ren_Result rendimental_register_nes_window_backend(Ren_WindowBackend id);

const Ren_WindowVTable *rendimental_gamecube_window_vtable(void);
Ren_Result rendimental_register_gamecube_window_backend(Ren_WindowBackend id);

const Ren_WindowVTable *rendimental_wii_window_vtable(void);
Ren_Result rendimental_register_wii_window_backend(Ren_WindowBackend id);

const Ren_WindowVTable *rendimental_wii_u_window_vtable(void);
Ren_Result rendimental_register_wii_u_window_backend(Ren_WindowBackend id);

const Ren_WindowVTable *rendimental_dreamcast_window_vtable(void);
Ren_Result rendimental_register_dreamcast_window_backend(Ren_WindowBackend id);

const Ren_WindowVTable *rendimental_megadrive_window_vtable(void);
Ren_Result rendimental_register_megadrive_window_backend(Ren_WindowBackend id);

const Ren_WindowVTable *rendimental_ps1_window_vtable(void);
Ren_Result rendimental_register_ps1_window_backend(Ren_WindowBackend id);

const Ren_WindowVTable *rendimental_ps2_window_vtable(void);
Ren_Result rendimental_register_ps2_window_backend(Ren_WindowBackend id);

const Ren_WindowVTable *rendimental_ps3_window_vtable(void);
Ren_Result rendimental_register_ps3_window_backend(Ren_WindowBackend id);

const Ren_WindowVTable *rendimental_ps4_window_vtable(void);
Ren_Result rendimental_register_ps4_window_backend(Ren_WindowBackend id);

const Ren_WindowVTable *rendimental_ps5_window_vtable(void);
Ren_Result rendimental_register_ps5_window_backend(Ren_WindowBackend id);

const Ren_WindowVTable *rendimental_psp_window_vtable(void);
Ren_Result rendimental_register_psp_window_backend(Ren_WindowBackend id);

const Ren_WindowVTable *rendimental_saturn_window_vtable(void);
Ren_Result rendimental_register_saturn_window_backend(Ren_WindowBackend id);

const Ren_WindowVTable *rendimental_snes_window_vtable(void);
Ren_Result rendimental_register_snes_window_backend(Ren_WindowBackend id);

const Ren_WindowVTable *rendimental_xbox_window_vtable(void);
Ren_Result rendimental_register_xbox_window_backend(Ren_WindowBackend id);

const Ren_WindowVTable *rendimental_xbox360_window_vtable(void);
Ren_Result rendimental_register_xbox360_window_backend(Ren_WindowBackend id);

const Ren_WindowVTable *rendimental_xbox_one_window_vtable(void);
Ren_Result rendimental_register_xbox_one_window_backend(Ren_WindowBackend id);

const Ren_WindowVTable *rendimental_xbox_series_s_window_vtable(void);
Ren_Result rendimental_register_xbox_series_s_window_backend(Ren_WindowBackend id);

const Ren_WindowVTable *rendimental_linux32_window_vtable(void);
Ren_Result rendimental_register_linux32_window_backend(Ren_WindowBackend id);

const Ren_WindowVTable *rendimental_linux64_window_vtable(void);
Ren_Result rendimental_register_linux64_window_backend(Ren_WindowBackend id);

const Ren_WindowVTable *rendimental_macos32_window_vtable(void);
Ren_Result rendimental_register_macos32_window_backend(Ren_WindowBackend id);

const Ren_WindowVTable *rendimental_macos64_window_vtable(void);
Ren_Result rendimental_register_macos64_window_backend(Ren_WindowBackend id);

#ifdef __cplusplus
}
#endif

#endif /* REND_PROFILED_BACKENDS_H */