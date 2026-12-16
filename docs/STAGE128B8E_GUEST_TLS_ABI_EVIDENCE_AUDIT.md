# Stage 128B.8E — guest TLS ABI evidence audit

## Result: ABI selection remains blocked

This stage reviews the original-binary evidence retained in the repository before assigning any meaning to the opaque guest Thread Pointer. The available evidence is not sufficient to select TPIDRURO, TPIDRURW, a Linux TLS variant, or a compiler-generated TLS access convention. No such selection is made.

## Verified source facts

The committed Stage 97 report records the original APK and distinguishes the two executable formats:

- `assets/biohazard.s3e` is an LZMA-alone-compressed XE3U game image. It is not ELF.
- `lib/armeabi/libjirobiodg.so` is a separate ELF32 little-endian ARM EABI5 shared object.
- The original APK and proprietary payloads are deliberately excluded from Git. The reports contain hashes and derived metadata, not the original ELF bytes.

The Stage 123O manifest records the shared object's dynamic relocation inventory:

- 4,057 dynamic relocations: 3,920 `R_ARM_RELATIVE`, 135 `R_ARM_JUMP_SLOT`, and 2 `R_ARM_ABS32`.
- No `R_ARM_TLS_*` relocation type appears in this recorded dynamic-relocation inventory.
- The relocation-backed undefined-symbol list includes `pthread_key_create`, `pthread_getspecific`, and `pthread_setspecific`.

These facts establish that pthread key-based TLS APIs are imported by the DSO and that the recorded dynamic relocation set contains no ARM TLS relocation types. They do **not** prove that the DSO has no `PT_TLS` segment, no `STT_TLS` symbol, or no direct thread-pointer access in machine code. The Stage 123O manifest does not preserve the program-header TLS fields, full dynamic-symbol type inventory, or TLS-related disassembly.

## Evidence still required

The following must be extracted from the exact hash-pinned original payload before selecting a guest TP register convention:

1. Full ELF program-header table, including explicit confirmation of whether `PT_TLS` is present and its `p_vaddr`, `p_filesz`, `p_memsz`, and `p_align`.
2. Full dynamic symbol table with symbol type, binding, visibility, section index, value, and size; explicitly enumerate every `STT_TLS` symbol.
3. Full dynamic relocation table with relocation type and symbol for every record, independently checking the Stage 123O summary.
4. ARM/Thumb disassembly of functions using TLS-related imports and any compiler-generated thread-pointer access sequence. Identify coprocessor/system-register operations and their surrounding control flow.
5. The same relevant analysis for the XE3U game image, because the game's main code is not the ELF shared object. Its format and instruction/fixup model must be handled separately.
6. Correlation with the exact guest OS/Bionic ABI version and the original thread creation/runtime implementation.

## Safe conclusions for current code

- Keep `guest_thread_pointer` opaque and 32-bit.
- Keep it per guest context; never store it in host TLS or host TPIDR registers.
- Keep the Stage 128B.8D DTV binding as bookkeeping only.
- Do not implement TPIDR instruction semantics or change the interpreter's system-register behavior based on assumptions.
- The presence of pthread key APIs is not a reason to map the guest TP to the host TP or to replace pthread key semantics with a guessed compiler TLS model.

## Exit criteria

Stage 128B.8E is an evidence audit and is **not ABI-certified**. It can be closed only when the exact original ELF and XE3U-derived code are available to the audit workflow and the program-header, symbol, relocation, and instruction-sequence evidence above has been recorded with source hashes.

Until then, Stage 128B.8F (TLS access emulation) and any scheduler integration that depends on a TP register convention must remain gated. The current host tests and Android ARM64 build validate the bookkeeping implementation, not the original game's TLS ABI or game boot.

## Reproducible ELF evidence collection

A hash-pinned evidence collector is available at `tools/audit_guest_tls_abi.sh`. It refuses to proceed unless the supplied binary matches the recorded original DSO SHA-256:

```sh
bash tools/audit_guest_tls_abi.sh \
  /path/to/libjirobiodg.so \
  ce6c9f6f7339f226c1f060744ddb89d7b187d01a8b20571cd417896bf4c4fcf0 \
  build/tls-abi-audit
```

