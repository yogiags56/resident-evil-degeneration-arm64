# Stage 126D.3 — Guest callable address validation

## Scope

This slice introduces a small validation primitive for already-resolved ARM32 function pointers. It does not generate executable code, allocate trampolines, bridge host functions, or alter the semantics of general-purpose dlsym (which may legitimately return data symbols).

## Implemented

- `REGUESTCALLABLEADDRESS` keeps the canonical guest entry PC separate from the ARM/Thumb state bit.
- Bit 0 of an ELF-style ARM32 function pointer selects Thumb state; the canonical PC has bit 0 cleared.
- A32 targets require word alignment and a 4-byte executable fetch window.
- Thumb targets require halfword alignment and a 2-byte executable fetch window.
- The entire initial instruction fetch window must fit within one mapped guest memory region.
- The mapping must have RE_GUEST_MEM_EXEC and must not have RE_GUEST_MEM_WRITE. This rejects data-only and W+X mappings.
- Failure clears the output structure so stale address/state data cannot escape.
- Host pointers returned internally by `re_guest_memory_resolve` are used only to verify mapping resolution and are never copied into the guest callable result.

## Tests

`tests/test_re_guest_callable_address.c` covers:
- A32 aligned target in RX memory.
- A32 misalignment rejection.
- Thumb state-bit decoding and canonical PC.
- Data-only and W+X permission rejection.
- Null and unmapped pointers.
- Instruction-width boundary crossing.
- Clearing output on failure.

The test is compiled and executed by `tools/run_tests.sh`. The validator is also included in the Android native CMake target.

## Explicit limitations

- This is a validation primitive, not a trampoline allocator or generator.
- It does not prove the full function body is mapped; it checks only the first instruction fetch width.
- It does not validate symbol type. Callers must only use it for known function symbols; do not apply it to data symbols returned by dlsym.
- It does not synchronize against concurrent memory unmap/protection changes. Callers must serialize validation with mapping lifecycle and guest dispatch.
- It does not implement host-to-guest ABI marshalling or native ARM64 call gates.
- No host function pointer is converted to a guest address.
- Constructor execution and original game entry remain disabled.

## Acceptance

- [ ] Source Checks pass on the latest Stage 126D.3 commit.
- [ ] Android ARM64 Native Build passes on the latest Stage 126D.3 commit.
- [ ] Callable address regression suite passes.

## Next

A later slice must define executable trampoline ownership and lifetime, including guest RX allocation, write-then-seal policy, instruction-cache maintenance, ARM/Thumb entry encoding, in-flight call quiescence, and teardown. Only after those rules are implemented and tested may native host services be exposed through guest-callable wrappers.
