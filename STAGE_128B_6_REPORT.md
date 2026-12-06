# Stage 128B.6 — ARM Linux TLS ABI Layout Audit

Status: research/design checkpoint; no production ABI behavior is claimed as implemented.

## Objective

Define the guest-side AArch32 Linux ELF TLS contract before adding an ABI-visible DTV, thread pointer (TP), or `__tls_get_addr` resolver. The Android process is AArch64, but the guest executable is ARM32: guest TLS addresses and data structures must follow the guest ABI, not the host Bionic/AArch64 layout.

## Evidence reviewed

1. ARM-software ABI Addenda32, section 4.3, “Linux for Arm TLS addressing”:
   https://github.com/ARM-software/abi-aa/blob/main/addenda32/addenda32.rst
2. Android Bionic ELF TLS design notes:
   https://android.googlesource.com/platform/bionic/+/master/docs/elf-tls.md
3. System V AArch64 ABI TLS section (host reference only; not a guest layout specification):
   https://github.com/ARM-software/abi-aa/blob/main/sysvabi64/sysvabi64.rst

## Confirmed AArch32 Linux ABI facts

- The most general TLS address calculation is `(tp[0])[module_index] + module_offset`.
- The main executable has TLS module index 1; DTV index 0 is reserved for runtime use.
- General Dynamic access passes the address of a two-word GOT descriptor to `__tls_get_addr`.
- The descriptor is represented by ARM TLS relocations `R_ARM_TLS_DTPMOD32` and `R_ARM_TLS_DTPOFF32`.
- The returned address identifies the TLS variable, i.e. the module TLS block plus the module-relative offset.
- Local Dynamic access uses a module descriptor with a zero second word and applies the local TLS offset separately.

These facts define the ABI-facing contract. They do not establish that this particular game binary uses every model.

## Host/guest separation

- Host pointer width is 64-bit; guest pointer/address width remains 32-bit.
- Do not cast guest DTV entries to host pointers.
- Keep guest virtual addresses as checked `uint32_t` values; resolve them through the guest memory map.
- Do not reuse AArch64 Bionic's TCB/DTV layout, slot width, TP register convention, or generation representation as AArch32 guest ABI facts.
- Bionic is the host thread implementation only. The emulated guest TP and DTV are separate runtime state.

## Current implementation gap

The current `REGUESTTLSDTV` is a bounded metadata array containing module ID, guest base, TP, block size, and active flag. It is not yet an ABI memory image:
- no guest-visible DTV slot 0 generation record;
- no guest-visible pointer table indexed by module ID;
- no guest TCB/TP memory layout;
- no resolver accepting an AArch32 `tls_index` descriptor;
- no relocation-to-resolver integration for `R_ARM_TLS_DTPMOD32` / `R_ARM_TLS_DTPOFF32`.

The existing per-thread arena allocator is infrastructure, not proof of ABI compatibility.

## Required binary evidence before choosing the final layout

Audit the actual donor executable and all relevant ARM32 shared objects:
1. ELF class, machine, endianness, ABI flags and interpreter.
2. Every `PT_TLS` header: `p_vaddr`, `p_filesz`, `p_memsz`, `p_align`.
3. Dynamic relocation tables for `R_ARM_TLS_*` entries.
4. GOT TLS descriptor pairs and symbol/module association.
5. Disassembly around TLS access sequences, including calls to `__tls_get_addr` or `___tls_get_addr`.
6. Whether TLS is present in the main executable, DSOs, or both.
7. Evidence of static TLS models (LE/IE) as well as dynamic models (GD/LD).

Do not infer the game's TLS model from its Android package or from the host device ABI.

## Stage 128B.7 implementation gate

Only after the binary audit:
- define an explicit guest AArch32 TCB and DTV memory structure using fixed-width fields;
- reserve guest DTV slot 0 for the runtime generation/metadata contract;
- expose module slots as guest 32-bit addresses, with zero meaning not allocated;
- implement checked module-relative offset resolution;
- implement the guest resolver contract for the observed relocation/call sequence;
- ensure lazy allocation is per guest thread and transactional on failure;
- add tests for module index 1, reserved slot 0, multiple modules, independent threads, generation changes, invalid offsets, overflow, and allocation failure;
- add relocation and instruction-sequence fixtures derived from the donor binary (or synthetic ELF fixtures where proprietary assets cannot be committed).

## Acceptance criteria

- No host pointer leaks into guest-visible 32-bit memory.
- The resolver returns the same guest address as the independent formula `DTV[module] + offset`.
- Every address range is checked against guest memory mappings.
- TLS initialization copies `p_filesz` and zero-fills through `p_memsz`.
- A failed allocation leaves the DTV and guest memory map unchanged.
- Host Android ARM64 build and host tests pass.
- Runtime claims remain separate from actual game-startup validation.

## Decision

Stage 128B.6 is an ABI research/design audit only. Do not merge an invented TCB layout or wire a speculative `__tls_get_addr` implementation. Proceed to Stage 128B.7 only when donor-binary evidence is available and recorded.
