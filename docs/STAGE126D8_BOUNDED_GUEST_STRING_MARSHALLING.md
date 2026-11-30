# Stage 126D.8 — Bounded guest string marshalling

## Scope
Add bounded NUL-terminated C-string copying to the AAPCS32 cursor. The helper accepts a caller-owned destination and trusted maximum scan length; it does not infer string bounds from guest input.

## Implemented
- Consume one 32-bit guest pointer from the AAPCS32 cursor.
- Read bytes one at a time through the permission-checked guest memory bus.
- Require a NUL terminator within max_scan_bytes; the bound includes the NUL byte.
- Require a non-empty destination and max_scan_bytes <= destination_capacity.
- Reject a null guest pointer with a dedicated status.
- Reject inaccessible bytes, address overflow, and unterminated strings.
- Restore cursor position on all failure paths.
- Keep the destination unchanged on validation failure by scanning first and copying only after the terminator and complete readable span are confirmed.

## Safety and limitations
- Bounds must come from trusted import/prototype metadata, never guest-controlled lengths.
- The destination capacity must be at least the scan bound.
- Destination contents remain unchanged on validation failures.
- Guest mappings and bytes must remain stable during the call; concurrent mutation synchronization is not provided.
- No nested pointers, structure conversion, UTF conversion, callbacks, or host import invocation.

## Regression coverage
Valid string, missing NUL, null pointer, undersized destination, invalid/high address and cursor rollback, plus existing fixed-buffer permission and alignment tests.

## Acceptance
- [ ] Host regression test passes with warnings treated as errors.
- [ ] Full host test suite passes.
- [ ] Android ARM64 native build passes.
- [ ] This stage does not establish game boot or playability.

## CI follow-up
The standalone AAPCS32 cursor and buffer test targets link both `re_guest_memory.c` and `re_guest_memory_bus.c`, because the marshalling helpers call the memory resolver and byte-read API. Re-run source checks on this branch head before accepting the stage.