The collector writes the ELF header, program headers, section headers, dynamic section, dynamic symbols, dynamic relocations, full ARM disassembly, and a searchable candidate index. The index is a triage aid, not an ABI verdict; the full outputs must be reviewed. In particular, a lack of grep hits does not prove the absence of a TLS segment or instruction sequence.

This tool audits only the supplied ELF DSO. The compressed XE3U payload requires its own verified extraction/decompression and code-format-aware analysis. The collector has been added to the repository but has not been run against the proprietary original binary in this workspace, and no audit findings are inferred from its creation.

## Verified donor APK supplied for this audit

A user-supplied donor APK was inspected locally (the APK itself is not committed to this repository).

- APK: `Resident Evil Degeneration by JawaDroidNew.apk`
- APK size: 20,001,777 bytes
- APK SHA-256: `6654b4af083a899b5c75de92a66b485435b3ce6ac65afbe96082d5ede4eb23d2`
- Embedded DSO: `lib/armeabi/libjirobiodg.so`, 431,528 bytes
- Embedded DSO SHA-256: `ce6c9f6f7339f226c1f060744ddb89d7b187d01a8b20571cd417896bf4c4fcf0`

The embedded DSO hash exactly matches the expected hash already recorded by the repository's TLS audit procedure. This gives us the exact ELF input needed for reproducible follow-up analysis.

### Direct ELF findings from the supplied APK

The embedded DSO was inspected with GNU `readelf` and `objdump`:

- ELF32, little-endian, ARM, EABI5, shared object, stripped.
- Five program headers; **no `PT_TLS` program header** is present.
- No `STT_TLS` entries were found in the dynamic symbol table.
- Relocation inventory: 3,920 `R_ARM_RELATIVE`, 135 `R_ARM_JUMP_SLOT`, and 2 `R_ARM_ABS32` (4,057 total across `.rel.dyn` and `.rel.plt`); no `R_ARM_TLS_*` relocation appears.
- `objdump -d` produced no `MRC`/`MCR` instruction matches in this DSO.
- Dynamic imports include `pthread_key_create`, `pthread_getspecific`, `pthread_setspecific`, and `pthread_self`.

These findings are conclusive for this exact shared object and its inspected ELF metadata. They are **not** proof that the XE3U game image has no TLS-related behavior. In particular, the lack of MRC/MCR in the DSO does not establish the game's thread-pointer convention.

### Other payloads present in the APK

- `assets/biohazard.s3e`: 673,661-byte LZMA-alone stream. It decompresses to 1,660,600 bytes beginning with the `XE3U` signature. Decompressed payload SHA-256: `66b4987fbc419be8b4c91e0d0ee1f57fd8cb40771ee92ee7c38658b799fb5e5fd`.
- `assets/main.dz`: 14,552,804 bytes, begins with `DTRZ/`, and contains the game resource archive (language data and level/resource group names).
- `assets/app.icf`: reports game build number `196016`, app version `1.00.03`, and identifies `biohazard.s3e` as the game executable.

### Stage 128B.8E status update

The ELF DSO portion of the audit is now evidence-backed and can be marked complete for this exact hash. The broader game TLS ABI audit remains **partially blocked** until the XE3U payload's executable sections, code/fixup format, and thread-related instruction sequences are mapped and analyzed. Do not infer a TPIDR convention from the DSO-only findings.


# Stage 128B.8E — original TLS and thread-storage evidence

## Source inputs and hashes

- Donor APK SHA-256: `6654b4af083a899b5c75de92a66b485435b3ce6ac65afbe96082d5ede4eb23d2`.
- Embedded `lib/armeabi/libjirobiodg.so` SHA-256: `ce6c9f6f7339f226c1f060744ddb89d7b187d01a8b20571cd417896bf4c4fcf0`.
- Decoded `assets/biohazard.s3e` SHA-256: `66b4987fbc419be8b4c91e0d0ee1f57fd8cb40771ee92ee7c38658b799fb5e5fd`.
- XE3U code+initialized-data blob SHA-256: `5fc9a53a90895eff456181357806f27b7566e7841df87328b6459c1715e79006`.

