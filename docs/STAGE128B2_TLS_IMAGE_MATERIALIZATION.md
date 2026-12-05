# Stage 128B.2 — ELF PT_TLS image materialization

## Scope

Materialize one previously parsed ELF32 PT_TLS template into caller-owned host storage mapped as a guest TLS block. This stage is deliberately separate from PT_TLS parsing and from per-thread runtime integration.

## Contract

- Requires a parsed image with exactly one validated PT_TLS descriptor (`tls_present`).
- Checks `p_filesz <= p_memsz`, file range, destination capacity, and supported power-of-two `p_align`.
- Uses at least 8-byte alignment for the guest base and host storage; larger `p_align` values are honored.
- Rejects source/destination host-buffer overlap before modifying destination bytes.
- Maps exactly `p_memsz` bytes as guest READ|WRITE normal memory.
- Copies exactly `p_filesz` bytes from `p_offset`; zero-fills `[p_filesz, p_memsz)`.
- Uses the caller-supplied thread-pointer offset; it does not infer an ARM/Bionic ABI layout.
- Uses the existing TLS block API, which validates guest range and 8-byte TP offset.

## Regression coverage

- Valid aligned PT_TLS copy and zero-fill.
- Insufficient host capacity.
- Misaligned guest base.
- Missing PT_TLS metadata.
- Destination remains unchanged for rejected capacity/alignment requests.

## Not implemented

- PT_TLS parsing (Stage 128B.1).
- ELF TLS relocations, TLS module IDs, DTV, or dynamic TLS.
- Per-thread allocation policy, thread lifecycle, or host/guest TP switching.
- Bionic `__tls_get_addr`, pthread/TSD, errno, JNI, constructors, or game startup.

## Acceptance

- [ ] Host TLS materialization regression passes.
- [ ] Full host source checks pass.
- [ ] Android ARM64 native build passes.
