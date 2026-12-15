# Stage 128B.6B — Local ARM TLS binary evidence audit

## Goal

Provide a repeatable, read-only local audit of the original Android APK and its ELF32 ARM shared objects before choosing the guest AArch32 TLS ABI implementation.

This stage is a tooling and evidence checkpoint. It does not implement TCB/DTV guest memory, `__tls_get_addr`, thread-pointer switching, or original game startup.

## New tool

`tools/guest_arm_tls_binary_audit.py`

The tool accepts:
- a standalone ELF file; or
- an APK/ZIP and scans native objects under `lib/**/*.so`.

For each ELF object it records:
- SHA-256 and byte size;
- ELF class, byte order, type and machine from `readelf -hW`;
- ARM EABI attributes from `readelf -AW` (when present), including parsed `Tag_*` name/value records;
- ELF note records from `readelf -nW` (when present), including parsed GNU Build ID values;
- every program-header row whose type is `TLS` from `readelf -lW`;
- ARM TLS relocation rows from `readelf -rW`;
- TLS/resolver symbol rows from `readelf -sW`;
- direct `DT_NEEDED` entries and TLS-related dynamic tags from `readelf -dW`;
- tool path and version used to obtain the evidence.

It uses argument arrays (no shell), is read-only, does not execute the input, does not alter the APK, and writes only a derived JSON report when requested. It can also enforce the expected APK and selected DSO SHA-256 values so that evidence is tied to the exact donor binary rather than a similarly named replacement.

## Windows usage

Use the `llvm-readelf.exe` supplied by the Android NDK. Example PowerShell invocation:

```powershell
$ReadElf = "$env:ANDROID_NDK_HOME\toolchains\llvm\prebuilt\windows-x86_64\bin\llvm-readelf.exe"
python tools\guest_arm_tls_binary_audit.py "C:\Research\Resident Evil Degeneration.apk" --readelf $ReadElf --expected-input-sha256 6654b4af083a899b5c75de92a66b485435b3ce6ac65afbe96082d5ede4eb23d2 --json reports\LOCAL_TLS_AUDIT.json
```

To audit only the known original DSO:

```powershell
python tools\guest_arm_tls_binary_audit.py "C:\Research\Resident Evil Degeneration.apk" --readelf $ReadElf --member lib/armeabi/libjirobiodg.so --expected-input-sha256 6654b4af083a899b5c75de92a66b485435b3ce6ac65afbe96082d5ede4eb23d2 --expected-object-sha256 ce6c9f6f7339f226c1f060744ddb89d7b187d01a8b20571cd417896bf4c4fcf0 --require-elf32-arm --json reports\LIBJIROBIODG_TLS_AUDIT.json
```

For a standalone DSO:

```powershell
python tools\guest_arm_tls_binary_audit.py "C:\Research\libjirobiodg.so" --readelf $ReadElf --expected-object-sha256 ce6c9f6f7339f226c1f060744ddb89d7b187d01a8b20571cd417896bf4c4fcf0 --json reports\LIBJIROBIODG_TLS_AUDIT.json
```

Keep the APK, extracted ELF files and generated local reports out of Git. The original commercial APK is not included in this repository.

## PT_TLS and STT_TLS structural cross-validation

Stage 128B.7D parses the PT_TLS program-header columns into numeric offset, virtual/physical address, file size, memory size and alignment fields. It also parses defined and undefined STT_TLS symbol rows and reports a separate cross-validation status:

- `consistent`: all inspected rows parsed and no implemented structural inconsistency was found;
- `incomplete`: at least one row could not be parsed or multiple PT_TLS rows prevent the current single-segment symbol-extent check;
- `inconsistent`: a checked invariant failed, including p_filesz greater than p_memsz, invalid non-power-of-two p_align, a defined TLS symbol extending beyond the segment's p_memsz, or a defined STT_TLS symbol with no PT_TLS segment.

This is a structural sanity check, not a complete ELF ABI validator. Symbol values and sizes are checked against the PT_TLS memory extent as reported by the ELF symbol table; the audit does not infer a TLS variant, TCB/DTV layout, or Thread Pointer convention. Undefined TLS symbols are retained as imports and are not treated as definitions in the segment.

## Additional ARM identity evidence

Stages 128B.7A and 128B.7B extend the report with raw ARM attributes and ELF note output, plus structured `arm_attribute_tags` and `gnu_build_ids` fields. These records help distinguish CPU/ABI attributes and identify a donor by GNU Build ID when present. They are identity and compatibility evidence only: they do not establish the TLS variant, TCB layout, or Thread Pointer convention.

## Existing binary evidence — what is and is not established

