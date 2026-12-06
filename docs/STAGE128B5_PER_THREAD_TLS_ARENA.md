# Stage 128B.5 — Per-thread TLS arena allocator

## Scope

Add a bounded per-guest-thread allocator that materializes registered TLS module images into caller-owned arena storage, maps each TLS block into the 32-bit guest memory view, and records per-thread block metadata in the existing DTV registry.

This is still allocator infrastructure. It does not establish the guest ARM TLS ABI or implement the guest thread-pointer register.

## Contract

- Caller initializes the thread descriptor to zero before first use.
- Caller provides a 4096-byte-aligned host arena and 4096-aligned guest base.
- The arena and guest memory registry must outlive the active thread descriptor.
- Per-module placement is monotonically allocated within the arena using `max(module_alignment, 8)`.
- The block is created through `re_guest_tls_create`, which maps guest READ|WRITE normal memory, copies the TLS template, and zero-fills the remaining image.
- DTV binding stores guest 32-bit addresses, not host pointers.
- Duplicate allocation for the same module in one thread is rejected.
- Different thread descriptors have independent arenas and DTV state.
- Thread destruction destroys blocks in reverse allocation order and unbinds their module entries.

## Capacity and failure behavior

- The implementation is bounded by `RE_GUEST_TLS_THREAD_MAX_BLOCKS`.
- Arena exhaustion, invalid TP offsets, guest address overflow, duplicate module binding and mapping failures return explicit status values.
- A failed allocation must not add a DTV entry or advance `arena_used`.
- The arena allocator does not reclaim individual holes; storage is released as a whole when the thread descriptor is destroyed.

## Regression coverage

`tests/test_re_guest_tls_thread.c` covers:
- independent per-thread arenas;
- module image copy and zero-fill;
- module alignment within the arena;
- duplicate module allocation rejection;
- arena-capacity failure with no block/DTV mutation;
- cleanup of guest memory mappings on thread destruction.

The host runner builds this test with `-Wall -Wextra -Werror`.

## Not implemented

- ABI-visible AArch32 TCB/DTV memory layout.
- DTV generation semantics or dynamic module unload.
- Guest TP register switching or static TLS variant placement.
- `__tls_get_addr`, TLSDESC resolution, or guest TLS relocation evaluation.
- Bionic pthread TLS integration.
- Constructor/JNI/game startup or original gameplay.

## Integration finding

The allocator source was present in the repository and covered by the host test runner, but the Android native target initially omitted `re_guest_tls_thread.c`. Stage 128B.6A adds this translation unit to `app/src/main/cpp/CMakeLists.txt`; the Android ARM64 workflow is the validation gate for that wiring.
