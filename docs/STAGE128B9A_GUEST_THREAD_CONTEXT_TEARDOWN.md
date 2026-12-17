# Stage 128B.9A — Guest Thread Context Teardown

## Scope

This stage adds the final context teardown operation for the currently modeled guest-thread state.

## Implementation

- Added `re_guest_thread_context_destroy()`.
- Rejects a null pointer with `RE_GUEST_THREAD_CONTEXT_E_ARGUMENT`.
- Rejects an already inactive context with `RE_GUEST_THREAD_CONTEXT_E_STATE`.
- Clears per-thread pthread-key values through `re_guest_pthread_keys_thread_clear()`.
- Clears the opaque guest thread pointer and its validity flag.
- Marks the context inactive. CPU snapshot bytes are left untouched but cannot be used through active-context APIs.

## Regression coverage added

The context test now checks successful teardown, cleared TP state, cleared pthread-key slots, repeated teardown rejection, and null-argument rejection.

## Important lifecycle boundary

This function is final storage cleanup, not a POSIX thread-exit implementation. It does **not** invoke guest pthread-key destructors. Before calling it, the runtime must use `re_guest_pthread_keys_take_destructor()`, invoke each returned guest callback through the guest-call bridge, and perform the target ABI's required destructor-iteration policy. The callback iteration limit and complete pthread exit/join semantics remain out of scope.

## Validation status

- Source and regression-test changes were committed to `stage-128b8c-context-save-restore`.
- The GitHub workflow lookup returned no run for the resulting commit. Therefore host tests and Android ARM64 build are **not yet verified** for this change.
- No game boot or gameplay claim is made.

## Next stage

Stage 128B.9B should implement the guest thread-exit sequence around destructor callbacks before adding `pthread_create`/`pthread_join` integration.
