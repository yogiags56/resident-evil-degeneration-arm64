# Stage 128B.9D — Guest Thread Exit Sequence

## Scope

Adds an explicit exit path to the modeled guest thread context. The context records RUNNING, EXITING, and TERMINATED states and retains the guest exit value.

## Exit sequence

1. Validate context, registry, callback bridge, and a nonzero ABI-derived destructor-pass limit.
2. Require an active RUNNING context.
3. Transition to EXITING so a second exit request is rejected.
4. Run bounded pthread-key destructor iterations through the supplied guest-call bridge.
5. Clear remaining per-thread pthread-key values.
6. Clear the opaque guest Thread Pointer.
7. Store the guest exit value, mark the context inactive, and transition to TERMINATED.

The captured destructor pass is drained by the runner even if one callback fails. In that case the runner reports a callback error, and the exit API reports a context-state error after finalizing the context. It does not begin another destructor pass after the callback failure.

## Ownership boundaries

This context-level exit API does not free the TLS arena, DTV allocations, host-side thread object, native pthread resources, or scheduler queue entries. Those resources remain owned by the future thread manager and must be released exactly once there. The exit path is not a replacement for pthread_join or detached-thread reaping.

The legacy direct `re_guest_thread_context_destroy()` remains a low-level storage finalizer. Runtime code that needs POSIX destructor semantics must use the exit path first.

## Tests

The context regression test exercises a successful destructor callback before finalization, exit-value retention, TERMINATED state, cleared key values, and rejection of a second exit request.

## Validation

The source-check workflow for the test fixture correction is running. Earlier source-check runs exposed a malformed test block in the pthread-key test; that fixture has been corrected in a subsequent commit. Android ARM64 build results for the lifecycle implementation are still pending. No game boot or gameplay claim is made.
