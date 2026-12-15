#ifndef RE_GUEST_TLS_MODULES_H
#define RE_GUEST_TLS_MODULES_H
#include <stddef.h>
#include <stdint.h>
#include "re_guest_tls.h"
#ifdef __cplusplus
extern "C" {
#endif
#define RE_GUEST_TLS_MAX_MODULES 32u
#define RE_GUEST_TLS_MAX_DTV_ENTRIES 32u
#define RE_GUEST_TLS_MAX_ALIGNMENT 4096u
typedef struct { uint32_t module_id,alignment; size_t memory_size,file_size; const uint8_t *template_bytes; uint8_t active; } REGUESTTLSMODULE;
typedef struct { REGUESTTLSMODULE modules[RE_GUEST_TLS_MAX_MODULES]; size_t count; uint32_t next_module_id; } REGUESTTLSREGISTRY;
typedef struct { uint32_t module_id,guest_base,thread_pointer; size_t block_size,thread_pointer_offset; uint8_t active; } REGUESTTLSDTVENTRY;
typedef struct { REGUESTTLSDTVENTRY entries[RE_GUEST_TLS_MAX_DTV_ENTRIES]; size_t count; } REGUESTTLSDTV;
typedef enum { RE_GUEST_TLS_MODULE_OK=0, RE_GUEST_TLS_MODULE_E_ARGUMENT=-920, RE_GUEST_TLS_MODULE_E_LAYOUT=-921, RE_GUEST_TLS_MODULE_E_CAPACITY=-922, RE_GUEST_TLS_MODULE_E_NOT_FOUND=-923, RE_GUEST_TLS_MODULE_E_DUPLICATE=-924, RE_GUEST_TLS_MODULE_E_STATE=-925 } REGUESTTLSMODULEStatus;
void re_guest_tls_registry_init(REGUESTTLSREGISTRY *registry);
REGUESTTLSMODULEStatus re_guest_tls_register_module(REGUESTTLSREGISTRY *registry,uint32_t alignment,size_t memory_size,size_t file_size,const void *template_bytes,uint32_t *module_id);
const REGUESTTLSMODULE *re_guest_tls_find_module(const REGUESTTLSREGISTRY *registry,uint32_t module_id);
void re_guest_tls_dtv_init(REGUESTTLSDTV *dtv);
REGUESTTLSMODULEStatus re_guest_tls_dtv_bind(REGUESTTLSDTV *dtv,const REGUESTTLSREGISTRY *registry,uint32_t module_id,const REGUESTTLSBLOCK *block);
REGUESTTLSMODULEStatus re_guest_tls_dtv_unbind(REGUESTTLSDTV *dtv,uint32_t module_id);
const REGUESTTLSDTVENTRY *re_guest_tls_dtv_lookup(const REGUESTTLSDTV *dtv,uint32_t module_id);
#ifdef __cplusplus
}
#endif
#endif
