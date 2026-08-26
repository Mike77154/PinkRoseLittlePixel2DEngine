# Win32 CLI backend

The CLI can be built without the POSIX file layer.
On Win32, `src/sldsl_io.c` switches to the native Windows API:

- `CreateFileA`
- `ReadFile`
- `WriteFile`
- `CloseHandle`
- `GetStdHandle`

No CRT file streams are required by the DSL code path.
No external runtime package is required beyond normal Windows system libraries.
With MinGW, `kernel32` is a normal system import library.

Build from MSYS2 MinGW32 or MinGW64:

```sh
mingw32-make -f Makefile.win32 clean
mingw32-make -f Makefile.win32
```

Or with regular make if your shell provides it:

```sh
make -f Makefile.win32 clean
make -f Makefile.win32
```

Run:

```sh
sldsl_cli.exe examples/demo.screen
sldsl_cli.exe --strict examples/invalid.screen
sldsl_cli.exe --auto examples/hud.screen
sldsl_cli.exe --decl examples/declarative.screen
sldsl_cli.exe --transpile examples/demo.screen
sldsl_cli.exe --bytecode examples/demo.screen
sldsl_cli.exe --run examples/demo.screen
sldsl_cli.exe --ui-run examples/demo.screen
sldsl_cli.exe --json examples/demo.screen
sldsl_cli.exe --bindings examples/demo.screen
sldsl_cli.exe --serialize demo.sbc --compile-only examples/demo.screen
```

For a no-console embedded host, skip `src/sldsl_cli.c` and call the API directly. The core does not need POSIX.
