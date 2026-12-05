# Stage 126D.10 — AAPCS32 import dispatch and marshalling audit

## Scope

Audit the existing native import trampoline dispatch boundary. This stage hardens preconditions and failure behavior; it does not add a general native call gate.

## Verified contracts and changes

- Import table operations reject a corrupted binding count above RE_IMPORT_MAX_BINDINGS before iterating entries.
- Legacy and mapped dispatch require an 8-byte-aligned entry SP, matching the public AAPCS32 interface alignment requirement.
- A binding created for the mapped memory-bus handler cannot be invoked through the legacy contiguous-memory dispatcher.
- An A32 return address with bit[1] set is rejected; Thumb return addresses retain bit[0] as the state selector and are canonicalized before setting PC.
- Mapped dispatch restores the CPU snapshot when a handler fails or returns an invalid ARM address.
- Import result registers r0-r3 are committed only after the return address has passed validation.

## ABI boundary

- The current handler frame exposes core argument registers r0-r3 and stack bytes. It does not expose VFP argument registers or a hard-float call frame.
- The interface therefore covers the core-register AAPCS32 subset only. It must not be advertised as complete AAPCS-VFP/hard-float support.
- Stack bytes are borrowed guest-memory views; callers must validate each argument's span and alignment through AAPCS32 helpers before consuming it.
- Guest function pointers remain guest addresses. Native handler function pointers are host-only implementation details and must never be written into guest memory.
- Trampoline addresses occupy a caller-reserved virtual range and are intercepted by dispatch; they are not executable guest code.

## Explicit limitations

- This does not implement VFP register marshalling, variadic call support, aggregate return rules, callbacks, native-to-guest re-entry, or host function pointer conversion.
- The legacy contiguous-memory dispatch path remains a compatibility API. New permission-sensitive providers should use mapped dispatch.
- The caller remains responsible for reserving a non-overlapping trampoline range and for synchronizing table/mapping lifetime with dispatch.
- No constructor or original game entry is enabled by this stage.

## Regression coverage

- Existing import trampoline, symbol binding, slot patching, runtime dispatch, and XE3U import tests.
- Added rejection of misaligned AAPCS32 stack pointers.
- Added rejection of malformed A32 return PCs and verification that CPU state is unchanged.
- Host test and Android ARM64 native build are required before acceptance.
