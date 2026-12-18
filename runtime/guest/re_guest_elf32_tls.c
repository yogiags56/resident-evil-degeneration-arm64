#include "re_guest_elf32_tls.h"

#include <stdint.h>

static int power_of_two(uint32_t value) {
    return value!=0u&&(value&(value-1u))==0u;
}

REGUESTELF32TLSStatus re_guest_elf32_register_tls_module(
    const uint8_t *bytes,size_t size,const REGUESTELF32IMAGE *image,
    REGUESTTLSREGISTRY *registry,uint32_t *module_id_out) {
    const REGUESTELF32PROGRAMHEADER *tls;
    uint32_t alignment,module_id=0u;
    uint64_t file_end,memory_end;
    REGUESTTLSMODULEStatus status;
    if(module_id_out)*module_id_out=0u;
    if(!bytes||!image||!registry||!module_id_out)
        return RE_GUEST_ELF32_TLS_E_ARGUMENT;
    if(image->machine!=RE_GUEST_ELF32_EM_ARM||
       image->program_header_count>RE_GUEST_ELF32_MAX_PROGRAM_HEADERS)
        return RE_GUEST_ELF32_TLS_E_LAYOUT;
    if(!image->tls_present)return RE_GUEST_ELF32_TLS_E_ABSENT;
    tls=&image->tls;
    file_end=(uint64_t)tls->offset+tls->file_size;
    memory_end=(uint64_t)tls->virtual_address+tls->memory_size;
    if(tls->type!=RE_GUEST_ELF32_PT_TLS||!tls->memory_size||
       tls->file_size>tls->memory_size||file_end>(uint64_t)size||
       memory_end>0x100000000ULL)
        return RE_GUEST_ELF32_TLS_E_LAYOUT;
    alignment=tls->alignment>1u?tls->alignment:1u;
    if(!power_of_two(alignment)||alignment>RE_GUEST_TLS_MAX_ALIGNMENT)
        return RE_GUEST_ELF32_TLS_E_LAYOUT;
    status=re_guest_tls_register_module(registry,alignment,
        (size_t)tls->memory_size,(size_t)tls->file_size,
        tls->file_size?bytes+tls->offset:NULL,&module_id);
    if(status!=RE_GUEST_TLS_MODULE_OK)
        return status==RE_GUEST_TLS_MODULE_E_CAPACITY?
            RE_GUEST_ELF32_TLS_E_MODULE:RE_GUEST_ELF32_TLS_E_LAYOUT;
    *module_id_out=module_id;
    return RE_GUEST_ELF32_TLS_OK;
}
