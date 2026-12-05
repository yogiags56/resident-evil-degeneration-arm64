#define _GNU_SOURCE
#include "re_guest_android_trampoline_backend.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>

int main(void) {
    REGUESTMEMORY memory;
    REAndroidTrampolineBackend backend;
    REGUESTTRAMPOLINEOPS ops;
    REGUESTTRAMPOLINE trampoline;
    void *token=NULL,*alias=NULL,*resolved=NULL;
    uint32_t base=0,fp=0;
    const uint8_t code[8]={0x00,0xbf,0x00,0xbf,0x00,0xbf,0x00,0xbf};

    re_guest_memory_init(&memory);
    assert(re_android_trampoline_backend_init(&backend,&memory,0x70000000u,&ops));
    assert(ops.allocate_rw(ops.context,sizeof(code),&token,&base,&alias));
    assert(token&&alias&&base==0x70000000u);
    assert(re_guest_memory_resolve(&memory,base,sizeof(code),
        RE_GUEST_MEM_READ|RE_GUEST_MEM_WRITE,&resolved)==RE_GUEST_MEM_OK);
    assert(resolved==alias);
    assert(re_guest_memory_resolve(&memory,base,sizeof(code),
        RE_GUEST_MEM_EXEC,&resolved)==RE_GUEST_MEM_E_PERMISSION);
    for(size_t i=0;i<sizeof(code);++i)((uint8_t *)alias)[i]=code[i];
    assert(ops.sync_instruction_cache(ops.context,alias,sizeof(code)));
    assert(ops.seal_rx(ops.context,token,base,sizeof(code)));
    assert(re_guest_memory_resolve(&memory,base,sizeof(code),
        RE_GUEST_MEM_READ|RE_GUEST_MEM_EXEC,&resolved)==RE_GUEST_MEM_OK);
    assert(re_guest_memory_resolve(&memory,base,sizeof(code),
        RE_GUEST_MEM_WRITE,&resolved)==RE_GUEST_MEM_E_PERMISSION);

    trampoline.token=token;
    trampoline.guest_base=base;
    trampoline.guest_function_pointer=base|1u;
    trampoline.size=sizeof(code);
    trampoline.active_calls=0u;
    trampoline.sealed=1u;
    assert(re_guest_trampoline_acquire(&trampoline,&fp)==RE_GUEST_TRAMPOLINE_OK);
    assert(fp==(base|1u));
    assert(re_guest_trampoline_release_call(&trampoline)==RE_GUEST_TRAMPOLINE_OK);
    assert(re_guest_trampoline_destroy(&ops,&trampoline)==RE_GUEST_TRAMPOLINE_OK);
    assert(re_guest_memory_resolve(&memory,base,sizeof(code),
        RE_GUEST_MEM_READ,&resolved)==RE_GUEST_MEM_E_NOT_FOUND);
    puts("Android RW-to-RX trampoline backend tests: PASS");
    return 0;
}
