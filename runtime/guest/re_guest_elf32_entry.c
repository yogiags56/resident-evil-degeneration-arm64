#include "re_guest_elf32_boot.h"
#include <string.h>

REGUESTELF32ENTRYStatus re_guest_elf32_run_root_entry(
    REGUESTRuntime *runtime,uint64_t max_steps,
    REGUESTELF32ENTRYRESULT *result) {
    REGUESTELF32ENTRYRESULT pending;
    uint64_t steps=0;
    REGUESTRuntimeStatus status;
    if(result)memset(result,0,sizeof(*result));
    if(!runtime||!result||!max_steps||(!runtime->memory&&!runtime->memory_bus)||
       !runtime->imports)
        return RE_GUEST_ELF32_ENTRY_E_ARGUMENT;
    memset(&pending,0,sizeof(pending));
    pending.cpu_instructions=runtime->cpu_instructions;
    pending.dispatched_imports=runtime->dispatched_imports;
    status=re_guest_runtime_run(runtime,max_steps,&steps);
    pending.runtime_status=status;
    pending.steps_executed=steps;
    pending.cpu_instructions=runtime->cpu_instructions-pending.cpu_instructions;
    pending.dispatched_imports=runtime->dispatched_imports-pending.dispatched_imports;
    pending.fault_pc=runtime->fault_pc;
    pending.fault_thumb=runtime->fault_thumb;
    pending.fault_valid=runtime->fault_valid;
    *result=pending;
    if(status==RE_RUNTIME_OK)return RE_GUEST_ELF32_ENTRY_BUDGET_EXHAUSTED;
    if(status==RE_RUNTIME_HALTED)return RE_GUEST_ELF32_ENTRY_HALTED;
    return RE_GUEST_ELF32_ENTRY_STOPPED;
}
