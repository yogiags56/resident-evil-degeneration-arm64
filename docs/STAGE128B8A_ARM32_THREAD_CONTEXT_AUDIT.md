# Stage 128B.8A — ARM32 guest thread-context audit

## Purpose

Audit the current ARM32 CPU state and per-thread TLS allocation boundary before implementing a guest Thread Pointer register or scheduler integration. This is an evidence checkpoint; it intentionally does not guess the original game's ARM/Linux TLS ABI.

## Source findings

### CPU architectural state

`runtime/guest/re_guest_cpu.h` defines `REGUESTCPU` with:

- `r[16]`: general-purpose registers, including the guest PC in r15 and the guest LR in r14.
- `cpsr`: the currently represented condition/status register.
- `thumb`: ARM/Thumb execution-state selector.
- `halted`: interpreter stop state.
- `itstate`: Thumb IT-block state.
- `steps`: instruction-step counter.

The structure does not currently model banked ARM mode registers, SPSR banks, exception mode transitions, CP15 system state, TPIDRURW/TPIDRURO, or a dedicated guest thread identity. The current interpreter is therefore not yet a complete privileged ARMv7-A CPU context.

### TLS thread state

`runtime/guest/re_guest_tls_thread.h` defines `REGUESTTLSTHREAD` separately from `REGUESTCPU`. It owns a DTV, TLS blocks, module IDs, arena bookkeeping, and guest base. It does not own or reference a CPU context, scheduler task, or TPIDR register state.

The TLS allocator can create independent per-thread TLS arenas and DTVs, but the inspected source does not connect those objects to CPU execution or a context-switch path.

### Repository-level scope check

The tracked source tree contains the CPU interpreter and TLS per-thread allocator, but no dedicated scheduler/context-switch module or explicit TPIDR register implementation was found by filename/source-tree inspection. This is a bounded repository inspection, not proof that no thread behavior exists in external dependencies or uninspected binary code.

## Consequences

1. Do not write the guest TP into a host ARM64 thread register. Host and guest architectural state must remain separate.
2. Do not assume TPIDRURO, TPIDRURW, or a particular Linux TLS variant until the original guest binary/runtime ABI is identified.
3. A future guest context must save and restore the selected guest TP alongside the CPU register state; it must not be stored globally.
4. Context switching must preserve ARM/Thumb state, CPSR/IT state, PC/LR/general registers and any additional banked/system state that the implemented guest execution model requires.
5. TLS allocation remains a memory/DTV service. A later integration layer should explicitly attach a guest TP value to a guest thread context and validate it against that thread's DTV.

## Required evidence before TP register implementation

- Original ELF attributes, program headers, dynamic tags, TLS relocations and defined/undefined STT_TLS symbols.
- Original guest imports and disassembly around TLS access sequences (including any coprocessor/system-register accesses).
- Confirmed guest OS/ABI and its user-mode TLS register convention.
- Tests demonstrating two guest contexts retain distinct TP values across save/restore and that no host thread-local state is used as guest state.

## Exit criteria

Stage 128B.8A is an audit checkpoint only. It is complete when the findings are reviewed and the next implementation is based on verified ABI evidence. No claim is made that the original game starts or that guest threading is implemented.
