@echo off
setlocal EnableExtensions EnableDelayedExpansion
cd /d "%~dp0"

rem PinkRoseLittlePixel2DEngine V5 Win32 build, static/self-contained MinGW executable.
rem imgcc0 is built from source with zragflib, no runtime DLL codec dependency.
if "%CC%"=="" set "CC=gcc"
if not exist build mkdir build
if not exist build\obj_win32 mkdir build\obj_win32

set "INCS="
for /F "usebackq delims=" %%I in ("includes_common.txt") do (
    set "LINE=%%I"
    if not "!LINE!"=="" if not "!LINE:~0,1!"=="#" if /I not "!LINE:~0,3!"=="rem" set "INCS=!INCS! !LINE!"
)
set "INCS=!INCS! -Ithird_party/presentators -Ithird_party/presentators/include -Ithird_party/presentators/src"
set "BASE_CFLAGS=-std=c89 -Wall -Wextra -O0 -DWIN32_LEAN_AND_MEAN -DKNM_AUDIO_ENABLE_WINMM=1 -DGWT_USE_LONG_LONG=0 -DRENDIMENTAL_ENABLE_OPENGL=0 -DHF_USE_FIXED=1 -DBMP_STATIC_DEFINE -DPCX_STATIC_DEFINE -DCM89_ENABLE_INTERNAL_INSTANCES=0 !INCS!"
set "IMGCC0_CFLAGS=-std=gnu89 -O0 -w -DWIN32_LEAN_AND_MEAN -DKNM_AUDIO_ENABLE_WINMM=1 -DGWT_USE_LONG_LONG=0 -DRENDIMENTAL_ENABLE_OPENGL=0 -DHF_USE_FIXED=1 -DBMP_STATIC_DEFINE -DPCX_STATIC_DEFINE -DCM89_ENABLE_INTERNAL_INSTANCES=0 !INCS!"
set "RUNNER_CFLAGS=-std=c89 -Wall -Wextra -O2 -DWIN32_LEAN_AND_MEAN -DKNM_AUDIO_ENABLE_WINMM=1 -DGWT_USE_LONG_LONG=0 -DRENDIMENTAL_ENABLE_OPENGL=0 -DHF_USE_FIXED=1 -DBMP_STATIC_DEFINE -DPCX_STATIC_DEFINE -DCM89_ENABLE_INTERNAL_INSTANCES=0 !INCS!"
if "%PRLP2D_FORCE_M32%"=="1" (
    set "BASE_CFLAGS=-m32 !BASE_CFLAGS!"
    set "IMGCC0_CFLAGS=-m32 !IMGCC0_CFLAGS!"
    set "RUNNER_CFLAGS=-m32 !RUNNER_CFLAGS!"
)
set "LDFLAGS=-static -static-libgcc"
if exist build\link_win32.rsp del build\link_win32.rsp

call :compile_one src/prlp2d_runner.c
if errorlevel 1 goto fail

for /F "usebackq delims=" %%S in ("sources_common.txt") do (
    set "LINE=%%S"
    if not "!LINE!"=="" if not "!LINE:~0,1!"=="#" if /I not "!LINE:~0,3!"=="rem" (
        set "SKIP_NAKAMA=0"
        if not exist "third_party\nakama_camera_dsl\build\include\nakama_camera_dsl\nkd_build.h" (
            echo !LINE! | findstr /B /C:"third_party/nakama_camera_dsl/" >nul
            if not errorlevel 1 set "SKIP_NAKAMA=1"
        )
        if "!SKIP_NAKAMA!"=="1" (
            echo SKIP !LINE! ^(baseline Nakama package is missing nkd_build.h^)
        ) else (
            call :compile_one !LINE!
            if errorlevel 1 goto fail
        )
    )
)

for /F "usebackq delims=" %%S in ("sources_win32_extra.txt") do (
    set "LINE=%%S"
    if not "!LINE!"=="" if not "!LINE:~0,1!"=="#" if /I not "!LINE:~0,3!"=="rem" (
        call :compile_one !LINE!
        if errorlevel 1 goto fail
    )
)

echo LD build/PinkRoseLittlePixel2DEngine.exe
%CC% @build/link_win32.rsp !LDFLAGS! -lgdi32 -lopengl32 -ld3d9 -luser32 -lkernel32 -lwinmm -lmsacm32 -lm -o build/PinkRoseLittlePixel2DEngine.exe
if errorlevel 1 goto fail

echo.
copy /Y build\PinkRoseLittlePixel2DEngine.exe PinkRoseLittlePixel2DEngine.exe >nul
echo OK: build\PinkRoseLittlePixel2DEngine.exe
echo OK: PinkRoseLittlePixel2DEngine.exe
echo Ejecuta ventana: PinkRoseLittlePixel2DEngine.exe --root game
echo Benchmark: PinkRoseLittlePixel2DEngine.exe --root game --bench --frames 6000
goto end

:compile_one
set "SRC=%~1"
set "OBJ=!SRC:/=_!"
set "OBJ=!OBJ:\=_!"
set "OBJ=!OBJ:.=_!"
set "USE_CFLAGS=!BASE_CFLAGS!"
if /I "!SRC!"=="src/prlp2d_runner.c" set "USE_CFLAGS=!RUNNER_CFLAGS!"
echo !SRC! | findstr /B /C:"third_party/imgcc0/" >nul
if not errorlevel 1 set "USE_CFLAGS=!IMGCC0_CFLAGS!"
echo CC !SRC!
%CC% !USE_CFLAGS! -c "!SRC!" -o "build/obj_win32/!OBJ!.o"
if errorlevel 1 exit /b 1
>> build\link_win32.rsp echo build/obj_win32/!OBJ!.o
exit /b 0

:fail
echo.
echo BUILD FAILED.
exit /b 1

:end
endlocal
