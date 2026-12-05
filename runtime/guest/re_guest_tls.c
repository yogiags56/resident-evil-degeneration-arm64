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

static int tls_power_of_two(uint32_t value) {
    return value != 0u && (value & (value - 1u)) == 0u;
}
REGUESTTLSStatus re_guest_tls_create_from_elf(REGUESTTLSBLOCK *block,
    REGUESTMEMORY *memory,uint32_t guest_base,void *host_storage,
    size_t host_capacity,const uint8_t *elf_bytes,size_t elf_size,
    const REGUESTELF32IMAGE *image,size_t thread_pointer_offset) {
    const REGUESTELF32PROGRAMHEADER *tls;
    uint64_t source_end;
    uint32_t alignment;
    uintptr_t source_start,source_limit,destination_start,destination_limit;
    if(!block||!memory||!host_storage||!elf_bytes||!image)
        return RE_GUEST_TLS_E_ARGUMENT;
    if(block->active)return RE_GUEST_TLS_E_STATE;
    if(!image->tls_present)return RE_GUEST_TLS_E_ELF;
    tls=&image->tls;
    if(!tls->memory_size||tls->file_size>tls->memory_size||
       tls->memory_size>host_capacity||
       tls->offset>(uint64_t)elf_size||
       tls->file_size>(uint64_t)elf_size-(uint64_t)tls->offset)
        return RE_GUEST_TLS_E_CAPACITY;
    alignment=tls->alignment>1u?tls->alignment:1u;
    if(!tls_power_of_two(alignment))return RE_GUEST_TLS_E_LAYOUT;
    if(alignment<8u)alignment=8u;
    if(((uint64_t)guest_base%(uint64_t)alignment)!=0u||
       ((uintptr_t)host_storage%(uintptr_t)alignment)!=0u)
        return RE_GUEST_TLS_E_LAYOUT;
    source_start=(uintptr_t)(elf_bytes+(size_t)tls->offset);
    if((uintptr_t)tls->file_size>UINTPTR_MAX-source_start)
        return RE_GUEST_TLS_E_ELF;
    source_limit=source_start+(uintptr_t)tls->file_size;
    destination_start=(uintptr_t)host_storage;
    if(host_capacity>UINTPTR_MAX-destination_start)
        return RE_GUEST_TLS_E_ARGUMENT;
    destination_limit=destination_start+(uintptr_t)host_capacity;
    if(tls->file_size&&source_start<destination_limit&&
       destination_start<source_limit)
        return RE_GUEST_TLS_E_ARGUMENT;
    source_end=(uint64_t)tls->offset+(uint64_t)tls->file_size;
    if(source_end>(uint64_t)elf_size)return RE_GUEST_TLS_E_ELF;
    return re_guest_tls_create(block,memory,guest_base,host_storage,
        (size_t)tls->memory_size,elf_bytes+(size_t)tls->offset,
        (size_t)tls->file_size,thread_pointer_offset);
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
