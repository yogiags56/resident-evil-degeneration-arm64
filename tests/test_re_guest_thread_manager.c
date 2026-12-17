#include "re_guest_thread_manager.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static _Alignas(4096) uint8_t arenas[2][4096];
static int no_destructor(uint32_t address,uint32_t value,void *user_data) {
    (void)address;(void)value;(void)user_data;return 0;
}

int main(void) {
    REGUESTMEMORY memory={0};
    REGUESTPTHREADKEYREGISTRY registry={0};
    REGUESTTHREADARENA arenas_cfg[2]={
        {arenas[0],sizeof(arenas[0]),0x70000000u},
        {arenas[1],sizeof(arenas[1]),0x70001000u}
    };
    REGUESTTHREADMANAGER manager={0};
    REGUESTTHREADCONTEXT *context=NULL;
    uint32_t first=0u,second=0u,exit_value=0u;
    re_guest_memory_init(&memory);
    re_guest_pthread_keys_registry_init(&registry);
    assert(re_guest_thread_manager_init(&manager,&memory,&registry,arenas_cfg,2u)==RE_GUEST_THREAD_MANAGER_OK);
    assert(re_guest_thread_manager_create(&manager,0x1001u,1,0x8000u,0,&first)==RE_GUEST_THREAD_MANAGER_OK);
    assert(re_guest_thread_manager_create(&manager,0x2000u,0,0x9000u,1,&second)==RE_GUEST_THREAD_MANAGER_OK);
    assert(first!=0u&&second!=0u&&first!=second);
    assert(re_guest_thread_manager_get(&manager,first,&context)==RE_GUEST_THREAD_MANAGER_OK);
    assert(context->cpu.r[15]==0x1000u&&context->cpu.thumb==1u&&context->cpu.r[13]==0x8000u);
    assert(re_guest_thread_manager_exit(&manager,first,0x1234u,4u,no_destructor,NULL)==RE_GUEST_THREAD_MANAGER_OK);
    assert(re_guest_thread_manager_get(&manager,first,&context)==RE_GUEST_THREAD_MANAGER_E_ID);
    assert(re_guest_thread_manager_join(&manager,first,&exit_value)==RE_GUEST_THREAD_MANAGER_OK);
    assert(exit_value==0x1234u);
    assert(re_guest_thread_manager_join(&manager,first,&exit_value)==RE_GUEST_THREAD_MANAGER_E_ID);
    assert(re_guest_thread_manager_exit(&manager,second,0x5678u,4u,no_destructor,NULL)==RE_GUEST_THREAD_MANAGER_OK);
    assert(re_guest_thread_manager_get(&manager,second,&context)==RE_GUEST_THREAD_MANAGER_E_ID);
    assert(re_guest_thread_manager_create(&manager,0x3000u,0,0xa000u,0,&first)==RE_GUEST_THREAD_MANAGER_OK);
    assert(first>second);
    assert(re_guest_thread_manager_exit(&manager,first,0u,4u,no_destructor,NULL)==RE_GUEST_THREAD_MANAGER_OK);
    assert(re_guest_thread_manager_join(&manager,first,&exit_value)==RE_GUEST_THREAD_MANAGER_OK);
    assert(exit_value==0u);
    /* The joined slot must retain its configured arena and be reusable. */
    assert(re_guest_thread_manager_create(&manager,0x4000u,0,0xb000u,0,&first)==RE_GUEST_THREAD_MANAGER_OK);
    assert(re_guest_thread_manager_exit(&manager,first,0x9u,4u,no_destructor,NULL)==RE_GUEST_THREAD_MANAGER_OK);
    assert(re_guest_thread_manager_join(&manager,first,&exit_value)==RE_GUEST_THREAD_MANAGER_OK);
    assert(exit_value==0x9u);
    puts("Guest thread manager lifecycle tests: PASS");
    return 0;
}
