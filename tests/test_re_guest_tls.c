#include "re_guest_tls.h"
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
    puts("Guest TLS block tests: PASS");
    return 0;
}
