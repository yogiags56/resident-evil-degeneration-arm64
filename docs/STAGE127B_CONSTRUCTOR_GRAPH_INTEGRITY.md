# Stage 127B — Constructor sequence graph integrity

## Scope

This follow-up hardens the boundary between the dependency-first ELF32 pipeline result and the constructor sequence builder. It does not add automatic constructor execution or game boot.

## Change

The constructor builder now validates the pipeline graph order before reading any constructor metadata:
- Every reachable module appears exactly once.
- No unreachable module appears in the order.
- No module index is out of range.
- The order count exactly matches the reachable-module count.

A malformed graph is rejected with RE_GUEST_ELF32_INIT_E_GRAPH before constructor output is published. This prevents duplicate constructor execution and missing reachable modules caused by a corrupted or inconsistent pipeline result.

## Regression coverage

- Valid dependency-first order still produces DT_INIT before each module's INIT_ARRAY.
- Duplicate module index is rejected.
- Existing capacity and invalid constructor entry tests remain in place.
- Output call buffer remains unchanged on builder failure.

## Remaining boundaries

- The caller must pass a successful pipeline result and mapped guest memory.
- This stage does not add Bionic, TLS, JNI, C++ runtime registration, or Android process initialization.
- Constructor calls remain bounded by the separate Stage 127 executor.
- No original-game boot or gameplay claim is made.

## Acceptance

- [ ] Full host suite passes.
- [ ] Android ARM64 native build passes.
