#include "s3e_aapcs32.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
int main(void){
 REGUESTMEMORY m;REGUESTMEMBUS b;uint8_t g[16]={'h','e','l','l','o',0,'x','x','x','x','x','x','x','x','x','x'};
 uint8_t ro[8]={1,2,3,4,5,6,7,8},rw[8]={0},out[4]={0},in[4]={9,8,7,6};\n uint8_t guest_struct[12]={0x11,0,0,0,0,0x20,0,0,0,0,0,0},struct_copy[12];char str[8];\n S3EAAPCS32PointerField ptrs[2]={{4u,4u,RE_GUEST_MEM_READ,4u,0u},{8u,4u,RE_GUEST_MEM_READ,1u,1u}};
 S3EAAPCS32Frame f={{0x3000u,0,0,0},0x4000u,NULL,0};S3EAAPCS32Cursor c;
 re_guest_memory_init(&m);assert(re_guest_memory_map(&m,0x1000u,8,ro,RE_GUEST_MEM_READ)==RE_GUEST_MEM_OK);
 assert(re_guest_memory_map(&m,0x2000u,8,rw,RE_GUEST_MEM_READ|RE_GUEST_MEM_WRITE)==RE_GUEST_MEM_OK);
 assert(re_guest_memory_map(&m,0x3000u,16,g,RE_GUEST_MEM_READ)==RE_GUEST_MEM_OK);\n assert(re_guest_memory_map(&m,0x5000u,sizeof(guest_struct),guest_struct,RE_GUEST_MEM_READ)==RE_GUEST_MEM_OK);re_guest_memory_bus_init(&b,&m);
 assert(s3e_aapcs32_cursor_init(&c,&f)==S3E_AAPCS32_OK);
 assert(s3e_aapcs32_cursor_copy_cstr(&c,&b,str,sizeof(str),8)==S3E_AAPCS32_OK);assert(!strcmp(str,"hello")&&c.next_word==1);
 f.r[0]=0x3006u;assert(s3e_aapcs32_cursor_init(&c,&f)==S3E_AAPCS32_OK);memset(str,'Q',sizeof(str));
 assert(s3e_aapcs32_cursor_copy_cstr(&c,&b,str,sizeof(str),4)==S3E_AAPCS32_E_STRING_UNTERMINATED);assert(str[0]=='Q'&&c.next_word==0);
 f.r[0]=0;assert(s3e_aapcs32_cursor_init(&c,&f)==S3E_AAPCS32_OK);
 assert(s3e_aapcs32_cursor_copy_cstr(&c,&b,str,sizeof(str),8)==S3E_AAPCS32_E_NULL_POINTER);assert(str[0]=='Q'&&c.next_word==0);
 f.r[0]=0x3000u;assert(s3e_aapcs32_cursor_init(&c,&f)==S3E_AAPCS32_OK);
 assert(s3e_aapcs32_cursor_copy_cstr(&c,&b,str,4,5)==S3E_AAPCS32_E_ARGUMENT);assert(c.next_word==0);
 f.r[0]=0xfffffffcu;assert(s3e_aapcs32_cursor_init(&c,&f)==S3E_AAPCS32_OK);
 assert(s3e_aapcs32_cursor_copy_cstr(&c,&b,str,sizeof(str),8)==S3E_AAPCS32_E_MEMORY);assert(str[0]=='Q'&&c.next_word==0);
 f.r[0]=0x4000u;assert(s3e_aapcs32_cursor_init(&c,&f)==S3E_AAPCS32_OK);memset(str,'Q',sizeof(str));
 assert(s3e_aapcs32_cursor_copy_cstr(&c,&b,str,sizeof(str),8)==S3E_AAPCS32_E_MEMORY);
 assert(str[0]=='Q'&&c.next_word==0);
 f.r[0]=0x5000u;assert(s3e_aapcs32_cursor_init(&c,&f)==S3E_AAPCS32_OK);
 memset(struct_copy,0xA5,sizeof(struct_copy));
 assert(s3e_aapcs32_cursor_copy_struct_in(&c,&b,struct_copy,sizeof(struct_copy),sizeof(guest_struct),4u,ptrs,2u)==S3E_AAPCS32_OK);
 assert(memcmp(struct_copy,guest_struct,sizeof(guest_struct))==0&&c.next_word==1u);
 guest_struct[4]=0x00;guest_struct[5]=0x90;guest_struct[6]=0;guest_struct[7]=0;
 memset(struct_copy,0xA5,sizeof(struct_copy));assert(s3e_aapcs32_cursor_init(&c,&f)==S3E_AAPCS32_OK);
 assert(s3e_aapcs32_cursor_copy_struct_in(&c,&b,struct_copy,sizeof(struct_copy),sizeof(guest_struct),4u,ptrs,2u)==S3E_AAPCS32_E_POINTER_FIELD);
 assert(struct_copy[0]==0xA5&&c.next_word==0u);
 guest_struct[4]=0;guest_struct[5]=0;guest_struct[6]=0;guest_struct[7]=0;
 assert(s3e_aapcs32_cursor_init(&c,&f)==S3E_AAPCS32_OK);
 assert(s3e_aapcs32_cursor_copy_struct_in(&c,&b,struct_copy,sizeof(struct_copy),sizeof(guest_struct),4u,ptrs,2u)==S3E_AAPCS32_E_NULL_POINTER);
 assert(struct_copy[0]==0xA5&&c.next_word==0u);
 guest_struct[4]=0;guest_struct[5]=0x20;
 ptrs[0].guest_offset=10u;assert(s3e_aapcs32_cursor_init(&c,&f)==S3E_AAPCS32_OK);
 assert(s3e_aapcs32_cursor_copy_struct_in(&c,&b,struct_copy,sizeof(struct_copy),sizeof(guest_struct),4u,ptrs,1u)==S3E_AAPCS32_E_ARGUMENT);
 assert(struct_copy[0]==0xA5&&c.next_word==0u);ptrs[0].guest_offset=4u;
 f.r[0]=0x1000u;assert(s3e_aapcs32_cursor_init(&c,&f)==S3E_AAPCS32_OK);
 assert(s3e_aapcs32_cursor_copy_in(&c,&b,out,4,4)==S3E_AAPCS32_OK&&memcmp(out,ro,4)==0);
 f.r[0]=0x2000u;assert(s3e_aapcs32_cursor_init(&c,&f)==S3E_AAPCS32_OK);
 assert(s3e_aapcs32_cursor_copy_out(&c,&b,in,4,4)==S3E_AAPCS32_OK&&memcmp(rw,in,4)==0);
 f.r[0]=0x1000u;assert(s3e_aapcs32_cursor_init(&c,&f)==S3E_AAPCS32_OK);
 assert(s3e_aapcs32_cursor_copy_out(&c,&b,in,4,4)==S3E_AAPCS32_E_MEMORY&&c.next_word==0);
 f.r[0]=0x1001u;assert(s3e_aapcs32_cursor_init(&c,&f)==S3E_AAPCS32_OK);
 assert(s3e_aapcs32_cursor_copy_in(&c,&b,out,4,4)==S3E_AAPCS32_E_ALIGNMENT&&c.next_word==0);
 assert(s3e_aapcs32_cursor_copy_in(&c,&b,out,4,3)==S3E_AAPCS32_E_ARGUMENT);
 puts("AAPCS32 guest buffer and bounded string marshalling tests: PASS");return 0;
}
