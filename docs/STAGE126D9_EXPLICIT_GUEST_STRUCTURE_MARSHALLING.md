# Stage 126D.9 — Explicit guest structure and nested-pointer validation

## Scope

Provide a bounded raw-structure snapshot helper for import marshalling. The caller supplies trusted structure size, alignment, and descriptors for pointer members. The helper validates the top-level structure and each described nested pointee before copying the structure image into caller-owned host storage.

## Contract

- The top-level structure is read-only guest memory and must fit within one mapped readable region.
- Structure size, destination capacity, alignment, pointer offsets, pointee sizes, permissions, and nullability are trusted prototype metadata.
- Pointer members are 32-bit little-endian guest addresses at explicit, 4-byte-aligned offsets.
- Every non-null described pointee must resolve for its complete declared span, requested permissions, and alignment.
- A null nested pointer is accepted only when its descriptor marks it nullable.
- Duplicate pointer offsets and malformed descriptors are rejected.
- The raw guest structure bytes are copied unchanged only after all validation succeeds.
- Destination and AAPCS32 cursor remain unchanged on validation failure.

## Explicit limitations

- This is a raw guest-layout snapshot, not automatic conversion to a host C structure or host ABI layout.
- Nested pointee payloads are validated but are not copied or recursively decoded.
- Only explicitly described pointer fields are checked; unknown fields remain opaque bytes.
- No structure write-back, unions, bitfields, flexible arrays, callbacks, or host import invocation.
- Guest mappings and contents must remain stable during the operation.

## Regression coverage

- Valid structure with a required pointer and a nullable pointer.
- Unmapped nested pointer rejection.
- Required nested pointer set to NULL.
- Out-of-range/malformed pointer-field descriptor.
- Destination preservation and cursor rollback on all validation failures.
- Existing bounded string and fixed-buffer marshalling tests.

## Acceptance

- [ ] Host tests pass with warnings treated as errors.
- [ ] Android ARM64 native build passes.
- [ ] No claim of original game boot or playability is made by this stage.
