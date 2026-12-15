#include "re_guest_tls_modules.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
int main(void) {
 REGUESTTLSREGISTRY r;REGUESTTLSDTV a,b,bad_dtv;REGUESTTLSBLOCK ba={0},bb={0},bad={0};REGUESTMEMORY mem;
 _Alignas(16) uint8_t sa[64],sb[64],sx[16];const uint8_t ia[]={1,2,3,4},ib[]={9,8,7,6,5,4};uint32_t ma=0,mb=0;
 re_guest_tls_registry_init(&r);re_guest_tls_dtv_init(&a);re_guest_tls_dtv_init(&b);re_guest_tls_dtv_init(&bad_dtv);re_guest_memory_init(&mem);
 assert(re_guest_tls_register_module(&r,16,32,4,ia,&ma)==RE_GUEST_TLS_MODULE_OK);
 assert(re_guest_tls_register_module(&r,8,24,6,ib,&mb)==RE_GUEST_TLS_MODULE_OK);
 assert(ma==1u&&mb==2u&&r.count==2u&&re_guest_tls_find_module(&r,ma)->memory_size==32u);
 assert(re_guest_tls_register_module(&r,3,16,4,ia,&ma)==RE_GUEST_TLS_MODULE_E_LAYOUT);
 assert(re_guest_tls_register_module(&r,8,4,5,ia,&ma)==RE_GUEST_TLS_MODULE_E_LAYOUT);
 assert(re_guest_tls_create(&ba,&mem,0x62000000,sa,sizeof(sa),ia,sizeof(ia),8)==RE_GUEST_TLS_OK);
 assert(re_guest_tls_create(&bb,&mem,0x62000100,sb,sizeof(sb),ib,sizeof(ib),8)==RE_GUEST_TLS_OK);
 assert(re_guest_tls_dtv_bind(&a,&r,ma,&ba)==RE_GUEST_TLS_MODULE_OK);
 assert(re_guest_tls_dtv_bind(&a,&r,ma,&ba)==RE_GUEST_TLS_MODULE_E_DUPLICATE);
 assert(re_guest_tls_dtv_bind(&a,&r,mb,&bb)==RE_GUEST_TLS_MODULE_OK);
 assert(re_guest_tls_dtv_bind(&b,&r,99,&bb)==RE_GUEST_TLS_MODULE_E_NOT_FOUND);
 assert(re_guest_tls_dtv_bind(&b,&r,ma,&ba)==RE_GUEST_TLS_MODULE_OK);
 assert(a.count==2u&&b.count==1u&&re_guest_tls_dtv_lookup(&a,ma)->guest_base==0x62000000u);
 assert(re_guest_tls_dtv_lookup(&a,mb)->thread_pointer==bb.thread_pointer);
 assert(re_guest_tls_dtv_lookup(&a,ma)->thread_pointer_offset==8u);
 assert(re_guest_tls_dtv_lookup(&a,mb)->thread_pointer_offset==8u);
 assert(re_guest_tls_dtv_unbind(&a,ma)==RE_GUEST_TLS_MODULE_OK&&!re_guest_tls_dtv_lookup(&a,ma));
 assert(re_guest_tls_dtv_lookup(&b,ma)!=NULL);
 assert(re_guest_tls_create(&bad,&mem,0x62000200,sx,sizeof(sx),ia,sizeof(ia),0)==RE_GUEST_TLS_OK);
 assert(re_guest_tls_dtv_bind(&bad_dtv,&r,ma,&bad)==RE_GUEST_TLS_MODULE_E_LAYOUT);
 assert(bad_dtv.count==0u&&re_guest_tls_dtv_lookup(&b,ma)!=NULL);
 assert(re_guest_tls_destroy(&bad,&mem)==RE_GUEST_TLS_OK);
 assert(re_guest_tls_create(&bad,&mem,0x62000300,sx,sizeof(sx),ia,sizeof(ia),8)==RE_GUEST_TLS_OK);
 bad.thread_pointer=bad.guest_base+4u; /* Simulate corrupted guest descriptor; DTV must reject it. */
 assert(re_guest_tls_dtv_bind(&bad_dtv,&r,ma,&bad)==RE_GUEST_TLS_MODULE_E_LAYOUT);
 assert(bad_dtv.count==0u);
 assert(re_guest_tls_destroy(&bad,&mem)==RE_GUEST_TLS_OK);
 assert(re_guest_tls_destroy(&ba,&mem)==RE_GUEST_TLS_OK);assert(re_guest_tls_destroy(&bb,&mem)==RE_GUEST_TLS_OK);
 assert(re_guest_memory_region_count(&mem)==0u);puts("Guest TLS module registry and DTV tests: PASS");return 0;
}
