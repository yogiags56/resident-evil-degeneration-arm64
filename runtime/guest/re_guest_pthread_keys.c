#include "re_guest_pthread_keys.h"
#include <string.h>

static const REGUESTPTHREADKEYDEF *find_key(
    const REGUESTPTHREADKEYREGISTRY *registry,uint32_t key_id) {
    if(!registry||!registry->active||!key_id)return NULL;
    for(size_t i=0u;i<RE_GUEST_PTHREAD_KEYS_MAX;i++) {
        const REGUESTPTHREADKEYDEF *entry=&registry->entries[i];
        if(entry->active&&entry->key_id==key_id)return entry;
    }
    return NULL;
}

void re_guest_pthread_keys_registry_init(REGUESTPTHREADKEYREGISTRY *registry) {
    if(!registry)return;
    memset(registry,0,sizeof(*registry));
    registry->next_key_id=1u;
    registry->active=1u;
}

void re_guest_pthread_keys_thread_init(REGUESTPTHREADKEYTHREAD *thread) {
    if(thread)memset(thread,0,sizeof(*thread));
}

void re_guest_pthread_keys_thread_clear(REGUESTPTHREADKEYTHREAD *thread) {
    if(thread)memset(thread,0,sizeof(*thread));
}

REGUESTPTHREADKEYSStatus re_guest_pthread_key_create(
    REGUESTPTHREADKEYREGISTRY *registry,uint32_t destructor_guest_address,
    uint32_t *key_out) {
    size_t free_slot=RE_GUEST_PTHREAD_KEYS_MAX;
    uint32_t candidate;
    if(!registry||!key_out)return RE_GUEST_PTHREAD_KEYS_E_ARGUMENT;
    *key_out=0u;
    if(!registry->active)return RE_GUEST_PTHREAD_KEYS_E_STATE;
    for(size_t i=0u;i<RE_GUEST_PTHREAD_KEYS_MAX;i++)
        if(!registry->entries[i].active){free_slot=i;break;}
    if(free_slot==RE_GUEST_PTHREAD_KEYS_MAX)
        return RE_GUEST_PTHREAD_KEYS_E_CAPACITY;
    candidate=registry->next_key_id;
    if(!candidate)candidate=1u;
    for(size_t attempt=0u;attempt<=RE_GUEST_PTHREAD_KEYS_MAX;attempt++) {
        if(!find_key(registry,candidate))break;
        candidate++;
        if(!candidate)candidate=1u;
    }
    if(find_key(registry,candidate))return RE_GUEST_PTHREAD_KEYS_E_CAPACITY;
    registry->entries[free_slot].key_id=candidate;
    registry->entries[free_slot].destructor_guest_address=destructor_guest_address;
    registry->entries[free_slot].active=1u;
    registry->next_key_id=candidate+1u;
    if(!registry->next_key_id)registry->next_key_id=1u;
    *key_out=candidate;
    return RE_GUEST_PTHREAD_KEYS_OK;
}

REGUESTPTHREADKEYSStatus re_guest_pthread_key_delete(
    REGUESTPTHREADKEYREGISTRY *registry,uint32_t key_id) {
    if(!registry||!key_id)return RE_GUEST_PTHREAD_KEYS_E_ARGUMENT;
    if(!registry->active)return RE_GUEST_PTHREAD_KEYS_E_STATE;
    for(size_t i=0u;i<RE_GUEST_PTHREAD_KEYS_MAX;i++) {
        REGUESTPTHREADKEYDEF *entry=&registry->entries[i];
        if(entry->active&&entry->key_id==key_id) {
            memset(entry,0,sizeof(*entry));
            return RE_GUEST_PTHREAD_KEYS_OK;
        }
    }
    return RE_GUEST_PTHREAD_KEYS_E_KEY;
}

