#ifndef RE_GUEST_ELF32_BOOT_H
#define RE_GUEST_ELF32_BOOT_H
#include "re_guest_elf32_pipeline.h"
#include "re_guest_runtime.h"
#ifdef __cplusplus
extern "C" {
#endif
typedef struct {
    size_t root_module_index;
    uint32_t entry_point;
    uint32_t stack_pointer;
    uint8_t thumb_state;
} REGUESTELF32BOOTINFO;
typedef struct {
    REGUESTRuntimeStatus runtime_status;
    uint64_t steps_executed;
    uint64_t cpu_instructions;
    uint64_t dispatched_imports;
    uint32_t fault_pc;
    uint8_t fault_thumb;
    uint8_t fault_valid;
} REGUESTELF32ENTRYRESULT;
typedef enum {
    RE_GUEST_ELF32_ENTRY_OK=0,
    RE_GUEST_ELF32_ENTRY_BUDGET_EXHAUSTED=1,
    RE_GUEST_ELF32_ENTRY_HALTED=2,
    RE_GUEST_ELF32_ENTRY_STOPPED=3,
    RE_GUEST_ELF32_ENTRY_E_ARGUMENT=-810
} REGUESTELF32ENTRYStatus;
typedef enum {
    RE_GUEST_ELF32_BOOT_OK=0,
    RE_GUEST_ELF32_BOOT_E_ARGUMENT=-800,
    RE_GUEST_ELF32_BOOT_E_ROOT=-801,
    RE_GUEST_ELF32_BOOT_E_ENTRY=-802,
    RE_GUEST_ELF32_BOOT_E_STACK=-803,
    RE_GUEST_ELF32_BOOT_E_GRAPH=-804
} REGUESTELF32BOOTStatus;
/* Initialize, but do not run, the root executable after the pipeline and
 * constructor sequence have completed. stack_top must have 256 readable/
 * writable bytes below it and be 8-byte aligned. The pipeline graph/order
 * and loaded-module counts are revalidated before any result array is read.
 */
REGUESTELF32BOOTStatus re_guest_elf32_start_root_runtime(
    REGUESTMEMBUS *bus,REGUESTIMPORTTable *imports,
    const REGUESTELF32PIPELINEMODULE *modules,size_t module_count,
    const REGUESTELF32PIPELINERESULT *pipeline,uint32_t stack_top,
    uint32_t unresolved_placeholder_pc,REGUESTRuntime *runtime,
    REGUESTELF32BOOTINFO *info);
/* Run an already initialized root runtime for at most max_steps. Reaching
 * the budget is reported separately from a guest halt or runtime fault. */
REGUESTELF32ENTRYStatus re_guest_elf32_run_root_entry(
    REGUESTRuntime *runtime,uint64_t max_steps,
    REGUESTELF32ENTRYRESULT *result);
#ifdef __cplusplus
}
#endif
#endif
