# Stage 125B.4.1 — Thumb-1 transactional integration

## Scope

Enabled only the two standalone-encoder-supported Thumb-1 branch relocations:

- `R_ARM_THM_JUMP11` (102), Thumb16 unconditional B.
- `R_ARM_THM_JUMP8` (103), Thumb16 conditional B.

## Implementation

The relocation apply plan now carries an explicit write width. A32/data relocations retain 4-byte access; Thumb16 branch relocations use 2-byte reads and writes. The preflight resolves read and write permissions, computes the encoded halfword, and records it without mutation. The commit phase writes exactly the planned width.

Overlap detection compares byte ranges, not only equal start addresses. This prevents a 16-bit relocation from overlapping either half of a 32-bit relocation. All writes remain deferred until every relocation passes.

The ELF32 planner now permits types 102 and 103 only. Thumb CALL, JUMP24, JUMP19 and JUMP6 remain rejected. Unsupported Thumb forms are not routed through the Thumb16 encoder.

## Tests

- Successful JUMP11 and JUMP8 patching.
- Opcode/condition field preservation.
- Neighboring halfword preservation.
- Out-of-range failure leaves instruction unchanged.
- Mixed-width overlap rejection before any commit.
- Planner accepts 102/103 and continues rejecting unsupported Thumb types.
- Host test runner links the Thumb16 encoder into every relocation-apply pipeline target.

## ABI reference and limitations

The implementation follows AAELF32's Thumb16 relocation expressions `S + A - P`, REL immediate extraction and result masks for JUMP11/JUMP8. The encoder rejects odd symbol addresses and does not generate veneers. The supported relocation subset does not imply full ARM/Thumb interworking, Thumb32 support, dynamic symbol versioning, or original game boot.

Reference: Arm-software/abi-aa, AAELF32 §5.6.1.5 and §5.6.1.9, current 2025Q4 issue.

## Validation

Host Source Checks and Android ARM64 native build are running on the integration commits. Do not mark the stage fully validated until both latest workflows pass.
