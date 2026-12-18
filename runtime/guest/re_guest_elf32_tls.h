#ifndef RE_GUEST_ELF32_TLS_H
#define RE_GUEST_ELF32_TLS_H
#include "re_guest_elf32_image.h"
#include "re_guest_tls_modules.h"
#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    RE_GUEST_ELF32_TLS_OK=0,
    RE_GUEST_ELF32_TLS_E_ARGUMENT=-640,
    RE_GUEST_ELF32_TLS_E_ABSENT=-641,
    RE_GUEST_ELF32_TLS_E_LAYOUT=-642,
    RE_GUEST_ELF32_TLS_E_MODULE=-643
} REGUESTELF32TLSStatus;

/* Register a parsed PT_TLS segment as a TLS module.
 * The ELF byte buffer is referenced, not copied, and must outlive the registry.
 * This only describes the TLS template; it does not choose a guest TP ABI.
 */
REGUESTELF32TLSStatus re_guest_elf32_register_tls_module(
    const uint8_t *bytes,size_t size,const REGUESTELF32IMAGE *image,
    REGUESTTLSREGISTRY *registry,uint32_t *module_id_out);

#ifdef __cplusplus
}
#endif
#endif
