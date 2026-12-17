#include "re_guest_thread_context.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef struct {
    const REGUESTPTHREADKEYREGISTRY *registry;
    REGUESTPTHREADKEYTHREAD *thread;
    uint32_t key;
    uint32_t repopulate_count;
    uint32_t calls;
} DESTRUCTORTESTSTATE;

static int test_destructor_invoke(uint32_t address,uint32_t value,void *user_data) {
    DESTRUCTORTESTSTATE *state=(DESTRUCTORTESTSTATE *)user_data;
    assert(address==0x1001u && value!=0u);
    state->calls++;
    if(state->repopulate_count) {
        state->repopulate_count--;
        return re_guest_pthread_setspecific(state->registry,state->thread,
            state->key,value+4u)==RE_GUEST_PTHREAD_KEYS_OK?0:-1;
    }
    return 0;
}

int main(void) {
    REGUESTTHREADCONTEXT a={0},b={0};
    REGUESTCPU live={0},restored={0};
    REGUESTTLSDTV dtv={0};
    uint32_t tp=0u;
    int tp_valid=0;
    assert(re_guest_thread_context_init(&a,0x1000u,0)==RE_GUEST_THREAD_CONTEXT_OK);
    assert(re_guest_thread_context_init(&b,0x2001u,1)==RE_GUEST_THREAD_CONTEXT_OK);
    assert(a.cpu.r[15]==0x1000u && a.cpu.thumb==0u);
    assert(b.cpu.r[15]==0x2000u && b.cpu.thumb==1u);

    /* DTV entries from two independently allocated guest TLS arenas. */
    dtv.count=2u;
    dtv.entries[0]=(REGUESTTLSDTVENTRY){.module_id=1u,.guest_base=0x63000000u,
        .thread_pointer=0x63000008u,.block_size=64u,.thread_pointer_offset=8u,.active=1u};
    dtv.entries[1]=(REGUESTTLSDTVENTRY){.module_id=1u,.guest_base=0x64000000u,
        .thread_pointer=0x64000018u,.block_size=96u,.thread_pointer_offset=24u,.active=1u};
    assert(re_guest_thread_context_bind_tls(&a,&dtv,1u)==RE_GUEST_THREAD_CONTEXT_E_STATE);
    dtv.count=1u;
    assert(re_guest_thread_context_bind_tls(&a,&dtv,1u)==RE_GUEST_THREAD_CONTEXT_OK);
    assert(re_guest_thread_context_get_tp(&a,&tp)==RE_GUEST_THREAD_CONTEXT_OK && tp==0x63000008u);
    dtv.entries[0].guest_base=0x64000000u;
    dtv.entries[0].thread_pointer=0x64000018u;
    dtv.entries[0].thread_pointer_offset=24u;
    assert(re_guest_thread_context_bind_tls(&b,&dtv,1u)==RE_GUEST_THREAD_CONTEXT_OK);
    assert(re_guest_thread_context_get_tp(&b,&tp)==RE_GUEST_THREAD_CONTEXT_OK && tp==0x64000018u);
    assert(re_guest_thread_context_get_tp(&a,&tp)==RE_GUEST_THREAD_CONTEXT_OK && tp==0x63000008u);
    assert(re_guest_thread_context_bind_tls(&a,&dtv,2u)==RE_GUEST_THREAD_CONTEXT_E_TLS_MODULE);
    assert(re_guest_thread_context_bind_tls(&a,NULL,1u)==RE_GUEST_THREAD_CONTEXT_E_ARGUMENT);
    dtv.count=RE_GUEST_TLS_MAX_DTV_ENTRIES+1u;
    assert(re_guest_thread_context_bind_tls(&a,&dtv,1u)==RE_GUEST_THREAD_CONTEXT_E_STATE);
    dtv.count=1u;
    dtv.entries[0].thread_pointer++;
    assert(re_guest_thread_context_bind_tls(&a,&dtv,1u)==RE_GUEST_THREAD_CONTEXT_E_STATE);
    dtv.entries[0].thread_pointer--;

    live=a.cpu;
    live.r[0]=0xaaaaaaaau;
    live.r[13]=0x63001000u;
    live.cpsr=0x60000010u;
    live.thumb=0u;
    live.halted=0u;
    live.itstate=0x18u;
    live.steps=1234u;
    assert(re_guest_thread_context_save(&a,&live,0x63000008u,1)==RE_GUEST_THREAD_CONTEXT_OK);
    live=b.cpu;
    live.r[0]=0xbbbbbbbbu;
    live.r[13]=0x64001000u;
    live.cpsr=0x20000030u;
    live.thumb=1u;
    live.itstate=0x0cu;
    live.steps=987u;
    assert(re_guest_thread_context_save(&b,&live,0x64000018u,1)==RE_GUEST_THREAD_CONTEXT_OK);

    memset(&restored,0,sizeof(restored));
    assert(re_guest_thread_context_restore(&a,&restored,&tp,&tp_valid)==RE_GUEST_THREAD_CONTEXT_OK);
    assert(restored.r[0]==0xaaaaaaaau && restored.r[13]==0x63001000u);
    assert(restored.cpsr==0x60000010u && restored.thumb==0u);
    assert(restored.itstate==0x18u && restored.steps==1234u);
    assert(tp_valid==1 && tp==0x63000008u);
    assert(re_guest_thread_context_restore(&b,&restored,&tp,&tp_valid)==RE_GUEST_THREAD_CONTEXT_OK);
    assert(restored.r[0]==0xbbbbbbbbu && restored.r[13]==0x64001000u);
    assert(restored.cpsr==0x20000030u && restored.thumb==1u);
    assert(restored.itstate==0x0cu && restored.steps==987u);
    assert(tp_valid==1 && tp==0x64000018u);
    assert(re_guest_thread_context_restore(&a,&restored,&tp,&tp_valid)==RE_GUEST_THREAD_CONTEXT_OK);
    assert(restored.r[0]==0xaaaaaaaau && tp==0x63000008u);

    assert(re_guest_thread_context_save(&a,&live,0u,0)==RE_GUEST_THREAD_CONTEXT_OK);
    assert(re_guest_thread_context_restore(&a,&restored,&tp,&tp_valid)==RE_GUEST_THREAD_CONTEXT_OK);
    assert(tp_valid==0 && tp==0u);
    assert(re_guest_thread_context_save(NULL,&live,0u,0)==RE_GUEST_THREAD_CONTEXT_E_ARGUMENT);
    assert(re_guest_thread_context_save(&a,NULL,0u,0)==RE_GUEST_THREAD_CONTEXT_E_ARGUMENT);
    assert(re_guest_thread_context_save(&a,&live,0u,2)==RE_GUEST_THREAD_CONTEXT_E_ARGUMENT);
    assert(re_guest_thread_context_restore(&a,NULL,&tp,&tp_valid)==RE_GUEST_THREAD_CONTEXT_E_ARGUMENT);
    a.pthread_keys.values[0].key_id=7u;
    a.pthread_keys.values[0].value=0x65000000u;
    assert(re_guest_thread_context_set_tp(&a,0x65000008u)==RE_GUEST_THREAD_CONTEXT_OK);
    assert(re_guest_thread_context_destroy(&a)==RE_GUEST_THREAD_CONTEXT_OK);
    assert(a.active==0u && a.guest_thread_pointer_valid==0u && a.guest_thread_pointer==0u);
    assert(a.pthread_keys.values[0].key_id==0u && a.pthread_keys.values[0].value==0u);
    assert(re_guest_thread_context_destroy(&a)==RE_GUEST_THREAD_CONTEXT_E_STATE);
    assert(re_guest_thread_context_destroy(NULL)==RE_GUEST_THREAD_CONTEXT_E_ARGUMENT);
    /* Full exit path invokes guest destructors before context finalization. */
    {
        REGUESTPTHREADKEYREGISTRY registry={0};
        REGUESTTHREADCONTEXT exiting={0};
        DESTRUCTORTESTSTATE state;
        uint32_t key=0u;
        re_guest_pthread_keys_registry_init(&registry);
        assert(re_guest_thread_context_init(&exiting,0x3000u,0)==RE_GUEST_THREAD_CONTEXT_OK);
        assert(re_guest_pthread_key_create(&registry,0x1001u,&key)==RE_GUEST_PTHREAD_KEYS_OK);
        assert(re_guest_pthread_setspecific(&registry,&exiting.pthread_keys,key,0x6b000000u)==RE_GUEST_PTHREAD_KEYS_OK);
        state.registry=&registry;
        state.thread=&exiting.pthread_keys;
        state.key=key;
        state.repopulate_count=0u;
        state.calls=0u;
        assert(re_guest_thread_context_exit(&exiting,&registry,0x55u,4u,
            test_destructor_invoke,&state)==RE_GUEST_THREAD_CONTEXT_OK);
        assert(state.calls==1u);
        assert(exiting.lifecycle_state==RE_GUEST_THREAD_LIFECYCLE_TERMINATED);
        assert(exiting.active==0u && exiting.exit_value==0x55u);
        assert(exiting.pthread_keys.values[0].key_id==0u);
        assert(re_guest_thread_context_exit(&exiting,&registry,0u,4u,
            test_destructor_invoke,&state)==RE_GUEST_THREAD_CONTEXT_E_STATE);
    }

    assert(re_guest_thread_context_save(&a,&live,0u,0)==RE_GUEST_THREAD_CONTEXT_E_STATE);
    assert(re_guest_thread_context_restore(&a,&restored,&tp,&tp_valid)==RE_GUEST_THREAD_CONTEXT_E_STATE);
    assert(re_guest_thread_context_get_tp(NULL,&tp)==RE_GUEST_THREAD_CONTEXT_E_ARGUMENT);
    puts("Guest thread context save/restore and TLS binding tests: PASS");
    return 0;
}