REGUESTPTHREADKEYSStatus re_guest_pthread_setspecific(
    const REGUESTPTHREADKEYREGISTRY *registry,REGUESTPTHREADKEYTHREAD *thread,
    uint32_t key_id,uint32_t guest_value) {
    size_t free_slot=RE_GUEST_PTHREAD_KEY_VALUES_MAX;
    if(!registry||!thread||!key_id)return RE_GUEST_PTHREAD_KEYS_E_ARGUMENT;
    if(!registry->active)return RE_GUEST_PTHREAD_KEYS_E_STATE;
    if(!find_key(registry,key_id))return RE_GUEST_PTHREAD_KEYS_E_KEY;
    for(size_t i=0u;i<RE_GUEST_PTHREAD_KEY_VALUES_MAX;i++) {
        REGUESTPTHREADKEYVALUE *entry=&thread->values[i];
        if(entry->key_id==key_id) {
            if(guest_value)entry->value=guest_value;
            else memset(entry,0,sizeof(*entry));
            return RE_GUEST_PTHREAD_KEYS_OK;
        }
        if(!entry->key_id||!find_key(registry,entry->key_id))free_slot=i;
    }
    if(!guest_value)return RE_GUEST_PTHREAD_KEYS_OK;
    if(free_slot==RE_GUEST_PTHREAD_KEY_VALUES_MAX)
        return RE_GUEST_PTHREAD_KEYS_E_CAPACITY;
    thread->values[free_slot].key_id=key_id;
    thread->values[free_slot].value=guest_value;
    return RE_GUEST_PTHREAD_KEYS_OK;
}

REGUESTPTHREADKEYSStatus re_guest_pthread_getspecific(
    const REGUESTPTHREADKEYREGISTRY *registry,
    const REGUESTPTHREADKEYTHREAD *thread,uint32_t key_id,
    uint32_t *guest_value_out) {
    if(!registry||!thread||!key_id||!guest_value_out)
        return RE_GUEST_PTHREAD_KEYS_E_ARGUMENT;
    *guest_value_out=0u;
    if(!registry->active)return RE_GUEST_PTHREAD_KEYS_E_STATE;
    if(!find_key(registry,key_id))return RE_GUEST_PTHREAD_KEYS_E_KEY;
    for(size_t i=0u;i<RE_GUEST_PTHREAD_KEY_VALUES_MAX;i++)
        if(thread->values[i].key_id==key_id) {
            *guest_value_out=thread->values[i].value;
            return RE_GUEST_PTHREAD_KEYS_OK;
        }
    return RE_GUEST_PTHREAD_KEYS_OK;
}

REGUESTPTHREADKEYSStatus re_guest_pthread_key_get_destructor(
    const REGUESTPTHREADKEYREGISTRY *registry,uint32_t key_id,
    uint32_t *destructor_guest_address_out) {
    const REGUESTPTHREADKEYDEF *entry;
    if(!registry||!key_id||!destructor_guest_address_out)
        return RE_GUEST_PTHREAD_KEYS_E_ARGUMENT;
    *destructor_guest_address_out=0u;
    if(!registry->active)return RE_GUEST_PTHREAD_KEYS_E_STATE;
    entry=find_key(registry,key_id);
    if(!entry)return RE_GUEST_PTHREAD_KEYS_E_KEY;
    *destructor_guest_address_out=entry->destructor_guest_address;
    return RE_GUEST_PTHREAD_KEYS_OK;
}


