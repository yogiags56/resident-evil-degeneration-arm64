#include "re_guest_elf32_boot.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
int main(void) {
    REGUESTMEMORY memory;
    REGUESTMEMBUS bus;
    REGUESTIMPORTTable imports;
    REGUESTRuntime runtime;
    REGUESTELF32ENTRYRESULT result;
    uint8_t code[8]={0x09,0x20,0x03,0x30,0x00,0xde,0,0};
    assert(re_guest_memory_init(&memory)==RE_GUEST_MEM_OK);
    assert(re_guest_memory_map_ex(&memory,0x101000,sizeof(code),code,
        RE_GUEST_MEM_READ|RE_GUEST_MEM_EXEC,RE_GUEST_MEM_TYPE_NORMAL)==RE_GUEST_MEM_OK);
    re_guest_memory_bus_init(&bus,&memory);
    assert(re_guest_import_table_init(&imports,0x70000000)==RE_IMPORT_OK);
    re_guest_runtime_init_mapped(&runtime,&bus,&imports,0x6ffff000,0x101000,1);

    /* A zero budget is rejected without stepping the guest. */
    assert(re_guest_elf32_run_root_entry(&runtime,0,&result)==
        RE_GUEST_ELF32_ENTRY_E_ARGUMENT);
    assert(runtime.cpu.steps==0);

    /* Two valid Thumb instructions consume exactly the requested budget. */
    assert(re_guest_elf32_run_root_entry(&runtime,2,&result)==
        RE_GUEST_ELF32_ENTRY_BUDGET_EXHAUSTED);
    assert(result.runtime_status==RE_RUNTIME_OK&&result.steps_executed==2);
    assert(result.cpu_instructions==2&&result.dispatched_imports==0);
    assert(runtime.cpu.r[0]==9&&runtime.cpu.r[0]==9);
    assert(runtime.cpu.r[15]==0x101004&&runtime.cpu.thumb==1);

    /* Unsupported instruction stops with precise PC/state and no false success. */
    assert(re_guest_elf32_run_root_entry(&runtime,4,&result)==
        RE_GUEST_ELF32_ENTRY_STOPPED);
    assert(result.runtime_status==RE_RUNTIME_E_CPU);
    assert(result.steps_executed==0&&result.fault_valid);
    assert(result.fault_pc==0x101004&&result.fault_thumb==1);
    assert(runtime.cpu.r[15]==0x101004);
    puts("ELF32 root entry execution harness tests: PASS");
    return 0;
}