## ELF DSO findings

The exact embedded DSO was inspected using GNU readelf 2.44 and LLVM objdump:

- ELF32, little-endian, EM_ARM, ET_DYN, EABI5.
- Five program headers: ARM_EXIDX, two LOAD, DYNAMIC, GNU_STACK. No PT_TLS.
- No STT_TLS entry in the dynamic symbol table.
- 4,057 dynamic relocations: 3,920 R_ARM_RELATIVE, 135 R_ARM_JUMP_SLOT, 2 R_ARM_ABS32. No R_ARM_TLS_* relocation.
- Imported pthread APIs include key_create, getspecific, setspecific, key_delete, create, join, self, mutex and condition-variable operations.
- The .text disassembly in Thumb mode shows one call to pthread_key_create at 0x34838, one to pthread_key_delete at 0x3481a, 24 calls each to pthread_getspecific and pthread_setspecific, one pthread_create at 0x4395e, and one pthread_join at 0x44e78. The key value is loaded from a shared data object at offset +0x30; per-thread values are allocated as guest/DSO heap objects and stored through pthread_setspecific. This is evidence of POSIX key-based per-thread storage in the DSO, not ELF PT_TLS.
- pthread mutex and condition-variable imports are also called from the DSO. They imply real synchronization/thread integration requirements beyond the key-value store.
- A whole-section ARM-mode disassembly produces false coprocessor decodes in Thumb code/data; it must not be used as proof of TPIDR access. Targeted byte-pattern scans for the ARM CP15 TPIDR family (c13,c0,op2 2/3/4) did not find a match in this exact DSO.

## XE3U findings

The supplied `biohazard.s3e` LZMA-alone stream decodes to a 1,660,600-byte XE3U image. Header and fixup validation matches Stage 97:

- 227 API symbol names.
- 36,377 internal relocation records.
- 0 ARM external relocations and 238 Thumb external relocations.
- The code+initialized-data blob is 1,509,476 bytes and matches the hash above.
- The API symbol table contains `eglReleaseThread` but no `pthread_*`, `s3eThread*`, or TLS-specific import names.
- The code blob's declared data area begins at image offset `0x16c018`; disassembly of the tail beyond that boundary is data, not reliable instruction evidence. Candidate coprocessor decodes in this tail are not treated as code.
- Targeted ARM CP15 TPIDR byte-pattern scans of the code blob did not find c13/c0/op2 2, 3, or 4 encodings. This is a bounded static scan, not proof that no thread-related behavior exists.

## Conclusions and limits

For these exact inputs, there is no ELF TLS segment, no dynamic TLS symbol, and no ARM TLS relocation in the native DSO. The DSO demonstrably uses pthread keys for per-thread storage and pthread create/join/mutex/condition APIs. The XE3U import table does not directly import pthread APIs.

Do not invent TPIDRURO/TPIDRURW semantics from these findings. Keep the guest Thread Pointer opaque. The immediate runtime requirement evidenced by this DSO is a guest pthread-key API model plus thread and synchronization lifecycle support; this is separate from compiler TLS access emulation.

The DSO findings are closed for the exact SHA-256 above. Full runtime thread ABI certification remains open until the original Bionic/pthread ABI and the DSO's thread creation/callback behavior are reconciled with the guest execution model.


## Stage 128B.8F — pthread key thread-storage semantics

The guest pthread-key model now preserves values for active keys without destructors during destructor scans. Values for deleted keys are discarded when encountered. A dedicated thread-clear API discards all per-thread key values at guest thread teardown; it does not invoke callbacks. The guest thread context initializes its pthread-key storage during context initialization.

The destructor interface still returns one guest callback address and value at a time. The runtime must execute that guest callback and repeat scans according to the target pthread ABI's destructor-iteration limit. This commit does not claim complete POSIX destructor iteration or pthread lifecycle integration.

Host regression coverage was extended for no-destructor value retention and explicit thread teardown cleanup. CI for these latest commits has not yet been observed; do not mark the host suite or Android build as passing until their workflow runs complete successfully.