int re_guest_pthread_keys_collect_destructor_pass(
    const REGUESTPTHREADKEYREGISTRY *registry,REGUESTPTHREADKEYTHREAD *thread,
    REGUESTPTHREADDESTRUCTORCALL *calls,size_t call_capacity) {
    size_t required=0u,count=0u;
    if(!registry||!thread)return RE_GUEST_PTHREAD_KEYS_E_ARGUMENT;
    if(!registry->active)return RE_GUEST_PTHREAD_KEYS_E_STATE;
    /* Preflight capacity first: failure must not partially consume values. */
    for(size_t i=0u;i<RE_GUEST_PTHREAD_KEY_VALUES_MAX;i++) {
        const REGUESTPTHREADKEYVALUE *value=&thread->values[i];
        const REGUESTPTHREADKEYDEF *definition;
        if(!value->key_id||!value->value)continue;
        definition=find_key(registry,value->key_id);
        if(definition&&definition->destructor_guest_address)required++;
    }
    if(required>call_capacity|| (required&&!calls))
        return RE_GUEST_PTHREAD_KEYS_E_CAPACITY;
    for(size_t i=0u;i<RE_GUEST_PTHREAD_KEY_VALUES_MAX;i++) {
        REGUESTPTHREADKEYVALUE *value=&thread->values[i];
        const REGUESTPTHREADKEYDEF *definition;
        if(!value->key_id||!value->value)continue;
        definition=find_key(registry,value->key_id);
        if(!definition) {
            memset(value,0,sizeof(*value));
            continue;
        }
        if(!definition->destructor_guest_address)continue;
        calls[count].key_id=value->key_id;
        calls[count].destructor_guest_address=definition->destructor_guest_address;
        calls[count].guest_value=value->value;
        count++;
        memset(value,0,sizeof(*value));
    }
    return (int)count;
}


int re_guest_pthread_keys_run_destructor_iterations(
    const REGUESTPTHREADKEYREGISTRY *registry,REGUESTPTHREADKEYTHREAD *thread,
    uint32_t max_passes,REGUESTPTHREADDESTRUCTORINVOKE invoke,void *user_data) {
    REGUESTPTHREADDESTRUCTORCALL calls[RE_GUEST_PTHREAD_KEY_VALUES_MAX];
    int total=0;
    if(!registry||!thread||!invoke||!max_passes)
        return RE_GUEST_PTHREAD_KEYS_E_ARGUMENT;
    if(!registry->active)return RE_GUEST_PTHREAD_KEYS_E_STATE;
    for(uint32_t pass=0u;pass<max_passes;pass++) {
        int count=re_guest_pthread_keys_collect_destructor_pass(
            registry,thread,calls,RE_GUEST_PTHREAD_KEY_VALUES_MAX);
        if(count<0)return count;
        if(!count)break;
        {
            int callback_failed=0;
            for(int i=0;i<count;i++) {
                /* Finish the captured pass even if one guest callback fails.
                 * This prevents silently dropping later callbacks in the same pass.
                 * Do not start another pass after any callback failure. */
                if(invoke(calls[i].destructor_guest_address,
                          calls[i].guest_value,user_data)!=0)
                    callback_failed=1;
                if(total<INT32_MAX)total++;
            }
            if(callback_failed)return RE_GUEST_PTHREAD_KEYS_E_CALLBACK;
        }
    }
    return total;
}

int re_guest_pthread_keys_take_destructor(
    const REGUESTPTHREADKEYREGISTRY *registry,REGUESTPTHREADKEYTHREAD *thread,
    uint32_t *key_id_out,uint32_t *destructor_guest_address_out,
    uint32_t *guest_value_out) {
    if(!registry||!thread||!key_id_out||!destructor_guest_address_out||
       !guest_value_out)return RE_GUEST_PTHREAD_KEYS_E_ARGUMENT;
    *key_id_out=0u;
    *destructor_guest_address_out=0u;
    *guest_value_out=0u;
    if(!registry->active)return RE_GUEST_PTHREAD_KEYS_E_STATE;
    for(size_t i=0u;i<RE_GUEST_PTHREAD_KEY_VALUES_MAX;i++) {
        REGUESTPTHREADKEYVALUE *value=&thread->values[i];
        const REGUESTPTHREADKEYDEF *definition;
        if(!value->key_id||!value->value)continue;
        definition=find_key(registry,value->key_id);
        if(!definition) {
            /* A deleted key must not leave a stale value in this thread. */
            memset(value,0,sizeof(*value));
            continue;
        }
        if(!definition->destructor_guest_address) {
            /* POSIX keys without destructors retain their value until thread exit. */
            continue;
        }
        *key_id_out=value->key_id;
        *guest_value_out=value->value;
        *destructor_guest_address_out=definition->destructor_guest_address;
        memset(value,0,sizeof(*value));
        return 1;
    }
    return 0;
}
