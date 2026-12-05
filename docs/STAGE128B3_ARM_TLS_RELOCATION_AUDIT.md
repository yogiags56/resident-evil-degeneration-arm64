# Stage 128B.3 — ARM TLS relocation audit and fail-closed gate

## Scope

Classify the ARM ELF TLS relocation families in the existing ELF32 relocation planner and reject them with a dedicated status until a concrete TLS ABI/runtime model is implemented.

## Relocation families gated

- `R_ARM_TLS_DTPMOD32` (17)
- `R_ARM_TLS_DTPOFF32` (18)
- `R_ARM_TLS_TPOFF32` (19)
- Static ARM TLS relocation family (104–111), including instruction-specific forms.
- Thumb TLS descriptor sequence relocations (129–130).

The planner also returns the dedicated TLS-model status when a relocation references an ELF symbol of type `STT_TLS`.

## Why reject instead of calculate

These relocations are not ordinary `S + A` or `B + A` fixups. Correct results depend on TLS module identity, dynamic thread vector (DTV) allocation, module-relative offsets, selected ARM TLS ABI variant, and thread-pointer convention. Applying a guessed formula could silently corrupt guest data or thread state.

## Regression coverage

- Each explicitly classified ARM TLS relocation number is rejected with `RE_GUEST_ELF32_RELOC_PLAN_E_TLS_MODEL`.
- `STT_TLS` symbols referenced by otherwise supported data relocations receive the same explicit status.
- Output relocation array remains unchanged on rejection.

## Not implemented

- TLS module IDs / DTV / dynamic TLS allocation.
- ARM TLS ABI variant selection or TP register setup.
- TLS descriptor resolver and descriptor-call execution.
- `__tls_get_addr`, Bionic pthread TLS, per-thread lifecycle.
- Original game startup or gameplay.

## Acceptance

- [ ] Host relocation-planner tests pass.
- [ ] Full host source checks pass.
- [ ] Android ARM64 native build passes.
