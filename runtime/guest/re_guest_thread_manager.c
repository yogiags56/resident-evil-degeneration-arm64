#include "re_guest_thread_manager.h"
#include <string.h>

static REGUESTTHREADSLOT *find_slot(REGUESTTHREADMANAGER *manager,uint32_t id) {
    if(!manager||!id)return NULL;
    for(size_t i=0u;i<RE_GUEST_THREAD_MANAGER_MAX_THREADS;i++) {
        REGUESTTHREADSLOT *slot=&manager->slots[i];
        if(slot->state!=RE_GUEST_THREAD_SLOT_FREE&&slot->thread_id==id)return slot;
    }
    return NULL;
}

static REGUESTTHREADMANAGERStatus release_slot(REGUESTTHREADMANAGER *manager,
    REGUESTTHREADSLOT *slot) {
    if(!manager||!slot||slot->state==RE_GUEST_THREAD_SLOT_FREE)
        return RE_GUEST_THREAD_MANAGER_E_ARGUMENT;
    if(slot->tls.active&&re_guest_tls_thread_destroy(&slot->tls,manager->memory)!=
       RE_GUEST_TLS_THREAD_OK)return RE_GUEST_THREAD_MANAGER_E_TLS;
    memset(slot,0,sizeof(*slot));
    return RE_GUEST_THREAD_MANAGER_OK;
}

REGUESTTHREADMANAGERStatus re_guest_thread_manager_init(
    REGUESTTHREADMANAGER *manager,REGUESTMEM *memory,
    const REGUESTPTHREADKEYREGISTRY *pthread_registry,
    const REGUESTTHREADARENA *arenas,size_t arena_count) {
    if(!manager||!memory||!memory->bytes||!pthread_registry||!pthread_registry->active||
       !arenas||!arena_count||arena_count>RE_GUEST_THREAD_MANAGER_MAX_THREADS)
        return RE_GUEST_THREAD_MANAGER_E_ARGUMENT;
    memset(manager,0,sizeof(*manager));
    manager->memory=memory;
    manager->pthread_registry=pthread_registry;
    manager->next_thread_id=1u;
    for(size_t i=0u;i<arena_count;i++) {
        manager->slots[i].tls.host_arena=(uint8_t *)arenas[i].host_arena;
        manager->slots[i].tls.host_capacity=arenas[i].host_capacity;
        manager->slots[i].tls.guest_base=arenas[i].guest_base;
    }
    manager->active=1u;
    return RE_GUEST_THREAD_MANAGER_OK;
}

REGUESTTHREADMANAGERStatus re_guest_thread_manager_create(
    REGUESTTHREADMANAGER *manager,uint32_t entry,int thumb,
    uint32_t stack_top,int detached,uint32_t *thread_id_out) {
    REGUESTTHREADSLOT *slot=NULL;
    uint8_t *arena;
    size_t capacity;
    uint32_t guest_base,id;
    if(thread_id_out)*thread_id_out=0u;
    if(!manager||!thread_id_out||(detached!=0&&detached!=1)||!stack_top||
       (stack_top&7u)!=0u)return RE_GUEST_THREAD_MANAGER_E_ARGUMENT;
    if(!manager->active)return RE_GUEST_THREAD_MANAGER_E_STATE;
    for(size_t i=0u;i<RE_GUEST_THREAD_MANAGER_MAX_THREADS;i++) {
        if(manager->slots[i].state==RE_GUEST_THREAD_SLOT_FREE&&
           manager->slots[i].tls.host_arena&&manager->slots[i].tls.host_capacity) {
            slot=&manager->slots[i];break;
        }
    }
    if(!slot)return RE_GUEST_THREAD_MANAGER_E_CAPACITY;
    arena=slot->tls.host_arena;
    capacity=slot->tls.host_capacity;
    guest_base=slot->tls.guest_base;
    id=manager->next_thread_id;
    if(!id)return RE_GUEST_THREAD_MANAGER_E_CAPACITY;
    memset(slot,0,sizeof(*slot));
    if(re_guest_tls_thread_init(&slot->tls,guest_base,arena,capacity)!=
       RE_GUEST_TLS_THREAD_OK) {
        slot->tls.host_arena=arena;
        slot->tls.host_capacity=capacity;
        slot->tls.guest_base=guest_base;
        return RE_GUEST_THREAD_MANAGER_E_TLS;
    }
    if(re_guest_thread_context_init(&slot->context,entry,thumb)!=
       RE_GUEST_THREAD_CONTEXT_OK) {
        (void)re_guest_tls_thread_destroy(&slot->tls,manager->memory);
        memset(slot,0,sizeof(*slot));
        slot->tls.host_arena=arena;slot->tls.host_capacity=capacity;
        slot->tls.guest_base=guest_base;
        return RE_GUEST_THREAD_MANAGER_E_CONTEXT;
    }
    slot->context.cpu.r[13]=stack_top;
    slot->thread_id=id;
    slot->detached=(uint8_t)detached;
    slot->state=detached?RE_GUEST_THREAD_SLOT_DETACHED:RE_GUEST_THREAD_SLOT_JOINABLE;
    manager->next_thread_id++;
    if(!manager->next_thread_id)manager->next_thread_id=0u;
    *thread_id_out=id;
    return RE_GUEST_THREAD_MANAGER_OK;
}

