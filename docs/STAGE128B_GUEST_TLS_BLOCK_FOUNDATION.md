# Stage 128B — Guest TLS block foundation

## Scope

Provide a small, ABI-neutral primitive for mapping one caller-owned TLS block into the 32-bit guest address space. This is groundwork only; it is not a complete Android/Bionic TLS implementation.

## Contract

- The descriptor must be zero-initialized before first use.
- Host storage and the guest memory registry must outlive the active mapping.
- Guest base and explicit thread-pointer offset must be 8-byte aligned.
- The TLS template is copied at offset zero; the rest of the block is zero-filled.
- The complete block is mapped READ|WRITE as normal memory, never executable.
- Template size cannot exceed block size; the mapped range must fit the 32-bit guest address space.
- Destroy unmaps the block and clears the descriptor.

The caller chooses the thread-pointer offset explicitly because ARM TLS ABI conventions are not interchangeable. This stage intentionally does not guess an ABI-specific TP location.

## Regression coverage

- Template copy and zero-fill.
- Thread-pointer calculation.
- READ/WRITE allowed and EXEC denied.
- Duplicate create and repeated destroy rejected.
- Invalid template length and guest-address overflow rejected.

## Not implemented

- ELF PT_TLS parsing and TLS image alignment.
- TLS relocation models (local-exec, initial-exec, global-dynamic, TLSDESC).
- Per-thread allocation/lifecycle or thread creation.
- Bionic __tls_get_addr, errno, pthread/TSD, dynamic loader TLS bookkeeping.
- Android ARM64 host-to-ARM32 guest thread-pointer switching.
- JNI or original game startup.

## Acceptance

- [ ] Host TLS regression binary builds and passes.
- [ ] Android ARM64 native target compiles the TLS source.
- [ ] Host test workflow passes.
- [ ] Android ARM64 build workflow passes.
