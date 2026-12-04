#include "s3e_aapcs32.h"
#include <string.h>
static uint32_t load_le32(const uint8_t*p){return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);}
S3EAAPCS32Status s3e_aapcs32_arg_word(const S3EAAPCS32Frame*f,uint32_t i,uint32_t*out){
 size_t o;if(!f||!out)return S3E_AAPCS32_E_ARGUMENT;if(i<4u){*out=f->r[i];return S3E_AAPCS32_OK;}
 o=(size_t)(i-4u)*4u;if(!f->stack_words||o>f->stack_bytes||f->stack_bytes-o<4u)return S3E_AAPCS32_E_STACK;
 *out=load_le32(f->stack_words+o);return S3E_AAPCS32_OK;
}
S3EAAPCS32Status s3e_aapcs32_arg_u64_even(const S3EAAPCS32Frame*f,uint32_t i,uint64_t*out){
 uint32_t lo,hi;S3EAAPCS32Status s;if(!out)return S3E_AAPCS32_E_ARGUMENT;if(i&1u)return S3E_AAPCS32_E_ALIGNMENT;
 s=s3e_aapcs32_arg_word(f,i,&lo);if(s!=S3E_AAPCS32_OK)return s;s=s3e_aapcs32_arg_word(f,i+1u,&hi);
 if(s!=S3E_AAPCS32_OK)return s;*out=((uint64_t)hi<<32)|lo;return S3E_AAPCS32_OK;
}
S3EAAPCS32Status s3e_aapcs32_cursor_init(S3EAAPCS32Cursor*c,const S3EAAPCS32Frame*f){if(!c||!f)return S3E_AAPCS32_E_ARGUMENT;c->frame=f;c->next_word=0;return S3E_AAPCS32_OK;}
S3EAAPCS32Status s3e_aapcs32_cursor_u32(S3EAAPCS32Cursor*c,uint32_t*out){
 S3EAAPCS32Status s;if(!c||!c->frame||!out)return S3E_AAPCS32_E_ARGUMENT;s=s3e_aapcs32_arg_word(c->frame,c->next_word,out);
 if(s!=S3E_AAPCS32_OK)return s;if(c->next_word==UINT32_MAX)return S3E_AAPCS32_E_STACK;c->next_word++;return S3E_AAPCS32_OK;
}
S3EAAPCS32Status s3e_aapcs32_cursor_u64(S3EAAPCS32Cursor*c,uint64_t*out){
 S3EAAPCS32Status s;uint32_t a;if(!c||!c->frame||!out)return S3E_AAPCS32_E_ARGUMENT;if(c->next_word==UINT32_MAX)return S3E_AAPCS32_E_STACK;
 a=(c->next_word+1u)&~1u;s=s3e_aapcs32_arg_u64_even(c->frame,a,out);if(s!=S3E_AAPCS32_OK)return s;
 if(a>UINT32_MAX-2u)return S3E_AAPCS32_E_STACK;c->next_word=a+2u;return S3E_AAPCS32_OK;
}
static int valid_buffer_alignment(uint32_t a){return a==1u||a==2u||a==4u||a==8u;}
S3EAAPCS32Status s3e_aapcs32_cursor_copy_in(S3EAAPCS32Cursor*c,const REGUESTMEMBUS*b,void*d,size_t n,uint32_t a){
 uint32_t saved,p;void*h=NULL;REGUESTMEMStatus m;if(!c||!c->frame||!b||!b->memory||!d||!n||!valid_buffer_alignment(a))return S3E_AAPCS32_E_ARGUMENT;
 saved=c->next_word;if(s3e_aapcs32_cursor_u32(c,&p)!=S3E_AAPCS32_OK)return S3E_AAPCS32_E_STACK;
 if(!p||(p&(a-1u))){c->next_word=saved;return S3E_AAPCS32_E_ALIGNMENT;}m=re_guest_memory_resolve(b->memory,p,n,RE_GUEST_MEM_READ,&h);
 if(m!=RE_GUEST_MEM_OK){c->next_word=saved;return S3E_AAPCS32_E_MEMORY;}memcpy(d,h,n);return S3E_AAPCS32_OK;
}
S3EAAPCS32Status s3e_aapcs32_cursor_copy_out(S3EAAPCS32Cursor*c,REGUESTMEMBUS*b,const void*s,size_t n,uint32_t a){
 uint32_t saved,p;void*h=NULL;REGUESTMEMStatus m;if(!c||!c->frame||!b||!b->memory||!s||!n||!valid_buffer_alignment(a))return S3E_AAPCS32_E_ARGUMENT;
 saved=c->next_word;if(s3e_aapcs32_cursor_u32(c,&p)!=S3E_AAPCS32_OK)return S3E_AAPCS32_E_STACK;
 if(!p||(p&(a-1u))){c->next_word=saved;return S3E_AAPCS32_E_ALIGNMENT;}m=re_guest_memory_resolve(b->memory,p,n,RE_GUEST_MEM_WRITE,&h);
 if(m!=RE_GUEST_MEM_OK){c->next_word=saved;return S3E_AAPCS32_E_MEMORY;}memcpy(h,s,n);return S3E_AAPCS32_OK;
}
S3EAAPCS32Status s3e_aapcs32_cursor_copy_cstr(S3EAAPCS32Cursor*c,const REGUESTMEMBUS*b,char*d,size_t cap,size_t max){
 uint32_t saved,p;size_t i;uint8_t v;void*host=NULL;REGUESTMEMStatus ms;S3EAAPCS32Status s;
 if(!c||!c->frame||!b||!b->memory||!d||!cap||!max||max>cap)return S3E_AAPCS32_E_ARGUMENT;
 saved=c->next_word;s=s3e_aapcs32_cursor_u32(c,&p);if(s!=S3E_AAPCS32_OK)return s;
 if(!p){c->next_word=saved;return S3E_AAPCS32_E_NULL_POINTER;}
 for(i=0;i<max;i++){
  if(i>(size_t)(UINT32_MAX-p)){c->next_word=saved;return S3E_AAPCS32_E_MEMORY;}
  ms=re_guest_memory_read8(b,p+(uint32_t)i,&v);
  if(ms!=RE_GUEST_MEM_OK){c->next_word=saved;return S3E_AAPCS32_E_MEMORY;}
  if(v==0){
   ms=re_guest_memory_resolve(b->memory,p,i+1u,RE_GUEST_MEM_READ,&host);
   if(ms!=RE_GUEST_MEM_OK){c->next_word=saved;return S3E_AAPCS32_E_MEMORY;}
   memcpy(d,host,i+1u);
   return S3E_AAPCS32_OK;
  }
 }
 c->next_word=saved;return S3E_AAPCS32_E_STRING_UNTERMINATED;
}

