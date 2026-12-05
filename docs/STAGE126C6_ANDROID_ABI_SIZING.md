# Stage 126C.6 — Android ARM64 ABI sizing

## Goal

Record the actual structure sizes under the Android ARM64 compiler/runtime ABI instead of treating host-ABI diagnostics as representative of the target.

## Changes

- The native JNI probe now includes the pipeline/session type definitions and appends an ABI-size line to its returned diagnostic report.
- Reported values: pointer width, `REGUESTELF32PIPELINERESULT`, `REGUESTELF32PIPELINEWORKSPACE`, `REGUESTELF32MODULEGRAPH`, `REGUESTMODULESESSION`, and `REGUESTMODULEMANIFEST`.
- The host diagnostic's workspace line now uses a normal newline escape so each field is emitted on its own line.

## Evidence and limits

- The Android ARM64 workflow compiles the JNI probe with the NDK target, which verifies the target-side type definitions and format arguments compile.
- The numeric ARM64 values are emitted only when the app invokes `nativeProbe` on an ARM64 device/emulator. CI compilation alone does not execute this JNI method and therefore does not provide the numbers.
- The diagnostic measures structure sizes, not peak stack usage, allocator overhead, or worst-case concurrent memory.
- Workspace ownership remains exclusive per in-flight load. It is not reentrant or thread-safe.
- Caller-owned segment, symbol, relocation, and provider scratch buffers remain outside the workspace and must be reset/discarded after a failed load as documented by the session API.

## Acceptance

- [ ] Source Checks pass on the diagnostic changes.
- [ ] Android ARM64 Native Build passes on the same code commit.
- [ ] Run the native probe on an ARM64 Android device/emulator and capture the ABI-size line.
- [ ] Compare the target workspace size with the host diagnostic; do not infer runtime stack safety from sizeof alone.

## Next

Stage 126C.7 should inventory the caller-owned scratch buffers by module and establish an explicit generation/reset contract for retry. Stage 126D remains blocked until provider/import ownership, handles, trampolines, and teardown are audited.
