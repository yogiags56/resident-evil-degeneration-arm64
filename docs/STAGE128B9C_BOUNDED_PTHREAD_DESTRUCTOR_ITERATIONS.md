# Stage 128B.9C — Bounded Guest Pthread Destructor Iterations

## Scope

This stage adds a bounded destructor-iteration runner around the existing pthread-key registry. Destructor addresses remain 32-bit guest addresses and are never cast to host function pointers.

## API

`re_guest_pthread_keys_run_destructor_iterations` accepts:
- the active key registry and per-thread key-value store;
- a caller-supplied maximum number of destructor passes;
- a callback bridge that invokes one guest destructor with its guest address and guest value;
- opaque caller data for the bridge.

The runner snapshots one complete pass before invoking callbacks. Values are cleared before invocation, so values re-established by a destructor are deferred to a subsequent pass. The pass count is supplied by the caller; this layer does not assume a guest ABI's exact `PTHREAD_DESTRUCTOR_ITERATIONS` constant.

## Error and teardown behavior

- Invalid pointers, a zero pass limit, or a missing bridge return `RE_GUEST_PTHREAD_KEYS_E_ARGUMENT`.
- An inactive registry returns `RE_GUEST_PTHREAD_KEYS_E_STATE`.
- A nonzero bridge result returns `RE_GUEST_PTHREAD_KEYS_E_CALLBACK`.
- If a callback fails, the runner records the failure but still invokes the remaining callbacks in the already captured pass. It then returns `RE_GUEST_PTHREAD_KEYS_E_CALLBACK` and does not begin another pass. Values already snapshotted for that pass have been consumed; this layer does not attempt to roll them back. The thread teardown owner must treat this as a failed guest teardown and must not silently report normal thread completion.
- The runner returns the number of callbacks invoked on success.

## Validation

The pthread-key native test covers:
- a destructor repopulating the same key across multiple passes;
- termination once no values remain;
- zero pass limit and missing bridge rejection;
- capacity preflight leaving all values intact when the callback snapshot cannot fit;
- key isolation and deleted-key cleanup in the underlying registry.

The Android ARM64 native build had passed on the implementation commits before the final test-fixture corrections. The latest source-check workflow must pass before this stage is marked fully validated.

## Not included

This stage does not implement `pthread_exit`, thread scheduling, `pthread_create`, `pthread_join`, cancellation, or a guest ABI-specific destructor iteration constant. The callback bridge must be supplied by the runtime's guest-call mechanism.
