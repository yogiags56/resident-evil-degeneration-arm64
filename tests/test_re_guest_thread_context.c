#include "re_guest_thread_context.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>

int main(void) {
    REGUESTTHREADCONTEXT a={0},b={0};
    uint32_t tp=0u;
    assert(re_guest_thread_context_init(&a,0x1000u,0)==RE_GUEST_THREAD_CONTEXT_OK);
    assert(re_guest_thread_context_init(&b,0x2001u,1)==RE_GUEST_THREAD_CONTEXT_OK);
    assert(a.cpu.r[15]==0x1000u && a.cpu.thumb==0u);
    assert(b.cpu.r[15]==0x2000u && b.cpu.thumb==1u);
    assert(re_guest_thread_context_get_tp(&a,&tp)==RE_GUEST_THREAD_CONTEXT_E_TP_UNSET);
    assert(re_guest_thread_context_set_tp(&a,0x63000008u)==RE_GUEST_THREAD_CONTEXT_OK);
    assert(re_guest_thread_context_set_tp(&b,0x64000018u)==RE_GUEST_THREAD_CONTEXT_OK);
    assert(re_guest_thread_context_get_tp(&a,&tp)==RE_GUEST_THREAD_CONTEXT_OK && tp==0x63000008u);
    assert(re_guest_thread_context_get_tp(&b,&tp)==RE_GUEST_THREAD_CONTEXT_OK && tp==0x64000018u);
    a.cpu.r[0]=0xaaaaaaaau;
    b.cpu.r[0]=0xbbbbbbbbu;
    assert(a.cpu.r[0]!=b.cpu.r[0]);
    assert(re_guest_thread_context_clear_tp(&a)==RE_GUEST_THREAD_CONTEXT_OK);
    assert(re_guest_thread_context_get_tp(&a,&tp)==RE_GUEST_THREAD_CONTEXT_E_TP_UNSET);
    assert(re_guest_thread_context_get_tp(&b,&tp)==RE_GUEST_THREAD_CONTEXT_OK && tp==0x64000018u);
    a.active=0u;
    assert(re_guest_thread_context_set_tp(&a,1u)==RE_GUEST_THREAD_CONTEXT_E_STATE);
    assert(re_guest_thread_context_get_tp(NULL,&tp)==RE_GUEST_THREAD_CONTEXT_E_ARGUMENT);
    puts("Guest thread context isolation tests: PASS");
    return 0;
}
