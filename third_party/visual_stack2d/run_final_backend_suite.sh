#!/usr/bin/env sh
set -eu

mkdir -p build/tests/logs

check_wrapper() {
  file="$1"
  needle="$2"
  grep -F "$needle" "$file" > /dev/null
}

sh build_demo.sh > build/tests/logs/demo.log 2>&1

cc -std=c89 -Wall -Wextra -pedantic   -Itests -Igrapix/gr-apix   tests/test_gr_backend_matrix.c   grapix/gr-apix/gr_apix.c   grapix/gr-apix/backends/PC/portable/gr_backend_portable.c   grapix/gr-apix/backends/common/gr_hosted_profile_backend.c   grapix/gr-apix/backends/consoles/public_native/gb/gr_backend_gb.c \
  grapix/gr-apix/backends/consoles/public_native/nes/gr_backend_nes.c \
  grapix/gr-apix/backends/consoles/public_native/snes/gr_backend_snes.c \
  grapix/gr-apix/backends/consoles/public_native/gba/gr_backend_gba.c \
  grapix/gr-apix/backends/consoles/public_native/nds/gr_backend_nds.c \
  grapix/gr-apix/backends/consoles/public_native/megadrive/gr_backend_megadrive.c \
  grapix/gr-apix/backends/consoles/public_native/ps1/gr_backend_psx.c \
  grapix/gr-apix/backends/consoles/public_native/saturn/gr_backend_saturn.c \
  grapix/gr-apix/backends/consoles/public_native/dreamcast/gr_backend_dreamcast.c \
  grapix/gr-apix/backends/consoles/public_native/wii/gr_backend_wii.c \
  grapix/gr-apix/backends/consoles/experimental_public/wii_u/gr_backend_wii_u.c \
  grapix/gr-apix/backends/consoles/public_native/gamecube/gr_backend_gamecube.c \
  grapix/gr-apix/backends/consoles/public_native/ps2/gr_backend_ps2.c \
  grapix/gr-apix/backends/consoles/public_native/psp/gr_backend_psp.c \
  grapix/gr-apix/backends/consoles/public_native/ps3/gr_backend_ps3.c \
  grapix/gr-apix/backends/consoles/experimental_public/ps4/gr_backend_ps4.c \
  grapix/gr-apix/backends/consoles/gated/ps5/gr_backend_ps5.c \
  grapix/gr-apix/backends/consoles/public_native/xbox/gr_backend_xbox.c \
  grapix/gr-apix/backends/consoles/public_native/xbox360/gr_backend_xbox360.c \
  grapix/gr-apix/backends/consoles/gated/xbox_one/gr_backend_xbox_one.c \
  grapix/gr-apix/backends/consoles/gated/xbox_series_s/gr_backend_xbox_series_s.c \
  grapix/gr-apix/backends/consoles/public_native/n64/gr_backend_n64.c   grapix/gr-apix/backends/PC/win32/w32_gr_backend_gdi.c   grapix/gr-apix/backends/PC/win32/w32_gr_backend_gl.c   grapix/gr-apix/backends/PC/win32/w32_gr_backend_dx.c   grapix/gr-apix/backends/PC/win32/w32_gr_backend_vk.c   -lm -o build/tests/test_gr_backend_matrix
./build/tests/test_gr_backend_matrix > build/tests/logs/test_gr_backend_matrix.log 2>&1

cc -std=c89 -Wall -Wextra -pedantic -Igrapix/gr-apix -c grapix/gr-apix/backends/PC/win64/w64_gr_backend_gdi.c -o build/tests/w64_gr_backend_gdi.o
cc -std=c89 -Wall -Wextra -pedantic -Igrapix/gr-apix -c grapix/gr-apix/backends/PC/win64/w64_gr_backend_gl.c -o build/tests/w64_gr_backend_gl.o
cc -std=c89 -Wall -Wextra -pedantic -Igrapix/gr-apix -c grapix/gr-apix/backends/PC/win64/w64_gr_backend_dx.c -o build/tests/w64_gr_backend_dx.o
cc -std=c89 -Wall -Wextra -pedantic -Igrapix/gr-apix -c grapix/gr-apix/backends/PC/win64/w64_gr_backend_vk.c -o build/tests/w64_gr_backend_vk.o

