# Stage 128B.8B — guest thread-context state

## Implemented

A standalone `REGUESTTHREADCONTEXT` owns the currently modeled `REGUESTCPU` state plus an opaque 32-bit guest Thread Pointer, a validity bit, and an active-state bit.

The API initializes an ARM/Thumb context, sets or clears its guest TP, and retrieves the TP only when valid. Independent contexts retain separate CPU registers and TP values without global variables or host thread-local storage.

## Validation

The native regression test covers:
- ARM and Thumb entry-state initialization.
- Independent general-purpose registers.
- Distinct TP values across two contexts.
- Unset and cleared TP behavior.
- Inactive-context and null-argument rejection.

## Deliberate limits

This is a state container, not a scheduler or context-switch implementation. It does not read or write host TPIDR registers. The guest TP remains ABI-opaque: this stage does not claim TPIDRURO, TPIDRURW, or a Linux TLS variant. The current CPU model also lacks banked registers, exception state, CP15 state, and TPIDR instruction emulation.

Before scheduler integration, establish the original guest ABI and inspect original TLS access sequences. Context switching and guest TP register emulation must be separately tested.
