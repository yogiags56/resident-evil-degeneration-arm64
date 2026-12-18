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
    uint32_t first=0u,second=0u,third=0u,fourth=0u,exit_value=0u;
    re_guest_memory_init(&memory);
    re_guest_pthread_keys_registry_init(&registry);
    assert(re_guest_thread_manager_init(&manager,&memory,&registry,arenas_cfg,2u)==RE_GUEST_THREAD_MANAGER_OK);
    assert(re_guest_thread_manager_create(&manager,0x1001u,1,0x8000u,0,&first)==RE_GUEST_THREAD_MANAGER_OK);
    assert(re_guest_thread_manager_create(&manager,0x2000u,0,0x9000u,1,&second)==RE_GUEST_THREAD_MANAGER_OK);
    assert(first!=0u&&second!=0u&&first!=second);
    assert(re_guest_thread_manager_create(&manager,0x2800u,0,0x9800u,0,&third)==RE_GUEST_THREAD_MANAGER_E_CAPACITY);
    assert(third==0u);
    assert(re_guest_thread_manager_get(&manager,first,&context)==RE_GUEST_THREAD_MANAGER_OK);
    assert(context->cpu.r[15]==0x1000u&&context->cpu.thumb==1u&&context->cpu.r[13]==0x8000u);
    assert(re_guest_thread_manager_exit(&manager,first,0x1234u,4u,no_destructor,NULL)==RE_GUEST_THREAD_MANAGER_OK);
    assert(re_guest_thread_manager_get(&manager,first,&context)==RE_GUEST_THREAD_MANAGER_E_ID);
    assert(re_guest_thread_manager_join(&manager,first,&exit_value)==RE_GUEST_THREAD_MANAGER_OK);
    assert(exit_value==0x1234u);
    assert(re_guest_thread_manager_join(&manager,first,&exit_value)==RE_GUEST_THREAD_MANAGER_E_ID);
    assert(re_guest_thread_manager_exit(&manager,second,0x5678u,4u,no_destructor,NULL)==RE_GUEST_THREAD_MANAGER_OK);
    assert(re_guest_thread_manager_get(&manager,second,&context)==RE_GUEST_THREAD_MANAGER_E_ID);
    /* Both joined and detached slots must preserve their own TLS arenas. */
    assert(re_guest_thread_manager_create(&manager,0x3000u,0,0xa000u,0,&third)==RE_GUEST_THREAD_MANAGER_OK);
    assert(third>second);
    assert(re_guest_thread_manager_create(&manager,0x3800u,1,0xa800u,0,&fourth)==RE_GUEST_THREAD_MANAGER_OK);
    assert(fourth>third);
    assert(re_guest_thread_manager_exit(&manager,third,0u,4u,no_destructor,NULL)==RE_GUEST_THREAD_MANAGER_OK);
    assert(re_guest_thread_manager_join(&manager,third,&exit_value)==RE_GUEST_THREAD_MANAGER_OK);
    assert(exit_value==0u);
    assert(re_guest_thread_manager_exit(&manager,fourth,0x9u,4u,no_destructor,NULL)==RE_GUEST_THREAD_MANAGER_OK);
    assert(re_guest_thread_manager_join(&manager,fourth,&exit_value)==RE_GUEST_THREAD_MANAGER_OK);
    assert(exit_value==0x9u);
    {
        REGUESTTHREADMANAGER invalid_manager={0};
        REGUESTTHREADARENA overlapping[2]={
            {arenas[0],sizeof(arenas[0]),0x71000000u},
            {arenas[0],sizeof(arenas[0]),0x71001000u}
        };
        assert(re_guest_thread_manager_init(&invalid_manager,&memory,&registry,
            overlapping,2u)==RE_GUEST_THREAD_MANAGER_E_ARGUMENT);
    }

    /* Allocate independent TLS instances; TP binding is explicit and per-thread. */
    {
        static const uint8_t tls_template[8]={0x52u,0x45u,0x44u,0x45u,0x47u,0x45u,0x4eu,0x00u};
        REGUESTTLSREGISTRY tls_registry={0};
        const REGUESTTLSDTVENTRY *entry_a=NULL,*entry_b=NULL;
        REGUESTTHREADCONTEXT *context_b=NULL;
        uint32_t module_id=0u,tp=0u;
        re_guest_tls_registry_init(&tls_registry);
        assert(re_guest_tls_register_module(&tls_registry,8u,32u,sizeof(tls_template),
            tls_template,&module_id)==RE_GUEST_TLS_MODULE_OK);
        assert(re_guest_thread_manager_create(&manager,0x5000u,0,0xc000u,0,&first)==RE_GUEST_THREAD_MANAGER_OK);
        assert(re_guest_thread_manager_create(&manager,0x6000u,0,0xd000u,0,&second)==RE_GUEST_THREAD_MANAGER_OK);
        assert(re_guest_thread_manager_allocate_tls(&manager,first,&tls_registry,module_id,8u,&entry_a)==RE_GUEST_THREAD_MANAGER_OK);
        assert(re_guest_thread_manager_allocate_tls(&manager,second,&tls_registry,module_id,8u,&entry_b)==RE_GUEST_THREAD_MANAGER_OK);
        assert(entry_a&&entry_b&&entry_a->thread_pointer==0x70000008u&&entry_b->thread_pointer==0x70001008u);
        assert(entry_a->thread_pointer!=entry_b->thread_pointer);
        /* A duplicate module allocation must fail without changing the DTV. */
        entry_a=NULL;
        assert(re_guest_thread_manager_allocate_tls(&manager,first,&tls_registry,module_id,8u,&entry_a)==RE_GUEST_THREAD_MANAGER_E_TLS);
        assert(entry_a==NULL);
        assert(re_guest_thread_manager_allocate_tls(&manager,0xffffffffu,&tls_registry,module_id,8u,&entry_a)==RE_GUEST_THREAD_MANAGER_E_ID);
        assert(entry_a==NULL);
        assert(re_guest_thread_manager_get(&manager,first,&context)==RE_GUEST_THREAD_MANAGER_OK);
        assert(re_guest_thread_manager_get(&manager,second,&context_b)==RE_GUEST_THREAD_MANAGER_OK);
        assert(re_guest_thread_context_get_tp(context,&tp)==RE_GUEST_THREAD_CONTEXT_E_TP_UNSET);
        assert(re_guest_thread_manager_bind_tls_tp(&manager,first,module_id)==RE_GUEST_THREAD_MANAGER_OK);
        assert(re_guest_thread_context_get_tp(context,&tp)==RE_GUEST_THREAD_CONTEXT_OK&&tp==entry_b->thread_pointer-0x1000u);
        assert(re_guest_thread_manager_bind_tls_tp(&manager,first,module_id)==RE_GUEST_THREAD_MANAGER_E_STATE);
        assert(re_guest_thread_context_get_tp(context_b,&tp)==RE_GUEST_THREAD_CONTEXT_E_TP_UNSET);
        assert(re_guest_thread_manager_bind_tls_tp(&manager,second,module_id)==RE_GUEST_THREAD_MANAGER_OK);
        assert(re_guest_thread_context_get_tp(context_b,&tp)==RE_GUEST_THREAD_CONTEXT_OK&&tp==entry_b->thread_pointer);
        assert(arenas[0][0]==tls_template[0]&&arenas[1][0]==tls_template[0]);
        assert(re_guest_thread_manager_exit(&manager,first,0u,4u,no_destructor,NULL)==RE_GUEST_THREAD_MANAGER_OK);
        assert(re_guest_thread_manager_join(&manager,first,&exit_value)==RE_GUEST_THREAD_MANAGER_OK);
        assert(re_guest_thread_manager_exit(&manager,second,0u,4u,no_destructor,NULL)==RE_GUEST_THREAD_MANAGER_OK);
        assert(re_guest_thread_manager_join(&manager,second,&exit_value)==RE_GUEST_THREAD_MANAGER_OK);
    }
    puts("Guest thread manager lifecycle tests: PASS");
    return 0;
}
