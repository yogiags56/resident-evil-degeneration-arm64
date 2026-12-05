# Stage 126D.7 — Guest pointer and buffer marshalling

## Scope

This stage extends the existing AAPCS32 scalar cursor with explicit fixed-length guest buffer copy operations. It does not infer arbitrary C pointer types or lengths; the caller must supply a trusted prototype-derived length and alignment.

## Implemented

- Consume a 32-bit guest pointer from the AAPCS32 cursor.
- Copy input buffers only from a guest region with READ permission.
- Copy output buffers only into a guest region with WRITE permission.
- Validate non-null guest address, fixed length, and alignment (1, 2, 4, or 8).
- Validate the entire requested span within a single mapped guest region using the guest memory resolver.
- Restore the cursor position if pointer alignment, range, or permission validation fails.
- Return distinct argument, alignment, stack, and guest-memory errors.

## Files

- `runtime/guest/s3e_aapcs32.h`
- `runtime/guest/s3e_aapcs32.c`
- `tests/test_s3e_aapcs32_buffer.c`
- `tools/run_tests.sh`

## Regression coverage

- Copy-in from READ-only guest memory.
- Copy-out to READ|WRITE guest memory.
- Deny copy-out to READ-only memory.
- Reject misaligned guest pointers and restore cursor.
- Reject unmapped/out-of-range guest spans and restore cursor.
- Reject unsupported alignment values.

## Safety and limitations

- Buffer length and alignment are caller-supplied, and must come from trusted import/prototype metadata; guest input cannot choose arbitrary host allocation sizes.
- Copies are bounded by one mapped guest region; cross-region spans are rejected.
- Copy-in/out uses a temporary host buffer owned by the caller; no host pointer is published to guest code.
- The memory registry must remain stable during the operation. Synchronization with concurrent unmap/remap is not provided by this helper.
- No string terminator scanning, nested pointer graph traversal, structure layout conversion, callbacks, or native host call is implemented.
- This does not enable import dispatch through an AArch64 call gate, constructors, or game entry.

## Acceptance

- [ ] Source Checks pass on the latest Stage 126D.7 commit.
- [ ] Android ARM64 Native Build passes on the latest Stage 126D.7 commit.
- [ ] AAPCS32 buffer marshalling regression passes.
