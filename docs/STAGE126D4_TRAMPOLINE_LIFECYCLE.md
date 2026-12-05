# Stage 126D.4 — Trampoline lifecycle contract

## Scope

This stage adds a backend-driven lifecycle primitive for publishing guest trampoline bytes. It deliberately does not generate ABI bridge instructions, expose host function pointers, or dispatch guest calls.

## Lifecycle

1. Backend allocates a guest mapping as writable and non-executable (RW).
2. Runtime copies the supplied code bytes through the temporary writable alias.
3. Backend performs instruction-cache synchronization for the written range.
4. Backend atomically seals the mapping as read+execute (RX), never W+X.
5. Runtime publishes only a 32-bit guest function pointer. Thumb state is encoded in bit 0; the canonical guest base remains separate.
6. Caller acquires/releases an in-flight call reference. Destroy returns BUSY while references remain.
7. Destroy delegates unmapping and backing-store release to the backend, then clears the lifecycle object.

## Implemented files

- `runtime/guest/re_guest_trampoline.h`
- `runtime/guest/re_guest_trampoline.c`
- `tests/test_re_guest_trampoline.c`
- Test registration in `tools/run_tests.sh`
- Android native target registration in `app/src/main/cpp/CMakeLists.txt`

## Backend contract

- `allocate_rw` must return a unique token, non-zero guest base, and writable host alias for a guest RW, non-executable allocation.
- `sync_instruction_cache` must perform architecture-appropriate data/instruction cache maintenance for the written bytes.
- `seal_rx` must atomically change permissions to RX and remove write access before success is returned.
- `release` must unmap guest memory and release the allocation.
- Backend callbacks must not publish host aliases as guest addresses.
- Callers must serialize publish/acquire/release/destroy and guest dispatch with memory-map teardown. This primitive does not contain a cross-thread lock or wait for active calls.

## Regression coverage

- RW allocation → copy → cache synchronization → RX seal ordering.
- Published A32 guest pointer.
- Thumb entry offset and Thumb-state bit.
- Active-call reference prevents destruction.
- Destruction clears lifecycle state and releases the backend token.
- Cache synchronization failure rolls back and releases the allocation.
- Invalid A32 alignment is rejected before backend allocation.

## Explicit limitations

- No production executable-memory backend is implemented yet.
- No ARM/Thumb trampoline instruction emitter is included.
- No ARM32-to-AArch64 ABI marshalling or host-service dispatch is implemented.
- Cache synchronization correctness depends on a future platform backend.
- Lifecycle operations require external serialization; the active-call counter alone is not a concurrency primitive.
- This does not enable constructors, JNI_OnLoad, or original game entry.

## Acceptance

- [ ] Source Checks pass on the latest Stage 126D.4 commit.
- [ ] Android ARM64 Native Build passes on the latest Stage 126D.4 commit.
- [ ] Trampoline lifecycle regression suite passes.
- [ ] A real Android executable-memory backend remains a separate acceptance item before any guest-callable host bridge is enabled.
