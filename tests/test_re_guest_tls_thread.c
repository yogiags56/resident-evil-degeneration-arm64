#include "re_guest_tls_thread.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
int main(void) {
 REGUESTTLSREGISTRY registry;REGUESTTLSBLOCK unused={0};REGUESTTLSTHREAD a={0},b={0},small={0};
 REGUESTMEMORY memory;const REGUESTTLSDTVENTRY *ea=NULL,*eb=NULL;
 _Alignas(4096) uint8_t arena_a[4096],arena_b[4096],arena_small[63];
 const uint8_t image_a[]={0x11,0x22,0x33,0x44},image_b[]={0x91,0x82,0x73};
 uint32_t ma=0,mb=0;
 (void)unused;
 re_guest_tls_registry_init(&registry);re_guest_memory_init(&memory);
 assert(re_guest_tls_register_module(&registry,16,64,sizeof(image_a),image_a,&ma)==RE_GUEST_TLS_MODULE_OK);
 assert(re_guest_tls_register_module(&registry,32,96,sizeof(image_b),image_b,&mb)==RE_GUEST_TLS_MODULE_OK);
 assert(re_guest_tls_thread_init(&a,0x63000000,arena_a,sizeof(arena_a))==RE_GUEST_TLS_THREAD_OK);
 assert(re_guest_tls_thread_init(&b,0x63010000,arena_b,sizeof(arena_b))==RE_GUEST_TLS_THREAD_OK);
 assert(re_guest_tls_thread_allocate(&a,&registry,&memory,ma,0,&ea)==RE_GUEST_TLS_THREAD_OK);
 assert(ea&&ea->module_id==ma&&ea->guest_base==0x63000000u);
 assert(ea->thread_pointer_offset==0u);
 assert(memcmp(arena_a,image_a,sizeof(image_a))==0);
 for(size_t i=sizeof(image_a);i<64u;i++)assert(arena_a[i]==0u);
 assert(re_guest_tls_thread_allocate(&a,&registry,&memory,mb,8,&ea)==RE_GUEST_TLS_THREAD_OK);
 assert(ea&&ea->module_id==mb&&ea->guest_base==0x63000040u);
 assert(ea->thread_pointer_offset==8u);
 assert(((uintptr_t)(arena_a+64u)%32u)==0u);
 assert(re_guest_tls_thread_allocate(&a,&registry,&memory,ma,0,&ea)==RE_GUEST_TLS_THREAD_E_STATE);
 assert(re_guest_tls_thread_allocate(&b,&registry,&memory,ma,0,&eb)==RE_GUEST_TLS_THREAD_OK);
 assert(eb&&eb->guest_base==0x63010000u&&eb->guest_base!=0x63000000u);
 assert(re_guest_tls_thread_init(&small,0x63020000,arena_small,sizeof(arena_small))==RE_GUEST_TLS_THREAD_OK);
 assert(re_guest_tls_thread_allocate(&small,&registry,&memory,ma,0,&ea)==RE_GUEST_TLS_THREAD_E_CAPACITY);
 assert(small.block_count==0u&&small.dtv.count==0u);
 assert(re_guest_memory_region_count(&memory)==3u);
 assert(re_guest_tls_thread_destroy(&a,&memory)==RE_GUEST_TLS_THREAD_OK);
 assert(re_guest_tls_thread_destroy(&b,&memory)==RE_GUEST_TLS_THREAD_OK);
 assert(re_guest_tls_thread_destroy(&small,&memory)==RE_GUEST_TLS_THREAD_OK);
 assert(re_guest_memory_region_count(&memory)==0u);

 /* Reject guest arenas whose end would exceed the 32-bit guest address space. */
 {
  REGUESTTLSTHREAD invalid={0};
  _Alignas(4096) uint8_t invalid_arena[4096];
  assert(re_guest_tls_thread_init(&invalid,0xfffff000u,invalid_arena,sizeof(invalid_arena)+1u)==RE_GUEST_TLS_THREAD_E_LAYOUT);
  assert(invalid.active==0u);
 }
 /* Corrupt block/DTV counts must be rejected before array access. */
 {
  REGUESTTLSTHREAD corrupt_count={0};
  _Alignas(4096) uint8_t count_arena[4096];
  const REGUESTTLSDTVENTRY *count_entry=NULL;
  assert(re_guest_tls_thread_init(&corrupt_count,0x63050000,count_arena,sizeof(count_arena))==RE_GUEST_TLS_THREAD_OK);
  assert(re_guest_tls_thread_allocate(&corrupt_count,&registry,&memory,ma,0,&count_entry)==RE_GUEST_TLS_THREAD_OK);
  corrupt_count.block_count=RE_GUEST_TLS_THREAD_MAX_BLOCKS+1u;
  assert(re_guest_tls_thread_destroy(&corrupt_count,&memory)==RE_GUEST_TLS_THREAD_E_DTV);
  corrupt_count.block_count=1u;
  assert(re_guest_tls_thread_destroy(&corrupt_count,&memory)==RE_GUEST_TLS_THREAD_OK);
 }
 /* DTV corruption must be detected before the guest mapping is removed. */
 {
  REGUESTTLSTHREAD corrupt={0};
  _Alignas(4096) uint8_t corrupt_arena[4096];
  const REGUESTTLSDTVENTRY *corrupt_entry;
  assert(re_guest_tls_thread_init(&corrupt,0x63040000,corrupt_arena,sizeof(corrupt_arena))==RE_GUEST_TLS_THREAD_OK);
  assert(re_guest_tls_thread_allocate(&corrupt,&registry,&memory,ma,0,&corrupt_entry)==RE_GUEST_TLS_THREAD_OK);
  assert(corrupt.block_count==1u&&corrupt.dtv.count==1u);
  corrupt.dtv.entries[0].guest_base+=8u;
  assert(re_guest_tls_thread_destroy(&corrupt,&memory)==RE_GUEST_TLS_THREAD_E_DTV);
  assert(corrupt.active==1u&&corrupt.block_count==1u&&corrupt.dtv.count==1u);
  {
   void *mapped=NULL;
   assert(re_guest_memory_resolve(&memory,0x63040000u,1u,RE_GUEST_MEM_READ,&mapped)==RE_GUEST_MEM_OK);
   assert(mapped==corrupt_arena);
  }
  corrupt.dtv.entries[0].guest_base=corrupt.blocks[0].guest_base;
  assert(re_guest_tls_thread_destroy(&corrupt,&memory)==RE_GUEST_TLS_THREAD_OK);
 }
 /* A failed unmap must leave the thread active and retryable. */
 {
  REGUESTTLSTHREAD retry={0};
  _Alignas(4096) uint8_t retry_arena[4096];
  const REGUESTTLSDTVENTRY *retry_entry=NULL;
  assert(re_guest_tls_thread_init(&retry,0x63030000,retry_arena,sizeof(retry_arena))==RE_GUEST_TLS_THREAD_OK);
  assert(re_guest_tls_thread_allocate(&retry,&registry,&memory,ma,0,&retry_entry)==RE_GUEST_TLS_THREAD_OK);
  assert(retry.block_count==1u&&retry.dtv.count==1u);
  assert(re_guest_memory_unmap(&memory,retry.blocks[0].guest_base)==RE_GUEST_MEM_OK);
  assert(re_guest_tls_thread_destroy(&retry,&memory)==RE_GUEST_TLS_THREAD_E_MEMORY);
  assert(retry.active==1u&&retry.block_count==1u&&retry.dtv.count==1u);
  assert(re_guest_tls_thread_allocate(&retry,&registry,&memory,mb,0,&retry_entry)==RE_GUEST_TLS_THREAD_OK);
  assert(retry.block_count==2u&&retry.dtv.count==2u);
  assert(re_guest_memory_map_ex(&memory,retry.blocks[0].guest_base,retry.blocks[0].block_size,
      retry_arena,RE_GUEST_MEM_READ|RE_GUEST_MEM_WRITE,RE_GUEST_MEM_TYPE_NORMAL)==RE_GUEST_MEM_OK);
  assert(re_guest_tls_thread_destroy(&retry,&memory)==RE_GUEST_TLS_THREAD_OK);
  assert(retry.active==0u&&retry.block_count==0u&&retry.dtv.count==0u);
  assert(re_guest_memory_region_count(&memory)==0u);
 }
 puts("Guest TLS per-thread arena allocator tests: PASS");return 0;
}
