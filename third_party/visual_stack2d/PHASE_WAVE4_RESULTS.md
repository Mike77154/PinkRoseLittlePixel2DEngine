# Phase Wave 4 Results

Executed locally in this environment:

```sh
sh run_public_native_wave4_suite.sh
```

Observed result:

- wave1 suite: ok
- wave2 suite: ok
- wave3 suite: ok
- wave4 console targets: ok
- wave4 console presenters: ok

Important limitation of this environment:

The container used for validation does not ship the real console SDKs/toolchains
for libgba, libnds/BlocksDS, or GBDK. Therefore the native code paths were
validated here only through host-compilation of the fallback path, while the
SDK-facing code remains compile-gated behind the documented macros.