Stage 97 recorded the user-supplied APK SHA-256 as:

`6654b4af083a899b5c75de92a66b485435b3ce6ac65afbe96082d5ede4eb23d2`

It also recorded the original `lib/armeabi/libjirobiodg.so` as ELF32 little-endian EM_ARM ET_DYN EABI5, size 431,528 bytes, SHA-256:

`ce6c9f6f7339f226c1f060744ddb89d7b187d01a8b20571cd417896bf4c4fcf0`

Stage 123O reported 4,057 dynamic relocations in that DSO:
- 3,920 `R_ARM_RELATIVE`;
- 135 `R_ARM_JUMP_SLOT`;
- 2 `R_ARM_ABS32`.

The published manifest does not contain a PT_TLS program-header inventory and does not claim a TLS access model. Although the summarized relocation classes contain no `R_ARM_TLS_*` entries, the missing program-header audit means we should not yet record a complete "no TLS" conclusion for the DSO. Run this new tool against the exact APK hash (or its DSO hash) to capture and preserve the missing evidence.

The original game executable at `assets/biohazard.s3e` is an LZMA-alone-compressed XE3U image, not an ELF. This tool intentionally does not parse it as ELF. Game-code TLS callsites, if relevant to the S3E runtime, require a separate XE3U code/fixup analysis path. Do not confuse the DSO's ELF relocations with XE3U's proprietary fixup table.

## ABI interpretation guardrails

The Arm ABI Addenda32 2025Q4, section 4.3, defines the Linux-on-Arm TLS addressing contract. The most general address calculation is `(tp[0])[GOT_S[0]] + GOT_S[1]`; the application module uses DTV index 1 and index 0 is reserved for the run-time system. The general dynamic model passes the address of the GOT pair to `__tls_get_addr`; the ABI also describes local-dynamic, initial-exec and local-exec models.

The audit therefore must check more than `R_ARM_TLS_DTPMOD32` and `R_ARM_TLS_DTPOFF32`. Inventory the dynamic relocations `R_ARM_TLS_DESC`, `R_ARM_TLS_DTPMOD32`, `R_ARM_TLS_DTPOFF32`, and `R_ARM_TLS_TPOFF32`; static-model relocations `R_ARM_TLS_GD32`, `R_ARM_TLS_LDM32`, `R_ARM_TLS_LDO32`, `R_ARM_TLS_IE32`, `R_ARM_TLS_LE32`, `R_ARM_TLS_LDO12`, `R_ARM_TLS_LE12`, and `R_ARM_TLS_IE12GP`; and experimental TLSDESC sequence forms `R_ARM_TLS_GOTDESC`, `R_ARM_TLS_CALL`, `R_ARM_TLS_DESCSEQ`, `R_ARM_THM_TLS_CALL`, `R_ARM_THM_TLS_DESCSEQ16`, and `R_ARM_THM_TLS_DESCSEQ32`. The auditor recognizes both `R_ARM_TLS_*` and `R_ARM_THM_TLS_*` spellings. It also records `PT_TLS`, `STT_TLS`, and disassembly/calls around both resolver spellings.

References:
- Arm, [AAELF32 — ELF for the Arm Architecture, section 5.6.1.9, Relocations for thread-local storage](https://github.com/ARM-software/abi-aa/blob/main/aaelf32/aaelf32.rst)
- Arm, [Addenda32 2025Q4, section 4.3, Linux for Arm TLS addressing](https://github.com/ARM-software/abi-aa/blob/main/addenda32/addenda32.rst)
- Android Bionic, [ELF TLS notes](https://android.googlesource.com/platform/bionic/+/master/docs/elf-tls.md)

Android Bionic ELF TLS notes are useful host-implementation context, but the guest memory layout and relocation semantics must remain the Linux AArch32 contract, not an assumed copy of the AArch64 host's internal Bionic TCB.

## Acceptance

- Unit tests cover PT_TLS and ARM TLS relocation reporting.
- PT_TLS numeric metadata and STT_TLS definitions are cross-validated, including negative tests for inconsistent segment/symbol metadata.
- ARM attributes and ELF notes/build-ID evidence are preserved when available.
- APK member scanning excludes non-ELF game assets such as `biohazard.s3e`.
- No source or binary is executed during the audit.
- Expected APK SHA-256 and expected selected DSO SHA-256 checks pass.
- The selected DSO is verified as ELF32 with e_machine=ARM when using --require-elf32-arm.
- A real report is generated locally from the exact hash-pinned donor APK before Stage 128B.7 is designed.
- The actual game TLS access model remains marked unknown until the ELF and XE3U paths are audited where applicable.
