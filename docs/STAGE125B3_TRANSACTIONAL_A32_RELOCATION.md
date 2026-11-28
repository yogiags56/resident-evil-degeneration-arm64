# Stage 125B.3 — Transactional A32 branch relocation integration

## Scope

Connected the standalone A32 branch encoder to the existing guest relocation apply transaction and allowed the four supported A32 relocation types through the ELF32 planner. Thumb instruction relocations remain fail-closed.

## Supported A32 relocation types

- R_ARM_PC24 (1, deprecated ABI relocation)
- R_ARM_PLT32 (27, deprecated ABI relocation)
- R_ARM_CALL (28)
- R_ARM_JUMP24 (29)

## ABI correctness correction

The encoder uses the AAELF32 operation `((S + A) | T) - P`. For the current ARM-state-only subset, Thumb target bit T is rejected and therefore zero. PC-bias compensation is already encoded in the relocation addend by the object producer; the encoder must not add another +8 to P. REL addends are decoded from signed imm24 << 2; RELA uses its signed byte addend. The encoded immediate is displacement >> 2 after alignment and signed 26-bit range checks.

Reference: Arm ABI AAELF32, section 5.6.1.1 and relocation-code table, official Arm-software/abi-aa repository.

## Transaction behavior

- Apply preflight reads the original instruction, invokes the A32 encoder, and records the patched word without writing it.
- All relocation records must pass before the commit loop writes any guest memory.
- Invalid opcode, interworking target, misalignment, overflow or unsupported type fails before mutation.
- Unresolved weak A32 branch imports are rejected by the planner rather than incorrectly relocated to address zero.
- Thumb CALL/JUMP relocations remain rejected at planner and apply boundaries.

## Tests and integration

- Planner tests accept A32 PC24/PLT32/CALL/JUMP24 and continue rejecting Thumb types.
- Apply tests verify successful B/BL instruction patching, failed-range no-mutation behavior, and Thumb fail-closed behavior.
- Host test runner links the encoder into every ELF pipeline/batch/loader target that includes the apply engine.
- Android CMake already compiles the encoder as part of the native target.

## Limitations

The helper does not yet implement Thumb branches, BLX interworking, veneers, PLT stubs, dynamic symbol versioning, or complete ARM EABI semantics. No original game payload has been loaded or booted.

## Validation

Host Source Checks and Android ARM64 native build are running on the latest commits.