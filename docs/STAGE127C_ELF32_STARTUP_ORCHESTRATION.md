# Stage 127C — ELF32 load-to-constructor orchestration

## Scope

Add an explicit orchestration API that joins the already-tested ELF32 dependency pipeline, constructor-sequence builder, return trampoline binding, and bounded constructor executor.

## API

`re_guest_elf32_load_and_run_constructors` performs these steps in order:

1. Load the root-reachable ELF32 dependency closure using the existing pipeline.
2. Build the dependency-first constructor list from relocated guest metadata.
3. Bind the reserved guest return trampoline.
4. Execute the constructor list using the existing per-constructor instruction budget.

Stage-specific statuses and failure indices are returned in a single startup result.

## Failure and ownership semantics

- Pipeline load failures follow the pipeline's guest mapping rollback behavior.
- Constructor sequence, trampoline binding, or execution failures happen after successful load; mappings remain available for diagnosis/recovery.
- Constructor side effects are not rolled back.
- All caller buffers and workspace remain caller-owned and must remain alive for the call.
- The caller must provide an initialized import table with a free trampoline slot and a mapped RW guest stack.
- No automatic game entry, Android Bionic initialization, TLS, JNI, or original game boot is added.

## Regression coverage

The host test suite now compiles a dedicated startup orchestration test target using the existing two-module ELF fixture. The new test checks that a pipeline failure is propagated and no constructor return handler is invoked. The Android CMake target includes the new orchestration source.

## Acceptance

- [ ] Host test suite passes, including the startup orchestration target.
- [ ] Android ARM64 native build passes.
- [ ] No claim of original game boot or playability is made.
