#ifndef S3E_AAPCS32_H
#define S3E_AAPCS32_H
#include <stddef.h>
#include <stdint.h>
#include "re_guest_memory_bus.h"
#ifdef __cplusplus
extern "C" {
#endif
typedef enum {
 S3E_AAPCS32_OK=0, S3E_AAPCS32_E_ARGUMENT=-1, S3E_AAPCS32_E_STACK=-2,
 S3E_AAPCS32_E_ALIGNMENT=-3, S3E_AAPCS32_E_MEMORY=-4,
 S3E_AAPCS32_E_NULL_POINTER=-5, S3E_AAPCS32_E_STRING_UNTERMINATED=-6
} S3EAAPCS32Status;
typedef struct { uint32_t r[4]; uint32_t sp; const uint8_t *stack_words; size_t stack_bytes; } S3EAAPCS32Frame;
typedef struct { const S3EAAPCS32Frame *frame; uint32_t next_word; } S3EAAPCS32Cursor;
S3EAAPCS32Status s3e_aapcs32_cursor_init(S3EAAPCS32Cursor*,const S3EAAPCS32Frame*);
S3EAAPCS32Status s3e_aapcs32_cursor_u32(S3EAAPCS32Cursor*,uint32_t*);
S3EAAPCS32Status s3e_aapcs32_cursor_u64(S3EAAPCS32Cursor*,uint64_t*);
S3EAAPCS32Status s3e_aapcs32_cursor_copy_in(S3EAAPCS32Cursor*,const REGUESTMEMBUS*,void*,size_t,uint32_t);
S3EAAPCS32Status s3e_aapcs32_cursor_copy_out(S3EAAPCS32Cursor*,REGUESTMEMBUS*,const void*,size_t,uint32_t);
/* max_scan_bytes includes NUL and must be <= destination_capacity.
 * Trusted bounds and stable guest mappings are caller responsibilities.
 * On failure destination[0] is cleared and cursor position is restored.
 */
S3EAAPCS32Status s3e_aapcs32_cursor_copy_cstr(S3EAAPCS32Cursor*,const REGUESTMEMBUS*,char*,size_t,size_t);
S3EAAPCS32Status s3e_aapcs32_arg_word(const S3EAAPCS32Frame*,uint32_t,uint32_t*);
S3EAAPCS32Status s3e_aapcs32_arg_u64_even(const S3EAAPCS32Frame*,uint32_t,uint64_t*);
#ifdef __cplusplus
}
#endif
#endif
