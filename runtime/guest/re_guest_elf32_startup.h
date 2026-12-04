#ifndef RE_GUEST_ELF32_STARTUP_H
#define RE_GUEST_ELF32_STARTUP_H
#include "re_guest_elf32_init_exec.h"
#ifdef __cplusplus
extern "C" {
#endif
typedef struct {
    REGUESTELF32PIPELINEStatus pipeline_status;
    REGUESTELF32INITStatus sequence_status;
    REGUESTELF32INITEXECStatus execution_status;
    size_t failed_module;
    size_t failed_index;
    size_t constructor_count;
    uint32_t return_trampoline;
    int inner_status;
} REGUESTELF32STARTUPRESULT;
typedef enum {
    RE_GUEST_ELF32_STARTUP_OK=0,
    RE_GUEST_ELF32_STARTUP_E_ARGUMENT=-800,
    RE_GUEST_ELF32_STARTUP_E_PIPELINE=-801,
    RE_GUEST_ELF32_STARTUP_E_SEQUENCE=-802,
    RE_GUEST_ELF32_STARTUP_E_BIND=-803,
    RE_GUEST_ELF32_STARTUP_E_EXECUTION=-804
} REGUESTELF32STARTUPStatus;
/* Load the root-reachable ELF32 dependency closure, build its dependency-first
 * constructor list, bind the return trampoline, and execute constructors.
 *
 * All buffers/workspace are caller-owned. stack_top must identify the top of
 * a mapped, readable/writable 256-byte guest stack. The bus must reference
 * memory. imports must be initialized and have a free trampoline slot.
 *
 * A pipeline failure rolls back guest mappings as documented by the loader.
 * A constructor-sequence or execution failure occurs after a successful load;
 * loaded mappings are intentionally retained for diagnostics and caller
 * recovery. Constructor side effects are not rolled back.
 */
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
    REGUESTELF32STARTUPRESULT *startup_result);
#ifdef __cplusplus
}
#endif
#endif
