#include "s3e_aapcs32.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
int main(void) {
    const uint8_t stack[16]={0x55,0x55,0x55,0x55,0x66,0x66,0x66,0x66,
                             0x77,0x77,0x77,0x77,0x88,0x88,0x88,0x88};
    S3EAAPCS32Frame f={{0x11,0x22,0x33,0x44},0x1000,stack,sizeof(stack)};
    S3EAAPCS32Cursor c;
    uint32_t a=0,b=0;
    uint64_t wide=0;
    assert(s3e_aapcs32_cursor_init(&c,&f)==S3E_AAPCS32_OK);
    assert(s3e_aapcs32_cursor_u32(&c,&a)==S3E_AAPCS32_OK&&a==0x11);
    assert(s3e_aapcs32_cursor_u32(&c,&a)==S3E_AAPCS32_OK&&a==0x22);
    assert(s3e_aapcs32_cursor_u32(&c,&a)==S3E_AAPCS32_OK&&a==0x33);
    assert(s3e_aapcs32_cursor_u32(&c,&a)==S3E_AAPCS32_OK&&a==0x44);
    assert(s3e_aapcs32_cursor_u32(&c,&a)==S3E_AAPCS32_OK&&a==0x55555555);
    assert(s3e_aapcs32_cursor_u64(&c,&wide)==S3E_AAPCS32_OK);
    /* Word 6/7 are the second and third stack words; alignment skips word 5. */
    assert(wide==UINT64_C(0x7777777766666666));
    assert(c.next_word==8u);
    assert(s3e_aapcs32_cursor_u32(&c,&b)==S3E_AAPCS32_OK&&b==0x88888888);
    assert(s3e_aapcs32_cursor_u32(&c,&b)==S3E_AAPCS32_E_STACK);
    assert(s3e_aapcs32_cursor_u32(NULL,&b)==S3E_AAPCS32_E_ARGUMENT);
    puts("AAPCS32 scalar argument cursor tests: PASS");
    return 0;
}
