# Stage 128B.4 — TLS module registry and DTV metadata

## Scope
Bounded, allocation-free metadata for TLS modules and per-thread DTV entries. This stage does not allocate TLS blocks or implement an ABI thread pointer.

## Module registry
- Module IDs are monotonically assigned, non-zero 32-bit values.
- Registration validates non-zero memory size, file size no larger than memory size, and power-of-two alignment up to 4096.
- Template bytes are borrowed; their owner must keep them alive while registry metadata is used.
- Capacity is fixed at 32 modules.

## DTV
- Each DTV represents one guest thread and holds up to 32 module entries.
- Binding requires an active caller-created TLS block, a registered module, adequate block size, aligned guest base, and thread pointer within the block.
- Duplicate module bindings are rejected.
- Lookup returns borrowed metadata; unbind removes only that thread's entry.
- DTV entries do not own or free TLS blocks. The caller remains responsible for block lifecycle.

## Stage 128B.7E — explicit TP metadata contract

DTV metadata now retains `thread_pointer_offset` separately from the absolute guest `thread_pointer`. The value is derived from the caller-supplied TLS block descriptor at bind time and is checked against the owned TLS block before teardown.

This is deliberately an ABI-neutral bookkeeping improvement. It does not assert whether the guest follows Variant I or Variant II, does not define a TCB layout, and does not install a hardware/software Thread Pointer. Those decisions remain blocked on original guest binary evidence and a verified runtime ABI contract.

## Regression coverage
- Sequential module IDs and metadata lookup.
- Invalid alignment and file/memory size relationship.
- Successful binds, duplicate rejection, unknown module rejection.
- Block-size/alignment mismatch rejection.
- Independent DTV state for two threads.
- Explicit TP offset retained and validated independently of absolute guest TP.
- Unbind isolation and TLS block cleanup.

## Not implemented
- Dynamic TLS block allocation or reclamation.
- ABI DTV layout, __tls_get_addr, module unload, or synchronization.
- ARM TLS variant selection, TP register switching, or Bionic pthread TLS.
- TLS relocation evaluation, constructors, JNI, or original game startup.

## Acceptance
- [ ] Host TLS and DTV regression tests pass.
- [ ] Full host source checks pass.
- [ ] Android ARM64 native build passes.
