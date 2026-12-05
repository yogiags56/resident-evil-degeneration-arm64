#define _GNU_SOURCE
#include "re_guest_android_trampoline_backend.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>

typedef struct {
    void *mapping;
    size_t mapping_size;
    uint32_t guest_base;
    REGUESTMEMORY *memory;
} REAndroidTrampolineAllocation;

static size_t round_to_page(size_t size,size_t page) {
    if (!size || !page || size > SIZE_MAX-(page-1u)) return 0u;
    return ((size+page-1u)/page)*page;
}
static int allocate_rw(void *context,size_t size,void **token,
    uint32_t *guest_base,void **writable_alias) {
    REAndroidTrampolineBackend *backend=(REAndroidTrampolineBackend *)context;
    REAndroidTrampolineAllocation *allocation;
    long page_value;
    size_t mapped_size;
    uint64_t next;
    void *mapping;
    if(token)*token=NULL;
    if(guest_base)*guest_base=0u;
    if(writable_alias)*writable_alias=NULL;
    if(!backend||!backend->memory||!token||!guest_base||!writable_alias||!size)
        return 0;
    page_value=sysconf(_SC_PAGESIZE);
    if(page_value<=0)return 0;
    mapped_size=round_to_page(size,(size_t)page_value);
    if(!mapped_size)return 0;
    mapping=mmap(NULL,mapped_size,PROT_READ|PROT_WRITE,
                 MAP_PRIVATE|MAP_ANONYMOUS,-1,0);
    if(mapping==MAP_FAILED)return 0;
    allocation=(REAndroidTrampolineAllocation *)calloc(1u,sizeof(*allocation));
    if(!allocation){munmap(mapping,mapped_size);return 0;}
    next=((uint64_t)backend->next_guest_base+((uint64_t)page_value-1u))&
         ~((uint64_t)page_value-1u);
    if(!next||next>UINT32_MAX||mapped_size>0x100000000ULL-next){
        free(allocation);munmap(mapping,mapped_size);return 0;
    }
    allocation->mapping=mapping;
    allocation->mapping_size=mapped_size;
    allocation->guest_base=(uint32_t)next;
    allocation->memory=backend->memory;
    if(re_guest_memory_map_ex(backend->memory,allocation->guest_base,
        mapped_size,mapping,RE_GUEST_MEM_READ|RE_GUEST_MEM_WRITE,
        RE_GUEST_MEM_TYPE_NORMAL)!=RE_GUEST_MEM_OK){
        free(allocation);munmap(mapping,mapped_size);return 0;
    }
    backend->next_guest_base=(uint32_t)(next+mapped_size);
    *token=allocation;*guest_base=allocation->guest_base;*writable_alias=mapping;
    return 1;
}
static int sync_instruction_cache(void *context,void *alias,size_t size) {
    (void)context;
    if(!alias||!size)return 0;
    __builtin___clear_cache((char *)alias,(char *)alias+size);
    return 1;
}
static int seal_rx(void *context,void *token,uint32_t guest_base,size_t size) {
    REAndroidTrampolineAllocation *allocation=(REAndroidTrampolineAllocation *)token;
    (void)context;(void)size;
    if(!allocation||allocation->guest_base!=guest_base||!allocation->mapping)
        return 0;
    if(mprotect(allocation->mapping,allocation->mapping_size,
                PROT_READ|PROT_EXEC)!=0)return 0;
    for(size_t i=0;i<RE_GUEST_MEMORY_MAX_REGIONS;i++){
        REGUESTMEMRegion *region=&allocation->memory->regions[i];
        if(region->active&&region->base==guest_base&&
           region->host==(uint8_t *)allocation->mapping&&
           region->size==allocation->mapping_size){
            region->permissions=RE_GUEST_MEM_READ|RE_GUEST_MEM_EXEC;
            return 1;
        }
    }
    (void)mprotect(allocation->mapping,allocation->mapping_size,
                   PROT_READ|PROT_WRITE);
    return 0;
}
static void release_allocation(void *context,void *token,
    uint32_t guest_base,size_t size) {
    REAndroidTrampolineAllocation *allocation=(REAndroidTrampolineAllocation *)token;
    (void)context;(void)size;
    if(!allocation)return;
    if(allocation->guest_base==guest_base&&allocation->memory){
        (void)re_guest_memory_unmap(allocation->memory,guest_base);
        if(allocation->mapping&&allocation->mapping_size)
            (void)munmap(allocation->mapping,allocation->mapping_size);
    }
    free(allocation);
}
int re_android_trampoline_backend_init(REAndroidTrampolineBackend *backend,
    REGUESTMEMORY *memory,uint32_t first_guest_base,REGUESTTRAMPOLINEOPS *ops) {
    if(!backend||!memory||!ops||!first_guest_base)return 0;
    memset(backend,0,sizeof(*backend));
    backend->memory=memory;backend->next_guest_base=first_guest_base;
    memset(ops,0,sizeof(*ops));
    ops->context=backend;ops->allocate_rw=allocate_rw;
    ops->sync_instruction_cache=sync_instruction_cache;
    ops->seal_rx=seal_rx;ops->release=release_allocation;
    return 1;
}
