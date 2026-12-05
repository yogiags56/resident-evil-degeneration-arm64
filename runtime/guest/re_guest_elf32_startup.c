#include "re_guest_elf32_startup.h"
#include <string.h>

REGUESTELF32STARTUPStatus re_guest_elf32_load_and_run_constructors(
    REGUESTMEMORY *memory,REGUESTMEMBUS *bus,REGUESTIMPORTTable *imports,
    const REGUESTELF32PIPELINEMODULE *modules,size_t module_count,
    const char *root_name,REGUESTSYMBOL *provider_scratch,
    size_t provider_capacity,REGUESTELF32PIPELINEWORKSPACE *workspace,
    REGUESTELF32PIPELINERESULT *pipeline_result,
    REGUESTELF32INITCALL *calls,size_t call_capacity,
    REGUESTELF32INITEXECSTATE *execution_state,uint32_t stack_top,
    uint32_t unresolved_placeholder_pc,uint64_t max_steps_per_constructor,
    REGUESTELF32INITEXECRESULT *execution_result,
    REGUESTELF32STARTUPRESULT *startup_result) {
    REGUESTELF32STARTUPRESULT pending;
    size_t failed_module=0,failed_index=0,constructor_count=0;
    int inner_status=0;
    REGUESTELF32STARTUPStatus status=RE_GUEST_ELF32_STARTUP_OK;
    memset(&pending,0,sizeof(pending));
    if(startup_result)memset(startup_result,0,sizeof(*startup_result));
    if(execution_result)memset(execution_result,0,sizeof(*execution_result));
    if(!memory||!bus||bus->memory!=memory||!imports||!modules||
       !module_count||!root_name||!workspace||!pipeline_result||
       (!calls&&call_capacity)||!execution_state||!execution_result||
       !startup_result||!max_steps_per_constructor)
        return RE_GUEST_ELF32_STARTUP_E_ARGUMENT;

    pending.pipeline_status=re_guest_elf32_load_pipeline_with_workspace(
        memory,modules,module_count,root_name,provider_scratch,
        provider_capacity,workspace,pipeline_result,&failed_module,
        &failed_index,&inner_status);
    pending.failed_module=failed_module;
    pending.failed_index=failed_index;
    pending.inner_status=inner_status;
    if(pending.pipeline_status!=RE_GUEST_ELF32_PIPELINE_OK) {
        status=RE_GUEST_ELF32_STARTUP_E_PIPELINE;
        goto done;
    }

    pending.sequence_status=re_guest_elf32_build_init_sequence(
        memory,modules,module_count,pipeline_result,calls,call_capacity,
        &constructor_count,&failed_module,&failed_index);
    pending.failed_module=failed_module;
    pending.failed_index=failed_index;
    pending.constructor_count=constructor_count;
    if(pending.sequence_status!=RE_GUEST_ELF32_INIT_OK) {
        status=RE_GUEST_ELF32_STARTUP_E_SEQUENCE;
        goto done;
    }

    {
        REGUESTIMPORTStatus bind_status=re_guest_elf32_init_bind_return(
            imports,execution_state,&pending.return_trampoline);
        if(bind_status!=RE_IMPORT_OK) {
            pending.inner_status=(int)bind_status;
            status=RE_GUEST_ELF32_STARTUP_E_BIND;
            goto done;
        }
    }

    pending.execution_status=re_guest_elf32_execute_init_sequence(
        memory,bus,imports,calls,constructor_count,stack_top,
        unresolved_placeholder_pc,pending.return_trampoline,
        max_steps_per_constructor,execution_state,execution_result);
    if(pending.execution_status!=RE_GUEST_ELF32_INIT_EXEC_OK)
        status=RE_GUEST_ELF32_STARTUP_E_EXECUTION;

done:
    *startup_result=pending;
    return status;
}
