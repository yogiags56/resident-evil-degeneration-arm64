#ifndef RE_GUEST_THREAD_MANAGER_H
#define RE_GUEST_THREAD_MANAGER_H
#include "re_guest_thread_context.h"
#include "re_guest_tls_thread.h"
#ifdef __cplusplus
extern "C" {
#endif

#define RE_GUEST_THREAD_MANAGER_MAX_THREADS 16u

typedef struct {
    void *host_arena;
    size_t host_capacity;
    uint32_t guest_base;
} REGUESTTHREADARENA;

typedef enum {
    RE_GUEST_THREAD_SLOT_FREE=0,
    RE_GUEST_THREAD_SLOT_JOINABLE=1,
    RE_GUEST_THREAD_SLOT_DETACHED=2,
    RE_GUEST_THREAD_SLOT_TERMINATED=3
} REGUESTTHREADSLOTSTATE;

typedef struct {
    REGUESTTHREADARENA arena;
    REGUESTTHREADCONTEXT context;
    REGUESTTLSTHREAD tls;
    uint32_t thread_id;
    uint8_t state;
    uint8_t detached;
} REGUESTTHREADSLOT;

typedef struct {
    REGUESTTHREADSLOT slots[RE_GUEST_THREAD_MANAGER_MAX_THREADS];
    REGUESTMEMORY *memory;
    const REGUESTPTHREADKEYREGISTRY *pthread_registry;
    uint32_t next_thread_id;
    uint8_t active;
} REGUESTTHREADMANAGER;

typedef enum {
    RE_GUEST_THREAD_MANAGER_OK=0,
    RE_GUEST_THREAD_MANAGER_E_ARGUMENT=-970,
    RE_GUEST_THREAD_MANAGER_E_STATE=-971,
    RE_GUEST_THREAD_MANAGER_E_CAPACITY=-972,
    RE_GUEST_THREAD_MANAGER_E_ID=-973,
    RE_GUEST_THREAD_MANAGER_E_TLS=-974,
    RE_GUEST_THREAD_MANAGER_E_CONTEXT=-975
} REGUESTTHREADMANAGERStatus;

REGUESTTHREADMANAGERStatus re_guest_thread_manager_init(
    REGUESTTHREADMANAGER *manager,REGUESTMEMORY *memory,
    const REGUESTPTHREADKEYREGISTRY *pthread_registry,
    const REGUESTTHREADARENA *arenas,size_t arena_count);
REGUESTTHREADMANAGERStatus re_guest_thread_manager_create(
    REGUESTTHREADMANAGER *manager,uint32_t entry,int thumb,
    uint32_t stack_top,int detached,uint32_t *thread_id_out);
REGUESTTHREADMANAGERStatus re_guest_thread_manager_allocate_tls(
    REGUESTTHREADMANAGER *manager,uint32_t thread_id,
    const REGUESTTLSREGISTRY *tls_registry,uint32_t module_id,
    size_t thread_pointer_offset,const REGUESTTLSDTVENTRY **entry_out);
/* Select a module's TP only after the guest ABI/loader has identified
 * which module defines the thread-pointer convention. Allocation alone never
 * changes the context TP. */
REGUESTTHREADMANAGERStatus re_guest_thread_manager_bind_tls_tp(
    REGUESTTHREADMANAGER *manager,uint32_t thread_id,uint32_t module_id);
REGUESTTHREADMANAGERStatus re_guest_thread_manager_get(
    REGUESTTHREADMANAGER *manager,uint32_t thread_id,
    REGUESTTHREADCONTEXT **context_out);
REGUESTTHREADMANAGERStatus re_guest_thread_manager_exit(
    REGUESTTHREADMANAGER *manager,uint32_t thread_id,uint32_t exit_value,
    uint32_t max_destructor_passes,REGUESTPTHREADDESTRUCTORINVOKE invoke,
    void *user_data);
REGUESTTHREADMANAGERStatus re_guest_thread_manager_join(
    REGUESTTHREADMANAGER *manager,uint32_t thread_id,uint32_t *exit_value_out);
#ifdef __cplusplus
}
#endif
#endif
