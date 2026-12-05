# Stage 128B.1 — ELF32 PT_TLS metadata parsing

## Scope

Extend the existing read-only ELF32 EM_ARM program-header parser to expose a single validated PT_TLS header. This stage records metadata only; it does not allocate TLS blocks or alter loader mappings.

## Validation rules

- Accept at most one PT_TLS program header.
- Require a non-zero TLS memory image size.
- Preserve the PT_TLS file offset, virtual address, file size, memory size, flags, and alignment in the parsed image.
- Require the TLS file and memory ranges to be contained by one PT_LOAD segment.
- Reuse existing ELF bounds, file-size, memory-size, and alignment checks.
- Report duplicate PT_TLS and invalid containment/layout with dedicated parser errors.
- Images without PT_TLS remain valid and report tls_present = 0.

## Regression coverage

- Valid PT_TLS metadata inside a PT_LOAD segment.
- TLS virtual range outside the containing load segment.
- Zero-sized TLS memory image.
- Duplicate PT_TLS headers.
- ELF image without PT_TLS.

## Not implemented

- TLS block allocation or copying from PT_TLS.
- PT_TLS alignment integration into guest allocator.
- TLS relocations or dynamic TLS module IDs.
- ARM EABI/Bionic thread pointer layout or switching.
- Thread creation, pthread, JNI, or original game startup.

## Acceptance

- [ ] Host parser regression test passes.
- [ ] Full host source checks pass.
- [ ] Android ARM64 native build passes.
