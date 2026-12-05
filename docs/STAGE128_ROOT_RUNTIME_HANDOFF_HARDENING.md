# Stage 128 — Root runtime handoff hardening

## Scope

Audit the existing root executable handoff after dependency loading and constructor execution. This stage does not initialize Bionic, TLS, JNI, or start the game automatically.

## Changes

- Validate the pipeline module count against the fixed graph capacity before indexing any graph arrays.
- Validate graph order as a complete permutation of the reachable module set.
- Require loaded module count, graph order count, and reachable module count to agree.
- Reject duplicate, missing, out-of-range, or unreachable graph indices.
- Validate root entry metadata, Thumb state, expected load-bias-adjusted entry, and executable mapping.
- Validate the mapped 256-byte RW stack and 8-byte stack alignment before initializing the runtime state.

## Regression coverage

- Valid Thumb root handoff initializes PC, Thumb state, and SP.
- Duplicate graph order is rejected.
- Inconsistent loaded module count is rejected.
- Invalid Thumb metadata is rejected.

## Boundaries

The boot helper initializes a runtime context only; it does not execute root entry code. The runtime remains a partial ARM/Thumb guest implementation. Android Bionic process startup, TLS, JNI, signal handling, VFP/hard-float ABI state, constructors' global side effects, and original game boot are not established by this stage.

## Acceptance

- [ ] Host tests pass.
- [ ] Android ARM64 native build passes.
- [ ] No claim of original game boot or playability is made.
