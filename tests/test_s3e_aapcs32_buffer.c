#include "s3e_aapcs32.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
int main(void) {
    REGUESTMEMORY memory;
    REGUESTMEMBUS bus;
    uint8_t readonly[8]={1,2,3,4,5,6,7,8};
    uint8_t writable[8]={0};
    uint8_t out[4]={0},in[4]={9,8,7,6};
    S3EAAPCS32Frame frame={{0x1000u,0,0,0},0x2000u,NULL,0};
    S3EAAPCS32Cursor cursor;
    re_guest_memory_init(&memory);
    assert(re_guest_memory_map(&memory,0x1000u,sizeof(readonly),readonly,
        RE_GUEST_MEM_READ)==RE_GUEST_MEM_OK);
    assert(re_guest_memory_map(&memory,0x2000u,sizeof(writable),writable,
        RE_GUEST_MEM_READ|RE_GUEST_MEM_WRITE)==RE_GUEST_MEM_OK);
    re_guest_memory_bus_init(&bus,&memory);

    assert(s3e_aapcs32_cursor_init(&cursor,&frame)==S3E_AAPCS32_OK);
    assert(s3e_aapcs32_cursor_copy_in(&cursor,&bus,out,sizeof(out),4u)==S3E_AAPCS32_OK);
    assert(memcmp(out,readonly,sizeof(out))==0&&cursor.next_word==1u);

    frame.r[0]=0x2000u;
    assert(s3e_aapcs32_cursor_init(&cursor,&frame)==S3E_AAPCS32_OK);
    assert(s3e_aapcs32_cursor_copy_out(&cursor,&bus,in,sizeof(in),4u)==S3E_AAPCS32_OK);
    assert(memcmp(writable,in,sizeof(in))==0&&cursor.next_word==1u);

    frame.r[0]=0x1000u;
    assert(s3e_aapcs32_cursor_init(&cursor,&frame)==S3E_AAPCS32_OK);
    assert(s3e_aapcs32_cursor_copy_out(&cursor,&bus,in,sizeof(in),4u)==S3E_AAPCS32_E_MEMORY);
    assert(cursor.next_word==0u);

    frame.r[0]=0x1001u;
    assert(s3e_aapcs32_cursor_init(&cursor,&frame)==S3E_AAPCS32_OK);
    assert(s3e_aapcs32_cursor_copy_in(&cursor,&bus,out,sizeof(out),4u)==S3E_AAPCS32_E_ALIGNMENT);
    assert(cursor.next_word==0u);

    frame.r[0]=0xfffffffcu;
    assert(s3e_aapcs32_cursor_init(&cursor,&frame)==S3E_AAPCS32_OK);
    assert(s3e_aapcs32_cursor_copy_in(&cursor,&bus,out,sizeof(out),4u)==S3E_AAPCS32_E_MEMORY);
    assert(cursor.next_word==0u);

    assert(s3e_aapcs32_cursor_copy_in(&cursor,&bus,out,sizeof(out),3u)==S3E_AAPCS32_E_ARGUMENT);
    puts("AAPCS32 guest buffer marshalling tests: PASS");
    return 0;
}
