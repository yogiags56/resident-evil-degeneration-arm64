# Stage 126C.7 — Borrowed scratch-buffer ownership

## Scope

Make the ownership and retry contract explicit for the caller-provided per-module buffers used by the ELF32 pipeline.

## Buffer inventory

| Buffer | Producer / writer | Consumer | Retry rule |
|---|---|---|---|
| `elf_bytes` | Materialization/session | ELF image, dynamic and link decoders; batch loader | Immutable and alive for entire call; rematerialize if source is invalidated |
| `buffers` | Caller allocates | Batch segment loader | May be partially written on batch failure; clear/rebuild before retry |
| `symbols` | Dynamic link metadata decoder | Provider collector and relocation planner | Re-decode before retry |
| `decoded_relocations` | Dynamic link metadata decoder | Relocation planner | Re-decode before retry |
| `prepared_relocations` | Relocation planner | Batch loader | Rebuild before retry |
| `provider_scratch` | Provider collector | Relocation planner | Rebuild before retry |
| Pipeline workspace | Caller owns | Pipeline only | Pipeline clears it on entry and every failure; exclusive to one in-flight call |
| Public result | Caller owns | Pipeline output | Cleared on pipeline entry/failure; consume only after success |

## Failure boundaries

- Argument, ELF metadata, graph, provider, and relocation failures occur before guest mapping. Workspace is reset, but caller-owned decoder/provider/relocation scratch may already contain partial or complete output.
- Batch failure restores the guest mapping table. Segment buffers and other caller scratch may still have changed and must be discarded or reinitialized.
- Session state remains READY when the pipeline returns an error. A successful pipeline transitions it to LOADED.
- No scratch array or workspace may be shared by concurrent calls when either call can write it.

## Regression coverage

The pipeline test now includes a controlled relocation-planning capacity failure after graph construction and provider collection but before mapping. It verifies that:
- the workspace graph, provider module descriptors, dependency pointers and loaded result are cleared;
- the public result is empty;
- guest memory has no mapped regions;
- the same workspace succeeds after restoring the prepared-relocation capacity.

This complements the existing invalid-root and post-success failure/reuse cases.

## Acceptance

- [ ] Source Checks pass on the deep relocation-failure regression.
- [ ] Android ARM64 Native Build passes on the same code commit.
- [ ] Review confirms every early return in the workspace API uses the reset helper after workspace initialization.
- [ ] Device-side JNI size values are captured separately; compile-only CI is not a runtime measurement.

## Exit criteria

Stage 126C scratch/workspace lifecycle is ready to close only when the above CI gates pass and all failure boundaries are documented. Stage 126D remains a separate implementation milestone: persistent provider/import handles, guest symbol resolution policy, trampoline ownership, reference counting, and teardown must be designed and tested before constructors.
