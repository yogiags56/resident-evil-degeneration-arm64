#ifndef RE_GUEST_TLS_H
#define RE_GUEST_TLS_H
#include <stddef.h>
#include <stdint.h>
#include "re_guest_memory.h"
#ifdef __cplusplus
extern "C" {
#endif
typedef struct {
    uint32_t guest_base;
    uint32_t thread_pointer;
    size_t block_size;
    size_t template_size;
    uint8_t active;
} REGUESTTLSBLOCK;
typedef enum {
    RE_GUEST_TLS_OK=0,
    RE_GUEST_TLS_E_ARGUMENT=-900,
    RE_GUEST_TLS_E_LAYOUT=-901,
    RE_GUEST_TLS_E_MEMORY=-902,
    RE_GUEST_TLS_E_STATE=-903
} REGUESTTLSStatus;
/* Map one caller-owned, per-thread TLS block as guest RW normal memory.
 * The template is copied at offset zero; remaining bytes are zero-filled.
 * thread_pointer_offset is explicit because ARM TLS ABI conventions differ.
 * Host storage and memory registry must outlive the active block. */
REGUESTTLSStatus re_guest_tls_create(REGUESTTLSBLOCK *block,
    REGUESTMEMORY *memory,uint32_t guest_base,void *host_storage,
    size_t block_size,const void *template_bytes,size_t template_size,
    size_t thread_pointer_offset);
REGUESTTLSStatus re_guest_tls_destroy(REGUESTTLSBLOCK *block,
    REGUESTMEMORY *memory);
#ifdef __cplusplus
}
#endif
#endif
