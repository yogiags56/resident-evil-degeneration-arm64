# Stage 128B.8C — guest thread-context save/restore

## Implemented

Added explicit save/restore operations for the currently modeled guest architectural state. A snapshot copies the complete current `REGUESTCPU` structure and the opaque 32-bit guest Thread Pointer plus its validity bit into one guest thread context. Restore copies both back to caller-owned guest execution state.

The operation preserves the modeled general-purpose registers, PC/LR, CPSR, ARM/Thumb selector, halted state, Thumb IT state, step counter, and guest TP. An unset TP is normalized to zero with its validity bit cleared.

## Validation

The native regression covers:
- ARM and Thumb contexts with distinct register banks and TP values.
- A → B → A restore sequence.
- CPSR, Thumb state, IT state, stack pointer, and step-counter preservation.
- TP isolation and explicitly unset TP restoration.
- Null arguments, invalid TP-validity values, and inactive contexts.

## Deliberate limits

This is a snapshot/restore primitive only. It does not schedule threads, switch host execution, touch host TPIDR registers, or emulate guest TPIDR instructions. It preserves only the CPU state currently represented by `REGUESTCPU`; banked ARM registers, exception state, CP15 state, and other unmodeled architectural state remain out of scope.

The guest TP remains ABI-opaque. The original guest TLS ABI and instruction sequences must be established before assigning TPIDRURO/TPIDRURW semantics or connecting this state to an executing interpreter loop.
