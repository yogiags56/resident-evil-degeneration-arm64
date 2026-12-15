#include "re_guest_thread_context.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

int main(void) {
    REGUESTTHREADCONTEXT a={0},b={0};
    REGUESTCPU live={0},restored={0};
    uint32_t tp=0u;
    int tp_valid=0;
    assert(re_guest_thread_context_init(&a,0x1000u,0)==RE_GUEST_THREAD_CONTEXT_OK);
    assert(re_guest_thread_context_init(&b,0x2001u,1)==RE_GUEST_THREAD_CONTEXT_OK);
    assert(a.cpu.r[15]==0x1000u && a.cpu.thumb==0u);
    assert(b.cpu.r[15]==0x2000u && b.cpu.thumb==1u);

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

    /* A second A restore proves B's state did not leak into A. */
    assert(re_guest_thread_context_restore(&a,&restored,&tp,&tp_valid)==RE_GUEST_THREAD_CONTEXT_OK);
    assert(restored.r[0]==0xaaaaaaaau && tp==0x63000008u);

    assert(re_guest_thread_context_save(&a,&live,0u,0)==RE_GUEST_THREAD_CONTEXT_OK);
    assert(re_guest_thread_context_restore(&a,&restored,&tp,&tp_valid)==RE_GUEST_THREAD_CONTEXT_OK);
    assert(tp_valid==0 && tp==0u);

    assert(re_guest_thread_context_save(NULL,&live,0u,0)==RE_GUEST_THREAD_CONTEXT_E_ARGUMENT);
    assert(re_guest_thread_context_save(&a,NULL,0u,0)==RE_GUEST_THREAD_CONTEXT_E_ARGUMENT);
    assert(re_guest_thread_context_save(&a,&live,0u,2)==RE_GUEST_THREAD_CONTEXT_E_ARGUMENT);
    assert(re_guest_thread_context_restore(&a,NULL,&tp,&tp_valid)==RE_GUEST_THREAD_CONTEXT_E_ARGUMENT);
    a.active=0u;
    assert(re_guest_thread_context_save(&a,&live,0u,0)==RE_GUEST_THREAD_CONTEXT_E_STATE);
    assert(re_guest_thread_context_restore(&a,&restored,&tp,&tp_valid)==RE_GUEST_THREAD_CONTEXT_E_STATE);
    assert(re_guest_thread_context_get_tp(NULL,&tp)==RE_GUEST_THREAD_CONTEXT_E_ARGUMENT);
    puts("Guest thread context save/restore isolation tests: PASS");
    return 0;
}
