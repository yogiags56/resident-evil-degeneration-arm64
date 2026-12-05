# Stage 126A — ELF32 loader integration audit

## Status

Audit-only milestone. No loader behavior is changed in this commit. The purpose is to define the integration contract and prevent the existing parser/linker/batch components from being mistaken for a complete Android runtime.

## Repository evidence inspected

- `runtime/guest/re_guest_elf32_pipeline.c` parses every candidate ELF image and dynamic table, builds the root-reachable dependency graph, collects provider symbols, prepares relocations for reachable modules, and submits one dependency-first batch.
- `runtime/guest/re_guest_elf32_batch_loader.c` preflights segment ranges, permissions, guest-memory collisions, and aggregate region capacity before mapping. It snapshots and restores the guest mapping table if a member load fails.
- `runtime/guest/re_guest_module_session.c` materializes and preflights a manifest transactionally. The session owns the materialized ELF byte buffers until release.
- `runtime/guest/re_guest_module_session_load.c` requires the pipeline inventory to match the session manifest and the exact session-owned ELF byte pointers/sizes. It transitions READY to LOADED only after pipeline success.
- `runtime/guest/re_guest_elf32_init.h` exposes constructor-sequence planning, not constructor execution.
- `runtime/guest/re_guest_elf32_boot.h` exposes root-runtime initialization, not game entry execution.

## Confirmed guarantees

1. Candidate module inventory is bounded by the pipeline/module graph limits.
2. Only the root-reachable dependency closure is linked and loaded.
3. Relocation preparation completes before the first guest mapping is attempted.
4. Batch segment ranges are checked against active guest regions and against each other before mapping.
5. A failed batch restores the guest mapping table.
6. The session handoff rejects reordered or substituted ELF buffers by checking manifest order, SONAME, pointer identity, and byte size.
7. Unsupported relocation and dynamic-linker features remain fail-closed rather than silently delegated to the host linker.

## Integration risks that remain open

### A. Scratch sizing and stack footprint
The pipeline currently builds a large result object and several bounded work arrays locally. The session-load adapter also creates a full pipeline result on its stack before publishing it. Before using this path from Android JNI or a runtime worker, measure `sizeof(REGUESTELF32PIPELINERESULT)`, worst-case call-stack usage, and all caller-owned per-module workspaces on the actual Android ABI. Move large transient objects to an explicitly owned runtime workspace if the measured stack budget is not safe. Do not guess based on host ABI measurements.

### B. Segment-buffer ownership and rollback
The batch loader restores the guest mapping table on failure, but its public contract explicitly says borrowed segment buffers may have changed and must be discarded or reinitialized before retry. The runtime coordinator must own those buffers, track their generation/state, and never expose a partially loaded image after a failed batch.

### C. Manifest and pipeline inventory lifetime
The session owns materialized ELF byte buffers. Pipeline module descriptors, segment buffers, symbol arrays, decoded relocation arrays, prepared relocation arrays, provider scratch, and the result object remain caller-owned. The coordinator must keep every borrowed pointer alive for the full operation and must not release the session before all consumers have stopped using its ELF bytes.

### D. Provider/import lifetime
The pipeline collects provider symbol records for relocation preparation, but the current session-load interface does not establish a persistent guest dlopen catalog, import trampoline table, handle ownership, or teardown policy. Runtime imports and guest-callable ARM32 entry stubs require a separate explicit lifecycle and ABI audit.

### E. Constructor and entry gates
Constructor sequence generation and root runtime initialization are separate components. There is no evidence here that constructors have executed successfully, that all guest imports are callable, or that the original game entry point has run. Keep game entry execution disabled until the coordinator has verified every prerequisite and has a defined rollback/teardown path.

### F. Android dependency resolution
The latest Android ARM64 workflow reached the app build step but failed because Maven Central returned HTTP 429 for multiple unrelated artifacts. SDK/NDK provisioning, Gradle installation, XZ verification, and Android ARM64 liblzma compilation passed in that run. This is an external dependency-fetch failure, not a source compile verdict. The previous Android build at commit `13b3f72a3d0c5f154806abff212392d8f2811e87` passed.

## Stage 126 acceptance gates

- Add a host-side size report/test for all pipeline result, graph, batch, session, and workspace structures; include 32-bit and 64-bit host results where available.
- Define one runtime-owned workspace structure with explicit capacities and lifetime rules; avoid large unbounded stack allocations in JNI entry paths.
- Add regression tests for batch failure after at least one successful module map, verifying mapping-table restoration and documenting/reinitializing mutated borrowed buffers.
- Add session-load tests for READY/LOADED state transitions, manifest-order mismatch, pointer substitution, retry after failure, and release ordering.
- Define provider/import ownership and teardown before implementing constructor execution or root entry.
- Keep the runtime fail-closed for unverified ARM EABI relocation classes, symbol versions, TLS, IFUNC, lazy PLT, and Bionic namespace semantics.

## Next implementation slice

Stage 126B should begin with the structure-size/workspace audit and session-load lifecycle tests. Do not start game entry execution or label the project playable as part of this audit.
