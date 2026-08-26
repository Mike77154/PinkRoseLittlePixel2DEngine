# PinkRoseLittlePixel2DEngine V5 Win32 static imgcc0 fix

This package fixes the MinGW32 link failure where BMP/PCX symbols were emitted as `dllimport` (`_imp__bmp_*`, `_imp__pcx_*`).

## Fix

The Win32/MSYS2 build scripts now define:

```txt
-DBMP_STATIC_DEFINE
-DPCX_STATIC_DEFINE
```

This disables DLL import/export decoration for the vendored BMP/PCX codecs and keeps the executable self-contained.

## Build

```bash
./build_msys2_mingw32.sh
```

or:

```bash
cmd //c build_win32_mingw32.bat
```
