# Stage 126C.4 — Caller-owned workspace lifecycle

## Status

Core implementation and regression coverage are committed; latest hardening changes are awaiting CI. The last fully validated code baseline is commit `6e5e7d36e455973b018ca67943997108c3978b51`, where Source Checks and Android ARM64 Native Build both passed. The additional session rollback test is committed separately and must pass CI before this slice is accepted.

## Scope

This stage validates reuse of `REGUESTELF32PIPELINEWORKSPACE` across calls and ensures the session adapter does not publish a loaded state after a failed pipeline.

## Implemented coverage

- The pipeline workspace is reset at entry: pending result, module descriptors, dependency-name arrays, provider modules, batch items, load requests, and loaded batch result are cleared.
- Every pipeline failure path now clears the complete caller-owned workspace before returning, including failures after metadata/provider/graph scratch has been populated.
- The pipeline regression checks that a failure after a successful load clears graph counts, SONAME/dependency pointers, provider records, batch pointers, request pointers, and published result state.
- The pipeline test first calls the workspace API with an invalid root, checks that output/workspace state is empty and guest memory remains unmapped, then calls it with a valid root using the same workspace.
- The session test invokes the caller-owned workspace API with an inventory that matches the session but intentionally lacks segment buffers. This reaches a controlled pipeline failure, then asserts:
  - the session remains `READY`;
  - workspace pending/loaded state is empty;
  - the public pipeline result is empty;
  - guest memory has no mapped regions.

## Contract and limitations

- A failed batch restores the guest mapping table. Borrowed segment/symbol/relocation scratch buffers may still have been mutated and must be discarded or reinitialized before retry; the workspace reset does not reset caller-owned module buffers.
- The compatibility API still allocates a temporary workspace. Repeated-load callers should use `re_guest_module_session_load_with_workspace`.
- A successful session load transitions to `LOADED`; this API still does not execute constructors, initialize the guest CPU, or enter the game.
- The session loader requires exact manifest order, SONAME, ELF buffer pointer identity, and size.
- This stage does not claim complete ARM EABI relocation coverage, provider/import lifecycle completion, Android device validation, or original game boot.

## Validation gates

- [ ] Source Checks pass on the latest commit containing full workspace reset and reset-field assertions.
- [ ] Android ARM64 Native Build passes on the same latest code commit.
- [ ] Review host test output for failure-to-success workspace reuse.
- [ ] Review session failure path for READY state preservation and zero mapped guest regions.

## Next stage

After these gates pass, Stage 126C.5 should audit borrowed scratch-buffer generations and explicit reset/reinitialization requirements. Provider/import ownership and teardown remain separate blockers before constructor execution.
