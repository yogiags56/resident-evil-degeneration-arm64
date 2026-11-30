#include "re_guest_trampoline.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
typedef struct { uint8_t memory[64]; uint32_t base; int stage; int releases; } Backend;
static int alloc_rw(void *ctx,size_t n,void **token,uint32_t *base,void **alias) {
 Backend *b=ctx;if(n>sizeof(b->memory)||b->stage) return 0;
 b->stage=1;*token=b;*base=b->base;*alias=b->memory;return 1;
}
static int sync_icache(void *ctx,void *alias,size_t n) {
 Backend *b=ctx;(void)alias;(void)n;if(b->stage!=1)return 0;b->stage=2;return 1;
}
static int seal_rx(void *ctx,void *token,uint32_t base,size_t n) {
 Backend *b=ctx;(void)token;(void)base;(void)n;if(b->stage!=2)return 0;b->stage=3;return 1;
}
static void release_mem(void *ctx,void *token,uint32_t base,size_t n) {
 Backend *b=ctx;(void)token;(void)base;(void)n;b->releases++;b->stage=0;
}
int main(void) {
 Backend b={{0},0x8000u,0,0};
 REGUESTTRAMPOLINE t;
 REGUESTTRAMPOLINEOPS ops={&b,alloc_rw,sync_icache,seal_rx,release_mem};
 const uint8_t code[8]={1,2,3,4,5,6,7,8};
 uint32_t fp=0;
 memset(&t,0,sizeof(t));
 assert(re_guest_trampoline_publish(&ops,code,sizeof(code),0,0,&t)==RE_GUEST_TRAMPOLINE_OK);
 assert(b.stage==3&&memcmp(b.memory,code,sizeof(code))==0&&t.sealed);
 assert(re_guest_trampoline_acquire(&t,&fp)==RE_GUEST_TRAMPOLINE_OK&&fp==0x8000u);
 assert(re_guest_trampoline_destroy(&ops,&t)==RE_GUEST_TRAMPOLINE_E_BUSY);
 assert(re_guest_trampoline_release_call(&t)==RE_GUEST_TRAMPOLINE_OK);
 assert(re_guest_trampoline_destroy(&ops,&t)==RE_GUEST_TRAMPOLINE_OK);
 assert(b.releases==1&&!t.token&&!t.sealed);

 /* Backend failure at cache synchronization rolls back the allocation. */
 b.stage=0;
 ops.sync_instruction_cache=(int (*)(void*,void*,size_t))0;
 assert(re_guest_trampoline_publish(&ops,code,sizeof(code),0,0,&t)==RE_GUEST_TRAMPOLINE_E_ARGUMENT);
 assert(b.releases==1);
 /* Reject malformed entry alignment before touching the backend. */
 ops.sync_instruction_cache=sync_icache;
 assert(re_guest_trampoline_publish(&ops,code,sizeof(code),2,0,&t)==RE_GUEST_TRAMPOLINE_E_RANGE);
 assert(b.stage==0);
 puts("Guest trampoline lifecycle tests: PASS");
 return 0;
}
