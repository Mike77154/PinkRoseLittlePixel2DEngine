@echo off
rem Build ScreenLang DSL CLI with native Win32 file I/O.
rem Requires MinGW gcc/ar/mingw32-make in PATH.
mingw32-make -f Makefile.win32 clean
mingw32-make -f Makefile.win32
