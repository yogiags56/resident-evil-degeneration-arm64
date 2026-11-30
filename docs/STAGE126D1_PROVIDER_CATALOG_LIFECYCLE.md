# Stage 126D.1 — Dynamic provider catalog lifecycle

## Existing architecture reused

This stage does not introduce a second dynamic-linker implementation. It builds on the existing components:

- `re_guest_elf32_collect_providers`: extracts defined ELF32 GLOBAL/WEAK exports and applies load-bias/SHN_ABS rules.
- `re_guest_dl_provider_catalog`: immutable exact-SONAME catalog and per-provider symbol scope.
- `re_guest_dl_elf32_adapter`: transactional conversion of mapped ELF32 exports into catalog-owned caller storage.
- `re_guest_dl_bridge`: guest-visible dlopen/dlsym/dlclose/dlerror tokens and generation-checked handle slots.
- `re_guest_dl_provider_bridge`: connects catalog callbacks to the guest dl bridge.

## Lifecycle hardening in this slice

- Add a catalog lifecycle marker so an initialized catalog can be distinguished from zero-initialized storage.
- Catalog storage must be zero-initialized before first initialization.
- Direct catalog initialization refuses replacement while any provider entry has open references (`RE_GUEST_DL_PROVIDER_E_BUSY`).
- The ELF32 adapter applies the same live-reference guard before it stages/commits replacement data; this prevents its transactional path from bypassing the catalog's busy check.
- The adapter zero-initializes its temporary catalog before calling the public initializer.
- The provider bridge refuses to bind an uninitialized or out-of-range catalog.
- Open/symbol/close callbacks reject catalogs without the lifecycle marker or with an invalid count.
- Tests cover busy replacement, preserving live symbol storage, successful symbol lookup while a catalog is busy, and zero-initialized catalog setup.

## Ownership contract

The catalog borrows SONAME strings and symbol arrays. The ELF32 adapter commits export records into caller-provided `symbol_storage`; that storage and all referenced symbol-name/source memory must remain alive and unchanged while handles may use the catalog. Catalog replacement is allowed only after all provider open references are closed and the caller has quiesced in-flight guest calls. This is a serialized lifecycle contract, not a concurrent read/write synchronization primitive.

The catalog's `open_references` counts provider opens. The guest bridge separately tracks guest handle tokens and generations. Closing one guest token releases one provider reference; stale guest tokens are rejected by the bridge. Neither counter substitutes for synchronization against concurrent catalog mutation.

## Validation gates

- [ ] Source Checks pass on the latest provider lifecycle commit.
- [ ] Android ARM64 Native Build passes on the same code commit.
- [ ] Direct provider catalog busy-replacement regression passes.
- [ ] ELF32 adapter busy-replacement and storage-preservation regression passes.
- [ ] Guest bridge provider wiring regression passes.

## Not claimed

- No automatic loading of Android system DSOs.
- No automatic discovery or validation of GLES/EGL exports.
- No host function pointer is exposed as a guest pointer.
- No ARM32 trampoline generation is implemented by this catalog.
- No GNU symbol version decoding, TLS, IFUNC, COPY relocation, or full Android linker semantics.
- This does not wire the complete game JNI_OnLoad path or authorize game entry execution.

## Next slice

Stage 126D.2 should audit provider export validity and symbol version semantics at the ELF32 boundary, then define a safe import-resolution policy for the guest module set. Trampoline ownership and provider teardown remain subsequent gates.