cc -std=c89 -Wall -Wextra -pedantic -DRENDIMENTAL_ENABLE_OPENGL=0   -Itests -Irendimental/rendimental   tests/test_rendimental_backend_matrix.c   rendimental/rendimental/rendimental_core.c   rendimental/rendimental/rendimental_registry.c   rendimental/rendimental/rend_backend_window_dummy.c   rendimental/rendimental/rend_backend_gfx_softfb.c   rendimental/rendimental/backends/common/rend_profiled_window.c   rendimental/rendimental/backends/Console/public_native/gb/rend_backend_gb.c \
  rendimental/rendimental/backends/Console/public_native/nes/rend_backend_nes.c \
  rendimental/rendimental/backends/Console/public_native/snes/rend_backend_snes.c \
  rendimental/rendimental/backends/Console/public_native/gba/rend_backend_gba.c \
  rendimental/rendimental/backends/Console/public_native/nds/rend_backend_nds.c \
  rendimental/rendimental/backends/Console/public_native/megadrive/rend_backend_megadrive.c \
  rendimental/rendimental/backends/Console/public_native/ps1/rend_backend_ps1.c \
  rendimental/rendimental/backends/Console/public_native/saturn/rend_backend_saturn.c \
  rendimental/rendimental/backends/Console/public_native/dreamcast/rend_backend_dreamcast.c \
  rendimental/rendimental/backends/Console/public_native/wii/rend_backend_wii.c \
  rendimental/rendimental/backends/Console/experimental_public/wii_u/rend_backend_wii_u.c \
  rendimental/rendimental/backends/Console/public_native/gamecube/rend_backend_gamecube.c \
  rendimental/rendimental/backends/Console/public_native/ps2/rend_backend_ps2.c \
  rendimental/rendimental/backends/Console/public_native/psp/rend_backend_psp.c \
  rendimental/rendimental/backends/Console/public_native/ps3/rend_backend_ps3.c \
  rendimental/rendimental/backends/Console/experimental_public/ps4/rend_backend_ps4.c \
  rendimental/rendimental/backends/Console/gated/ps5/rend_backend_ps5.c \
  rendimental/rendimental/backends/Console/public_native/xbox/rend_backend_xbox.c \
  rendimental/rendimental/backends/Console/public_native/xbox360/rend_backend_xbox360.c \
  rendimental/rendimental/backends/Console/gated/xbox_one/rend_backend_xbox_one.c \
  rendimental/rendimental/backends/Console/gated/xbox_series_s/rend_backend_xbox_series_s.c \
  rendimental/rendimental/backends/Console/public_native/n64/rend_backend_n64.c   rendimental/rendimental/backends/PC/Linux32/rend_backend_linux32.c   rendimental/rendimental/backends/PC/Linux64/rend_backend_linux64.c   rendimental/rendimental/backends/PC/MacOS32/rend_backend_macos32.c   rendimental/rendimental/backends/PC/MacOS64/rend_backend_macos64.c   -o build/tests/test_rendimental_backend_matrix
./build/tests/test_rendimental_backend_matrix > build/tests/logs/test_rendimental_backend_matrix.log 2>&1

