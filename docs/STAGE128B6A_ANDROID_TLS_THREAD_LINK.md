# Stage 128B.6A — Android ARM64 TLS thread-source wiring

## Finding

The per-thread allocator implementation `runtime/guest/re_guest_tls_thread.c` existed and its host regression was already compiled by `tools/run_tests.sh`. However, `app/src/main/cpp/CMakeLists.txt` registered the TLS block source and module-registry source without registering the per-thread allocator source.

That meant the Android shared library could compile successfully while not containing the new per-thread allocator implementation.

## Change

Add `runtime/guest/re_guest_tls_thread.c` to the `re_asset_probe` Android native target immediately after `re_guest_tls_modules.c`.

No behavior or ABI layout is changed by this CMake-only integration.

## Validation

- Host source-check workflow: must pass.
- Android ARM64 native build and ELF verification: must pass.
- Physical-device execution: not part of this stage.
- Original game boot/playability: not established.

## Dependency

This stage is stacked on Stage 128B.6 and must be integrated after the underlying Stage 128B.4 / Stage 128B.6 changes are merged in order.