REGUESTTHREADMANAGERStatus re_guest_thread_manager_get(
    REGUESTTHREADMANAGER *manager,uint32_t thread_id,
    REGUESTTHREADCONTEXT **context_out) {
    REGUESTTHREADSLOT *slot;
    if(!manager||!context_out||!thread_id)return RE_GUEST_THREAD_MANAGER_E_ARGUMENT;
    *context_out=NULL;
    if(!manager->active)return RE_GUEST_THREAD_MANAGER_E_STATE;
    slot=find_slot(manager,thread_id);
    if(!slot||slot->state==RE_GUEST_THREAD_SLOT_TERMINATED)
        return RE_GUEST_THREAD_MANAGER_E_ID;
    *context_out=&slot->context;
    return RE_GUEST_THREAD_MANAGER_OK;
}

REGUESTTHREADMANAGERStatus re_guest_thread_manager_exit(
    REGUESTTHREADMANAGER *manager,uint32_t thread_id,uint32_t exit_value,
    uint32_t max_destructor_passes,REGUESTPTHREADDESTRUCTORINVOKE invoke,
    void *user_data) {
    REGUESTTHREADSLOT *slot;
    REGUESTTHREADCONTEXTStatus status;
    if(!manager||!thread_id)return RE_GUEST_THREAD_MANAGER_E_ARGUMENT;
    if(!manager->active)return RE_GUEST_THREAD_MANAGER_E_STATE;
    slot=find_slot(manager,thread_id);
    if(!slot||slot->state==RE_GUEST_THREAD_SLOT_TERMINATED)
        return RE_GUEST_THREAD_MANAGER_E_ID;
    status=re_guest_thread_context_exit(&slot->context,manager->pthread_registry,
        exit_value,max_destructor_passes,invoke,user_data);
    if(status!=RE_GUEST_THREAD_CONTEXT_OK)return RE_GUEST_THREAD_MANAGER_E_CONTEXT;
    if(slot->detached)return release_slot(manager,slot);
    slot->state=RE_GUEST_THREAD_SLOT_TERMINATED;
    return RE_GUEST_THREAD_MANAGER_OK;
}

REGUESTTHREADMANAGERStatus re_guest_thread_manager_join(
    REGUESTTHREADMANAGER *manager,uint32_t thread_id,uint32_t *exit_value_out) {
    REGUESTTHREADSLOT *slot;
    uint32_t value;
    if(!manager||!thread_id||!exit_value_out)return RE_GUEST_THREAD_MANAGER_E_ARGUMENT;
    if(!manager->active)return RE_GUEST_THREAD_MANAGER_E_STATE;
    slot=find_slot(manager,thread_id);
    if(!slot)return RE_GUEST_THREAD_MANAGER_E_ID;
    if(slot->detached||slot->state!=RE_GUEST_THREAD_SLOT_TERMINATED)
        return RE_GUEST_THREAD_MANAGER_E_STATE;
    value=slot->context.exit_value;
    if(release_slot(manager,slot)!=RE_GUEST_THREAD_MANAGER_OK)
        return RE_GUEST_THREAD_MANAGER_E_TLS;
    *exit_value_out=value;
    return RE_GUEST_THREAD_MANAGER_OK;
}
