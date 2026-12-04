# Stage 127 — ELF32 constructor integration preflight

## Scope

Harden the existing bounded constructor executor so a complete constructor call list is validated before the first guest instruction is executed. This is a prerequisite audit, not an automatic boot path.

## Changes

- Reject call lists larger than RE_GUEST_ELF32_MAX_INIT_CALLS.
- Reject unknown constructor kinds, zero/invalid guest addresses, and inconsistent ARM/Thumb state metadata.
- Enforce ARM word alignment and Thumb halfword alignment.
- Resolve every constructor entry against guest executable mappings before beginning execution.
- Preflight the entire list, so a bad later entry cannot leave earlier constructors partially executed.
- Preserve the existing per-constructor instruction budget and report budget exhaustion separately.
- Guard multiplication of call count by per-call budget against uint64 overflow.

## ABI and execution constraints

- The executor continues to use a dedicated mapped stack and an import-table return trampoline.
- The entry SP must satisfy AAPCS32 8-byte alignment.
- This stage does not implement VFP/hard-float state, Bionic initialization, TLS, JNI, signal handling, dynamic host imports, or the complete Android process environment.
- Constructor execution can still mutate guest memory before a runtime fault or budget exhaustion. This preflight only prevents invalid entry metadata from causing partial sequence execution.

## Tests

- Valid bounded Thumb constructor returns through the trampoline.
- Infinite loop reaches the instruction budget.
- Invalid later entry is rejected before the first valid constructor executes.
- Unknown constructor kind and inconsistent ARM/Thumb metadata are rejected.

## Acceptance

- [ ] Host tests pass.
- [ ] Android ARM64 native build passes.
- [ ] No claim of original game boot or playability is made.
