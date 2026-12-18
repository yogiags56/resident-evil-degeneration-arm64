#include "re_guest_elf32_tls.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

int main(void) {
    uint8_t elf[64]={0};
    REGUESTELF32IMAGE image={0};
    REGUESTTLSREGISTRY registry;
    uint32_t module_id=0u;
    const REGUESTTLSMODULE *module;
    const uint8_t expected[]={0x41u,0x42u,0x43u,0x44u};
    memcpy(elf+16,expected,sizeof(expected));
    image.machine=RE_GUEST_ELF32_EM_ARM;
    image.tls_present=1u;
    image.tls.type=RE_GUEST_ELF32_PT_TLS;
    image.tls.offset=16u;
    image.tls.virtual_address=0x3000u;
    image.tls.file_size=sizeof(expected);
    image.tls.memory_size=16u;
    image.tls.alignment=8u;

    re_guest_tls_registry_init(&registry);
    assert(re_guest_elf32_register_tls_module(elf,sizeof(elf),&image,
        &registry,&module_id)==RE_GUEST_ELF32_TLS_OK);
    assert(module_id==1u&&registry.count==1u);
    module=re_guest_tls_find_module(&registry,module_id);
    assert(module&&module->alignment==8u&&module->memory_size==16u);
    assert(module->file_size==sizeof(expected));
    assert(module->template_bytes==elf+16u);
    assert(memcmp(module->template_bytes,expected,sizeof(expected))==0);

    /* PT_TLS p_align 0/1 is treated as the ELF ABI's no-extra-alignment case. */
    image.tls.alignment=0u;
    assert(re_guest_elf32_register_tls_module(elf,sizeof(elf),&image,
        &registry,&module_id)==RE_GUEST_ELF32_TLS_OK);
    assert(module_id==2u);
    module=re_guest_tls_find_module(&registry,module_id);
    assert(module&&module->alignment==1u);

    /* A zero-file-size TLS segment is valid: its template is all zero-fill. */
    image.tls.offset=sizeof(elf);
    image.tls.file_size=0u;
    image.tls.memory_size=24u;
    image.tls.alignment=1u;
    assert(re_guest_elf32_register_tls_module(elf,sizeof(elf),&image,
        &registry,&module_id)==RE_GUEST_ELF32_TLS_OK);
    module=re_guest_tls_find_module(&registry,module_id);
    assert(module&&module->file_size==0u&&module->template_bytes==NULL);

    image.tls_present=0u;
    assert(re_guest_elf32_register_tls_module(elf,sizeof(elf),&image,
        &registry,&module_id)==RE_GUEST_ELF32_TLS_E_ABSENT);
    assert(module_id==0u);
    image.tls_present=1u;
    image.tls.file_size=8u;
    image.tls.offset=sizeof(elf)-4u;
    assert(re_guest_elf32_register_tls_module(elf,sizeof(elf),&image,
        &registry,&module_id)==RE_GUEST_ELF32_TLS_E_LAYOUT);
    assert(module_id==0u);
    image.tls.offset=16u;
    image.tls.file_size=4u;
    image.tls.memory_size=2u;
    assert(re_guest_elf32_register_tls_module(elf,sizeof(elf),&image,
        &registry,&module_id)==RE_GUEST_ELF32_TLS_E_LAYOUT);
    assert(module_id==0u);
    image.tls.memory_size=16u;
    image.tls.alignment=3u;
    assert(re_guest_elf32_register_tls_module(elf,sizeof(elf),&image,
        &registry,&module_id)==RE_GUEST_ELF32_TLS_E_LAYOUT);
    assert(module_id==0u);
    puts("Guest ELF32 PT_TLS registry bridge tests: PASS");
    return 0;
}
