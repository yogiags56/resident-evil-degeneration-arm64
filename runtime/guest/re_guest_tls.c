#include "re_guest_tls.h"
#include <string.h>
REGUESTTLSStatus re_guest_tls_create(REGUESTTLSBLOCK *block,
    REGUESTMEMORY *memory,uint32_t guest_base,void *host_storage,
    size_t block_size,const void *template_bytes,size_t template_size,
    size_t thread_pointer_offset) {
    REGUESTTLSBLOCK pending;
    uint64_t end=(uint64_t)guest_base+(uint64_t)block_size;
    if(!block||!memory||!host_storage||(!template_bytes&&template_size))
        return RE_GUEST_TLS_E_ARGUMENT;
    if(block->active)return RE_GUEST_TLS_E_STATE;
    if(!block_size||template_size>block_size||
       thread_pointer_offset>=block_size||
       block_size>0x100000000ULL||
       (guest_base&7u)!=0u||(thread_pointer_offset&7u)!=0u||
       end>0x100000000ULL||
       (uint64_t)thread_pointer_offset>0xFFFFFFFFULL-(uint64_t)guest_base)
        return RE_GUEST_TLS_E_LAYOUT;
    if(re_guest_memory_map_ex(memory,guest_base,(uint64_t)block_size,
       host_storage,RE_GUEST_MEM_READ|RE_GUEST_MEM_WRITE,
       RE_GUEST_MEM_TYPE_NORMAL)!=RE_GUEST_MEM_OK)
        return RE_GUEST_TLS_E_MEMORY;
    memset(host_storage,0,block_size);
    if(template_size)memcpy(host_storage,template_bytes,template_size);
    memset(&pending,0,sizeof(pending));
    pending.guest_base=guest_base;
    pending.thread_pointer=guest_base+(uint32_t)thread_pointer_offset;
    pending.block_size=block_size;
    pending.template_size=template_size;
    pending.active=1u;
    *block=pending;
    return RE_GUEST_TLS_OK;
}
REGUESTTLSStatus re_guest_tls_destroy(REGUESTTLSBLOCK *block,
    REGUESTMEMORY *memory) {
    if(!block||!memory)return RE_GUEST_TLS_E_ARGUMENT;
    if(!block->active)return RE_GUEST_TLS_E_STATE;
    if(re_guest_memory_unmap(memory,block->guest_base)!=RE_GUEST_MEM_OK)
        return RE_GUEST_TLS_E_MEMORY;
    memset(block,0,sizeof(*block));
    return RE_GUEST_TLS_OK;
}
