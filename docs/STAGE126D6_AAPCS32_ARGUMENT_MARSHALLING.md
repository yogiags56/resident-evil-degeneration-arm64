# Stage 126D.6 — AAPCS32 scalar argument marshalling

## Scope

This slice extends the existing AAPCS32 frame helpers with a stateful scalar argument cursor. It is a guest-side argument decoder only. It does not invoke AArch64 functions, generate machine code, or define arbitrary C prototype layouts.

## Implemented

- Cursor starts at core argument word 0.
- 32-bit scalar arguments consume one word in order: r0-r3, then little-endian words at entry SP.
- 64-bit scalar arguments align the next word index to an even index and consume two consecutive words, low word first.
- Cursor advances only after a successful read.
- Stack exhaustion and invalid arguments return explicit AAPCS32 status codes.

## Files

- `runtime/guest/s3e_aapcs32.h`
- `runtime/guest/s3e_aapcs32.c`
- `tests/test_s3e_aapcs32_cursor.c`
- Test registration in `tools/run_tests.sh`

## Regression coverage

- Sequential r0-r3 extraction.
- Stack argument extraction after four core words.
- Even-word alignment before a 64-bit scalar.
- Little-endian low/high word assembly.
- Cursor advancement after 64-bit value.
- Stack exhaustion and null cursor rejection.

## ABI limitations

- Caller must provide the exact prototype and decide which parameters are core-word scalars, 64-bit scalars, pointers, or aggregates.
- This helper does not implement homogeneous floating-point aggregates, VFP register allocation, variadic argument rules, structure return conventions, C++ member-function ABI, or aggregate splitting.
- It does not validate guest pointers or copy pointed-to buffers.
- It does not invoke a host function or translate host pointers to guest pointers.
- It does not provide ARM/Thumb instruction veneers or call gates.
- No dynamic import is changed to dispatch through this cursor automatically.
- No constructor execution or original game entry is enabled.

## Acceptance

- [ ] Source Checks pass on latest Stage 126D.6 commit.
- [ ] Android ARM64 Native Build passes on latest Stage 126D.6 commit.
- [ ] AAPCS32 cursor regression passes.
