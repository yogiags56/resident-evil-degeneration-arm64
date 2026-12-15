# Stage 128B.8D — guest TLS DTV to thread-context binding

## Implemented

Added `re_guest_thread_context_bind_tls()` to copy the guest Thread Pointer address from a selected per-thread DTV module entry into a guest thread context. The helper validates DTV bounds, active module identity, uniqueness, block bounds, and consistency between guest base, TP offset, and TP address before modifying the context.

The binding keeps the allocator's per-thread guest address attached to the matching CPU context. It does not infer or assert the guest ABI's TPIDR register convention.

## Validation

Native regression covers:
- Binding distinct DTV TP values into independent contexts.
- Rejecting duplicate matching module entries.
- Missing module, null DTV, oversized DTV, and inconsistent TP metadata.
- Confirming one context's TP remains unchanged when another is bound.
- Existing save/restore isolation and invalid-state cases.

## Deliberate limits

This is DTV-to-context bookkeeping only. It does not execute TLS relocations, interpret guest TPIDR instructions, select a Linux TLS variant, switch threads, or write host TLS/TPIDR state. ABI evidence from the original guest ELF and instruction sequences is still required.

## CI status

- Source Checks run #2611: passed.
- Source Checks run #2612: passed, including the expanded host regression suite.
- Android ARM64 native build run #990: still running at the latest status check; no final build result is claimed here.