S3EAAPCS32Status s3e_aapcs32_cursor_copy_struct_in(
 S3EAAPCS32Cursor*c,const REGUESTMEMBUS*b,void*d,size_t cap,size_t size,
 uint32_t alignment,const S3EAAPCS32PointerField*fields,size_t count){
 uint32_t saved,guest;void*image=NULL;void*pointee=NULL;REGUESTMEMStatus ms;
 size_t i,j;const uint8_t*bytes;
 if(!c||!c->frame||!b||!b->memory||!d||!size||size>cap||
    !valid_buffer_alignment(alignment)||(count&&!fields))
  return S3E_AAPCS32_E_ARGUMENT;
 saved=c->next_word;
 if(s3e_aapcs32_cursor_u32(c,&guest)!=S3E_AAPCS32_OK)
  return S3E_AAPCS32_E_STACK;
 if(!guest){c->next_word=saved;return S3E_AAPCS32_E_NULL_POINTER;}
 if(guest&(alignment-1u)){c->next_word=saved;return S3E_AAPCS32_E_ALIGNMENT;}
 ms=re_guest_memory_resolve(b->memory,guest,size,RE_GUEST_MEM_READ,&image);
 if(ms!=RE_GUEST_MEM_OK){c->next_word=saved;return S3E_AAPCS32_E_MEMORY;}
 bytes=(const uint8_t*)image;
 for(i=0;i<count;i++){
  const S3EAAPCS32PointerField*f=&fields[i];
  uint32_t target,perms=f->required_permissions;
  if(f->guest_offset>size||size-(size_t)f->guest_offset<4u||
     (f->guest_offset&3u)||!f->pointee_size||
     !valid_buffer_alignment(f->alignment)||f->nullable>1u||
     !perms||(perms&~(RE_GUEST_MEM_READ|RE_GUEST_MEM_WRITE|RE_GUEST_MEM_EXEC))){
   c->next_word=saved;return S3E_AAPCS32_E_ARGUMENT;
  }
  for(j=0;j<i;j++)if(fields[j].guest_offset==f->guest_offset){
   c->next_word=saved;return S3E_AAPCS32_E_ARGUMENT;
  }
  target=(uint32_t)bytes[f->guest_offset]|
    ((uint32_t)bytes[f->guest_offset+1u]<<8)|
    ((uint32_t)bytes[f->guest_offset+2u]<<16)|
    ((uint32_t)bytes[f->guest_offset+3u]<<24);
  if(!target){if(f->nullable)continue;c->next_word=saved;return S3E_AAPCS32_E_NULL_POINTER;}
  if(target&(f->alignment-1u)){c->next_word=saved;return S3E_AAPCS32_E_ALIGNMENT;}
  ms=re_guest_memory_resolve(b->memory,target,f->pointee_size,perms,&pointee);
  if(ms!=RE_GUEST_MEM_OK){c->next_word=saved;return S3E_AAPCS32_E_POINTER_FIELD;}
 }
 memcpy(d,image,size);
 return S3E_AAPCS32_OK;
}
