# Stage 126D.2 — ELF32 export and import policy

## Existing behavior audited

- The ELF32 provider collector exports only defined GLOBAL/WEAK symbols with DEFAULT/PROTECTED visibility.
- Provider order is preserved; the symbol resolver prefers a single strong definition, rejects multiple strong definitions as ambiguous, and uses the first matching weak definition only when no strong definition exists.
- SHN_ABS values are not rebased. Ordinary section-backed symbols receive the module load bias.
- The relocation planner rejects TLS and GNU IFUNC relocation targets, reserved section indices such as SHN_COMMON, and GNU symbol-version dynamic tags before producing relocation output.
- The resolver can compare explicit version names and provider SONAMEs, but the current ELF32 decoder/adapter does not decode GNU version tables into those request fields.

## Changes in this slice

- Provider collection now emits only ELF symbol types supported by the current runtime policy: STT_NOTYPE, STT_OBJECT and STT_FUNC.
- Unsupported types, including STT_TLS, STT_GNU_IFUNC, STT_SECTION, STT_FILE and unknown types, are not exported.
- Reserved section indices (except SHN_ABS) are excluded from provider exports; SHN_COMMON is not treated as an ordinary load-biased definition.
- Both the provider count pass and emission pass use the same eligibility filter, preventing count/output divergence.
- Every decoded symbol name is checked for a NUL terminator within the fixed ELF32 symbol-name buffer before it can be published.
- Regression coverage verifies IFUNC, COMMON and FILE symbols are excluded, unterminated names fail with E_SYMBOL, output remains unchanged on failure, and the existing strong/weak/ABS/load-bias rules remain intact.

## GNU symbol version boundary

GNU symbol version metadata is not implemented. The current relocation planner detects DT_VERSYM, DT_VERDEF, DT_VERDEFNUM, DT_VERNEED and DT_VERNEEDNUM and rejects the relocation plan with the unsupported status. This is intentional: a versioned import must not be silently resolved as an unversioned name. The symbol resolver's explicit version matching remains useful for already-verified caller-supplied providers, but it does not parse ELF version indices or version requirement chains.

## Safety policy

- Do not fall back to host process symbols.
- Do not convert native host function pointers into guest addresses.
- Do not resolve a missing strong import to zero.
- An unresolved weak data/function relocation may follow the existing ABI policy only for relocation types already explicitly supported; weak branch relocations remain rejected.
- Provider and symbol storage remains borrowed and must outlive active handles and in-flight calls.
- Unsupported relocation classes, TLS, IFUNC, COMMON allocation, GNU versions and incomplete dependency scope remain fail-closed.

## Acceptance

- [ ] Source Checks pass on the latest Stage 126D.2 commit.
- [ ] Android ARM64 Native Build passes on the same commit.
- [ ] Provider collection regression verifies symbol eligibility and bounded names.
- [ ] Symbol resolver regression verifies strong/weak precedence, ambiguity, version/library matching and atomic batch failure.
- [ ] Relocation planner regression verifies GNU version tags and unsupported symbol classes are rejected.
- [ ] No constructor or game entry execution is enabled by this stage.

## Next

Stage 126D.3 audits guest trampoline and callable-address ownership. It must establish how an ARM32 guest call target is represented and validated, how ARM/Thumb state is preserved, and how any generated bridge code is allocated, synchronized, and reclaimed. Do not use host function pointers as guest callable addresses.