# Compatibility wrapper audit
check_wrapper "grapix/gr-apix/backends/consoles/gr_gb_stub_backend.c" "#include \"public_native/gb/gr_backend_gb.c\""
check_wrapper "rendimental/rendimental/backends/Console/rend_backend_GB.c" "#include \"public_native/gb/rend_backend_gb.c\""
check_wrapper "grapix/gr-apix/backends/consoles/gr_nes_stub_backend.c" "#include \"public_native/nes/gr_backend_nes.c\""
check_wrapper "rendimental/rendimental/backends/Console/rend_backend_NES.c" "#include \"public_native/nes/rend_backend_nes.c\""
check_wrapper "grapix/gr-apix/backends/consoles/gr_snes_backend.c" "#include \"public_native/snes/gr_backend_snes.c\""
check_wrapper "rendimental/rendimental/backends/Console/rend_backend_snes.c" "#include \"public_native/snes/rend_backend_snes.c\""
check_wrapper "grapix/gr-apix/backends/consoles/gr_gba_stub_backend.c" "#include \"public_native/gba/gr_backend_gba.c\""
check_wrapper "rendimental/rendimental/backends/Console/rend_backend_GBA.c" "#include \"public_native/gba/rend_backend_gba.c\""
check_wrapper "grapix/gr-apix/backends/consoles/gr_NDS_stub_backend.c" "#include \"public_native/nds/gr_backend_nds.c\""
check_wrapper "rendimental/rendimental/backends/Console/rend_backend_NDS.c" "#include \"public_native/nds/rend_backend_nds.c\""
check_wrapper "grapix/gr-apix/backends/consoles/gr_megadrive_stub_backend.c" "#include \"public_native/megadrive/gr_backend_megadrive.c\""
check_wrapper "rendimental/rendimental/backends/Console/rend_backend_megadrive.c" "#include \"public_native/megadrive/rend_backend_megadrive.c\""
check_wrapper "grapix/gr-apix/backends/consoles/gr_psx_backend.c" "#include \"public_native/ps1/gr_backend_psx.c\""
check_wrapper "rendimental/rendimental/backends/Console/rend_backend_ps1.c" "#include \"public_native/ps1/rend_backend_ps1.c\""
check_wrapper "grapix/gr-apix/backends/consoles/gr_saturn_stub_backend.c" "#include \"public_native/saturn/gr_backend_saturn.c\""
check_wrapper "rendimental/rendimental/backends/Console/rend_backend_saturn.c" "#include \"public_native/saturn/rend_backend_saturn.c\""
check_wrapper "grapix/gr-apix/backends/consoles/gr_dreamcast_backend.c" "#include \"public_native/dreamcast/gr_backend_dreamcast.c\""
check_wrapper "rendimental/rendimental/backends/Console/rend_backend_dreamcast.c" "#include \"public_native/dreamcast/rend_backend_dreamcast.c\""
check_wrapper "grapix/gr-apix/backends/consoles/gr_nintendo_wii.c" "#include \"public_native/wii/gr_backend_wii.c\""
check_wrapper "rendimental/rendimental/backends/Console/rend_backend_Wii.c" "#include \"public_native/wii/rend_backend_wii.c\""
check_wrapper "grapix/gr-apix/backends/consoles/gr_nWii_U.c" "#include \"experimental_public/wii_u/gr_backend_wii_u.c\""
check_wrapper "rendimental/rendimental/backends/Console/rend_backend_Wii_U.c" "#include \"experimental_public/wii_u/rend_backend_wii_u.c\""
check_wrapper "grapix/gr-apix/backends/consoles/gr_ngamecube_stub_backend.c" "#include \"public_native/gamecube/gr_backend_gamecube.c\""
check_wrapper "rendimental/rendimental/backends/Console/rend_backend_NGameCube.c" "#include \"public_native/gamecube/rend_backend_gamecube.c\""
check_wrapper "grapix/gr-apix/backends/consoles/gr_ps2_stub_backend.c" "#include \"public_native/ps2/gr_backend_ps2.c\""
check_wrapper "rendimental/rendimental/backends/Console/rend_backend_ps2.c" "#include \"public_native/ps2/rend_backend_ps2.c\""
check_wrapper "grapix/gr-apix/backends/consoles/gr_psp_stub_backend.c" "#include \"public_native/psp/gr_backend_psp.c\""
check_wrapper "rendimental/rendimental/backends/Console/rend_backend_psp.c" "#include \"public_native/psp/rend_backend_psp.c\""
check_wrapper "grapix/gr-apix/backends/consoles/gr_ps3_stub_backend.c" "#include \"public_native/ps3/gr_backend_ps3.c\""
check_wrapper "rendimental/rendimental/backends/Console/rend_backend_ps3.c" "#include \"public_native/ps3/rend_backend_ps3.c\""
check_wrapper "grapix/gr-apix/backends/consoles/gr_ps4_stub_backend.c" "#include \"experimental_public/ps4/gr_backend_ps4.c\""
check_wrapper "rendimental/rendimental/backends/Console/rend_backend_ps4.c" "#include \"experimental_public/ps4/rend_backend_ps4.c\""
check_wrapper "grapix/gr-apix/backends/consoles/gr_ps5_backend.c" "#include \"gated/ps5/gr_backend_ps5.c\""
check_wrapper "rendimental/rendimental/backends/Console/rend_backend_ps5.c" "#include \"gated/ps5/rend_backend_ps5.c\""
check_wrapper "grapix/gr-apix/backends/consoles/gr_xbox_stub_backend.c" "#include \"public_native/xbox/gr_backend_xbox.c\""
check_wrapper "rendimental/rendimental/backends/Console/rend_backend_xbox.c" "#include \"public_native/xbox/rend_backend_xbox.c\""
check_wrapper "grapix/gr-apix/backends/consoles/gr_xbox_360_stub_backend.c" "#include \"public_native/xbox360/gr_backend_xbox360.c\""
check_wrapper "rendimental/rendimental/backends/Console/rend_backend_xbox360.c" "#include \"public_native/xbox360/rend_backend_xbox360.c\""
check_wrapper "grapix/gr-apix/backends/consoles/gr_xbox_one_backend.c" "#include \"gated/xbox_one/gr_backend_xbox_one.c\""
check_wrapper "rendimental/rendimental/backends/Console/rend_backend_xbox_one.c" "#include \"gated/xbox_one/rend_backend_xbox_one.c\""
check_wrapper "grapix/gr-apix/backends/consoles/gr_xbox_series_S.c" "#include \"gated/xbox_series_s/gr_backend_xbox_series_s.c\""
check_wrapper "rendimental/rendimental/backends/Console/rend_backend_xbox_series_S.c" "#include \"gated/xbox_series_s/rend_backend_xbox_series_s.c\""
check_wrapper "grapix/gr-apix/backends/consoles/gr_N64_backend.c" "#include \"public_native/n64/gr_backend_n64.c\""
check_wrapper "rendimental/rendimental/backends/Console/rend_backend_N64.c" "#include \"public_native/n64/rend_backend_n64.c\""

