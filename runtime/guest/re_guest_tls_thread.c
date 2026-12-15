#include "re_guest_tls_thread.h"
#include <string.h>
#include <stdint.h>
static int align_up_size(size_t value,size_t alignment,size_t *out) {
    size_t mask=alignment-1u;
    if(value>SIZE_MAX-mask)return 0;
    *out=(value+mask)&~mask;
    return 1;
}
REGUESTTLSTHREADStatus re_guest_tls_thread_init(REGUESTTLSTHREAD *t,
    uint32_t guest_base,void *host_arena,size_t host_capacity) {
    if(!t||!host_arena||!host_capacity)return RE_GUEST_TLS_THREAD_E_ARGUMENT;
    if(t->active)return RE_GUEST_TLS_THREAD_E_STATE;
    if(((uintptr_t)host_arena%(uintptr_t)RE_GUEST_TLS_THREAD_ARENA_ALIGNMENT)!=0u||
       (guest_base%(uint32_t)RE_GUEST_TLS_THREAD_ARENA_ALIGNMENT)!=0u||
       (uint64_t)host_capacity>(0x100000000ULL-(uint64_t)guest_base))
        return RE_GUEST_TLS_THREAD_E_LAYOUT;
    memset(t,0,sizeof(*t));
    re_guest_tls_dtv_init(&t->dtv);
    t->host_arena=(uint8_t *)host_arena;
    t->host_capacity=host_capacity;
    t->guest_base=guest_base;
    t->active=1u;
    return RE_GUEST_TLS_THREAD_OK;
}
REGUESTTLSTHREADStatus re_guest_tls_thread_allocate(REGUESTTLSTHREAD *t,
    const REGUESTTLSREGISTRY *registry,REGUESTMEMORY *memory,
    uint32_t module_id,size_t tp_offset,const REGUESTTLSDTVENTRY **entry_out) {
    const REGUESTTLSMODULE *m;
    REGUESTTLSBLOCK pending={0};
    const REGUESTTLSDTVENTRY *entry;
    size_t alignment,offset,end;
    uint64_t guest_address;
    if(entry_out)*entry_out=NULL;
    if(!t||!registry||!memory||!t->active||!module_id)
        return RE_GUEST_TLS_THREAD_E_ARGUMENT;
    if(!t->host_arena||!t->host_capacity||
       t->block_count>RE_GUEST_TLS_THREAD_MAX_BLOCKS||
       t->dtv.count>RE_GUEST_TLS_MAX_DTV_ENTRIES||
       t->block_count!=t->dtv.count||
       t->arena_used>t->host_capacity)
        return RE_GUEST_TLS_THREAD_E_STATE;
    if(re_guest_tls_dtv_lookup(&t->dtv,module_id))
        return RE_GUEST_TLS_THREAD_E_STATE;
    m=re_guest_tls_find_module(registry,module_id);
    if(!m)return RE_GUEST_TLS_THREAD_E_MODULE;
    if(t->block_count>=RE_GUEST_TLS_THREAD_MAX_BLOCKS)
        return RE_GUEST_TLS_THREAD_E_CAPACITY;
    alignment=m->alignment<8u?8u:(size_t)m->alignment;
    if(!align_up_size(t->arena_used,alignment,&offset)||
       m->memory_size>SIZE_MAX-offset)
        return RE_GUEST_TLS_THREAD_E_LAYOUT;
    end=offset+m->memory_size;
    if(end>t->host_capacity||tp_offset>=m->memory_size||(tp_offset&7u)!=0u)
        return RE_GUEST_TLS_THREAD_E_CAPACITY;
    guest_address=(uint64_t)t->guest_base+(uint64_t)offset;
    if(guest_address>0xffffffffULL||
       (uint64_t)m->memory_size>(0x100000000ULL-guest_address))
        return RE_GUEST_TLS_THREAD_E_LAYOUT;
    if(re_guest_tls_create(&pending,memory,(uint32_t)guest_address,
       t->host_arena+offset,m->memory_size,m->template_bytes,m->file_size,
       tp_offset)!=RE_GUEST_TLS_OK)
        return RE_GUEST_TLS_THREAD_E_MEMORY;
    if(re_guest_tls_dtv_bind(&t->dtv,registry,module_id,&pending)!=RE_GUEST_TLS_MODULE_OK) {
        (void)re_guest_tls_destroy(&pending,memory);
        return RE_GUEST_TLS_THREAD_E_DTV;
    }
    t->blocks[t->block_count]=pending;
    t->module_ids[t->block_count]=module_id;
    t->block_count++;
    t->arena_used=end;
    entry=re_guest_tls_dtv_lookup(&t->dtv,module_id);
    if(entry_out)*entry_out=entry;
    return RE_GUEST_TLS_THREAD_OK;
}
REGUESTTLSTHREADStatus re_guest_tls_thread_destroy(REGUESTTLSTHREAD *t,
    REGUESTMEMORY *memory) {
    if(!t||!memory)return RE_GUEST_TLS_THREAD_E_ARGUMENT;
    if(!t->active)return RE_GUEST_TLS_THREAD_E_STATE;
    if(t->block_count>RE_GUEST_TLS_THREAD_MAX_BLOCKS||
       t->dtv.count>RE_GUEST_TLS_MAX_DTV_ENTRIES||
       t->block_count!=t->dtv.count)
        return RE_GUEST_TLS_THREAD_E_DTV;
    while(t->block_count>0u) {
        size_t index=t->block_count-1u;
        uint32_t module_id=t->module_ids[index];
        const REGUESTTLSDTVENTRY *entry;
        if(!module_id||!t->blocks[index].active)
            return RE_GUEST_TLS_THREAD_E_DTV;
        entry=re_guest_tls_dtv_lookup(&t->dtv,module_id);
        if(!entry||entry->guest_base!=t->blocks[index].guest_base||
           entry->thread_pointer!=t->blocks[index].thread_pointer||
           entry->thread_pointer_offset!=(size_t)((uint64_t)t->blocks[index].thread_pointer-
                                                   (uint64_t)t->blocks[index].guest_base)||
           entry->block_size!=t->blocks[index].block_size)
            return RE_GUEST_TLS_THREAD_E_DTV;
        if(re_guest_tls_destroy(&t->blocks[index],memory)!=RE_GUEST_TLS_OK)
            return RE_GUEST_TLS_THREAD_E_MEMORY;
        if(re_guest_tls_dtv_unbind(&t->dtv,module_id)!=RE_GUEST_TLS_MODULE_OK)
            return RE_GUEST_TLS_THREAD_E_DTV;
        memset(&t->blocks[index],0,sizeof(t->blocks[index]));
        t->module_ids[index]=0u;
        t->block_count--;
    }
    memset(t,0,sizeof(*t));
    return RE_GUEST_TLS_THREAD_OK;
}
