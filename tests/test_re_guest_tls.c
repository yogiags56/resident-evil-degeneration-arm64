#include "re_guest_tls.h"
#include <stdalign.h>
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
int main(void) {
    REGUESTMEMORY memory;
    REGUESTTLSBLOCK block={0};
    REGUESTTLSBLOCK invalid={0};
    uint8_t storage[32],image[8]={1,2,3,4,5,6,7,8};
    void *resolved=NULL;
    re_guest_memory_init(&memory);
    memset(storage,0xA5,sizeof(storage));
    assert(re_guest_tls_create(&block,&memory,0x50000000,storage,
        sizeof(storage),image,sizeof(image),16)==RE_GUEST_TLS_OK);
    assert(block.active&&block.guest_base==0x50000000);
    assert(block.thread_pointer==0x50000010);
    assert(block.block_size==sizeof(storage)&&block.template_size==sizeof(image));
    assert(memcmp(storage,image,sizeof(image))==0);
    for(size_t i=sizeof(image);i<sizeof(storage);i++)assert(storage[i]==0);
    assert(re_guest_memory_resolve(&memory,0x50000000,sizeof(storage),
        RE_GUEST_MEM_READ|RE_GUEST_MEM_WRITE,&resolved)==RE_GUEST_MEM_OK);
    assert(resolved==storage);
    assert(re_guest_memory_resolve(&memory,0x50000000,1,
        RE_GUEST_MEM_EXEC,&resolved)==RE_GUEST_MEM_E_PERMISSION);
    assert(re_guest_tls_create(&block,&memory,0x50000100,storage,
        sizeof(storage),image,sizeof(image),0)==RE_GUEST_TLS_E_STATE);
    assert(re_guest_tls_destroy(&block,&memory)==RE_GUEST_TLS_OK);
    assert(!block.active&&re_guest_memory_region_count(&memory)==0);
    assert(re_guest_tls_destroy(&block,&memory)==RE_GUEST_TLS_E_STATE);
    assert(re_guest_tls_create(&invalid,&memory,0x60000000,storage,
        sizeof(storage),image,sizeof(storage)+1,0)==RE_GUEST_TLS_E_LAYOUT);
    assert(!invalid.active&&re_guest_memory_region_count(&memory)==0);
    assert(re_guest_tls_create(&invalid,&memory,0x60000000,storage,
        sizeof(storage),image,sizeof(image),1)==RE_GUEST_TLS_E_LAYOUT);
    assert(re_guest_tls_create(&invalid,&memory,0x60000001,storage,
        sizeof(storage),image,sizeof(image),0)==RE_GUEST_TLS_E_LAYOUT);
    assert(!invalid.active&&re_guest_memory_region_count(&memory)==0);
    assert(re_guest_tls_create(&invalid,&memory,0xFFFFFFF0,storage,
        sizeof(storage),image,sizeof(image),0)==RE_GUEST_TLS_E_LAYOUT);

    {
        REGUESTTLSBLOCK from_elf={0}, no_tls={0}, too_small={0};
        REGUESTELF32IMAGE parsed={0};
        uint8_t elf[64]={0};
        _Alignas(16) uint8_t elf_storage[64];
        uint8_t before[64];
        for(size_t i=0;i<sizeof(elf);i++)elf[i]=(uint8_t)(0x30u+i);
        memset(elf_storage,0xA5,sizeof(elf_storage));
        parsed.tls_present=1u;
        parsed.tls.offset=8u;
        parsed.tls.file_size=6u;
        parsed.tls.memory_size=24u;
        parsed.tls.alignment=16u;
        assert(re_guest_tls_create_from_elf(&from_elf,&memory,0x61000000,
            elf_storage,sizeof(elf_storage),elf,sizeof(elf),&parsed,8u)==RE_GUEST_TLS_OK);
        assert(from_elf.block_size==24u&&from_elf.template_size==6u);
        assert(from_elf.thread_pointer==0x61000008u);
        assert(memcmp(elf_storage,elf+8u,6u)==0);
        for(size_t i=6u;i<24u;i++)assert(elf_storage[i]==0u);
        assert(re_guest_tls_destroy(&from_elf,&memory)==RE_GUEST_TLS_OK);

        memcpy(before,elf_storage,sizeof(before));
        assert(re_guest_tls_create_from_elf(&too_small,&memory,0x61000000,
            elf_storage,23u,elf,sizeof(elf),&parsed,8u)==RE_GUEST_TLS_E_CAPACITY);
        assert(memcmp(before,elf_storage,sizeof(before))==0);
        assert(re_guest_tls_create_from_elf(&too_small,&memory,0x61000001,
            elf_storage,sizeof(elf_storage),elf,sizeof(elf),&parsed,8u)==RE_GUEST_TLS_E_LAYOUT);
        assert(memcmp(before,elf_storage,sizeof(before))==0);
        parsed.tls_present=0u;
        assert(re_guest_tls_create_from_elf(&no_tls,&memory,0x61000000,
            elf_storage,sizeof(elf_storage),elf,sizeof(elf),&parsed,8u)==RE_GUEST_TLS_E_ELF);
        assert(re_guest_memory_region_count(&memory)==0u);
    }
    puts("Guest TLS block tests: PASS");
    return 0;
}
