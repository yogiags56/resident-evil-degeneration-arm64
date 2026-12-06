#ifndef RE_GUEST_TLS_THREAD_H
#define RE_GUEST_TLS_THREAD_H
#include "re_guest_tls_modules.h"
#ifdef __cplusplus
extern "C" {
#endif
#define RE_GUEST_TLS_THREAD_MAX_BLOCKS RE_GUEST_TLS_MAX_DTV_ENTRIES
#define RE_GUEST_TLS_THREAD_ARENA_ALIGNMENT 4096u
typedef struct {
    REGUESTTLSDTV dtv;
    REGUESTTLSBLOCK blocks[RE_GUEST_TLS_THREAD_MAX_BLOCKS];
    uint32_t module_ids[RE_GUEST_TLS_THREAD_MAX_BLOCKS];
    size_t block_count;
    size_t arena_used;
    uint8_t *host_arena;
    size_t host_capacity;
    uint32_t guest_base;
    uint8_t active;
} REGUESTTLSTHREAD;
typedef enum {
    RE_GUEST_TLS_THREAD_OK=0,
    RE_GUEST_TLS_THREAD_E_ARGUMENT=-930,
    RE_GUEST_TLS_THREAD_E_LAYOUT=-931,
    RE_GUEST_TLS_THREAD_E_CAPACITY=-932,
    RE_GUEST_TLS_THREAD_E_MEMORY=-933,
    RE_GUEST_TLS_THREAD_E_MODULE=-934,
    RE_GUEST_TLS_THREAD_E_DTV=-935,
    RE_GUEST_TLS_THREAD_E_STATE=-936
} REGUESTTLSTHREADStatus;
/* Caller supplies a 4096-byte-aligned host arena and a 4096-aligned guest
 * base. Each module receives an aligned, monotonically allocated slice.
 * The arena and memory registry must outlive the thread. */
REGUESTTLSTHREADStatus re_guest_tls_thread_init(REGUESTTLSTHREAD *thread,
    uint32_t guest_base,void *host_arena,size_t host_capacity);
REGUESTTLSTHREADStatus re_guest_tls_thread_allocate(REGUESTTLSTHREAD *thread,
    const REGUESTTLSREGISTRY *registry,REGUESTMEMORY *memory,
    uint32_t module_id,size_t thread_pointer_offset,
    const REGUESTTLSDTVENTRY **entry_out);
REGUESTTLSTHREADStatus re_guest_tls_thread_destroy(REGUESTTLSTHREAD *thread,
    REGUESTMEMORY *memory);
#ifdef __cplusplus
}
#endif
#endif