echo 'wrapper taxonomy audit ok' > build/tests/logs/test_backend_taxonomy.log

mkdir -p build/tests/wrapper_objs/gr build/tests/wrapper_objs/ren
for src in grapix/gr-apix/backends/consoles/gr_gb_stub_backend.c grapix/gr-apix/backends/consoles/gr_nes_stub_backend.c grapix/gr-apix/backends/consoles/gr_snes_backend.c grapix/gr-apix/backends/consoles/gr_gba_stub_backend.c grapix/gr-apix/backends/consoles/gr_NDS_stub_backend.c grapix/gr-apix/backends/consoles/gr_megadrive_stub_backend.c grapix/gr-apix/backends/consoles/gr_psx_backend.c grapix/gr-apix/backends/consoles/gr_saturn_stub_backend.c grapix/gr-apix/backends/consoles/gr_dreamcast_backend.c grapix/gr-apix/backends/consoles/gr_nintendo_wii.c grapix/gr-apix/backends/consoles/gr_nWii_U.c grapix/gr-apix/backends/consoles/gr_ngamecube_stub_backend.c grapix/gr-apix/backends/consoles/gr_ps2_stub_backend.c grapix/gr-apix/backends/consoles/gr_psp_stub_backend.c grapix/gr-apix/backends/consoles/gr_ps3_stub_backend.c grapix/gr-apix/backends/consoles/gr_ps4_stub_backend.c grapix/gr-apix/backends/consoles/gr_ps5_backend.c grapix/gr-apix/backends/consoles/gr_xbox_stub_backend.c grapix/gr-apix/backends/consoles/gr_xbox_360_stub_backend.c grapix/gr-apix/backends/consoles/gr_xbox_one_backend.c grapix/gr-apix/backends/consoles/gr_xbox_series_S.c grapix/gr-apix/backends/consoles/gr_N64_backend.c; do
  obj="build/tests/wrapper_objs/gr/$(basename "$src" .c).o"
  cc -std=c89 -Wall -Wextra -pedantic -Igrapix/gr-apix -c "$src" -o "$obj"
done
for src in rendimental/rendimental/backends/Console/rend_backend_GB.c rendimental/rendimental/backends/Console/rend_backend_NES.c rendimental/rendimental/backends/Console/rend_backend_snes.c rendimental/rendimental/backends/Console/rend_backend_GBA.c rendimental/rendimental/backends/Console/rend_backend_NDS.c rendimental/rendimental/backends/Console/rend_backend_megadrive.c rendimental/rendimental/backends/Console/rend_backend_ps1.c rendimental/rendimental/backends/Console/rend_backend_saturn.c rendimental/rendimental/backends/Console/rend_backend_dreamcast.c rendimental/rendimental/backends/Console/rend_backend_Wii.c rendimental/rendimental/backends/Console/rend_backend_Wii_U.c rendimental/rendimental/backends/Console/rend_backend_NGameCube.c rendimental/rendimental/backends/Console/rend_backend_ps2.c rendimental/rendimental/backends/Console/rend_backend_psp.c rendimental/rendimental/backends/Console/rend_backend_ps3.c rendimental/rendimental/backends/Console/rend_backend_ps4.c rendimental/rendimental/backends/Console/rend_backend_ps5.c rendimental/rendimental/backends/Console/rend_backend_xbox.c rendimental/rendimental/backends/Console/rend_backend_xbox360.c rendimental/rendimental/backends/Console/rend_backend_xbox_one.c rendimental/rendimental/backends/Console/rend_backend_xbox_series_S.c rendimental/rendimental/backends/Console/rend_backend_N64.c; do
  obj="build/tests/wrapper_objs/ren/$(basename "$src" .c).o"
  cc -std=c89 -Wall -Wextra -pedantic -DRENDIMENTAL_ENABLE_OPENGL=0 -Irendimental/rendimental -c "$src" -o "$obj"
done

printf 'final backend suite ok\n'
