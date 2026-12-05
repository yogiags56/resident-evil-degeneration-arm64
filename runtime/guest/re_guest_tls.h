#ifndef RE_GUEST_TLS_H
#define RE_GUEST_TLS_H
#include <stddef.h>
#include <stdint.h>
#include "re_guest_memory.h"
#include "re_guest_elf32_image.h"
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
    RE_GUEST_TLS_E_STATE=-903,
    RE_GUEST_TLS_E_ELF=-904,
    RE_GUEST_TLS_E_CAPACITY=-905
} REGUESTTLSStatus;
/* Map one caller-owned, per-thread TLS block as guest RW normal memory.
 * The template is copied at offset zero; remaining bytes are zero-filled.
 * thread_pointer_offset is explicit because ARM TLS ABI conventions differ.
 * Host storage and memory registry must outlive the active block. */
REGUESTTLSStatus re_guest_tls_create(REGUESTTLSBLOCK *block,
    REGUESTMEMORY *memory,uint32_t guest_base,void *host_storage,
    size_t block_size,const void *template_bytes,size_t template_size,
    size_t thread_pointer_offset);
/* Materialize PT_TLS from a previously parsed ELF image. Caller-owned
 * host storage must be disjoint from elf_bytes, have at least p_memsz bytes,
 * and satisfy max(8, p_align) alignment. The function maps exactly p_memsz,
 * copies p_filesz from the ELF file, and zero-fills the remaining tail. */
REGUESTTLSStatus re_guest_tls_create_from_elf(REGUESTTLSBLOCK *block,
    REGUESTMEMORY *memory,uint32_t guest_base,void *host_storage,
    size_t host_capacity,const uint8_t *elf_bytes,size_t elf_size,
    const REGUESTELF32IMAGE *image,size_t thread_pointer_offset);
REGUESTTLSStatus re_guest_tls_destroy(REGUESTTLSBLOCK *block,
    REGUESTMEMORY *memory);
#ifdef __cplusplus
}
#endif
#endif
