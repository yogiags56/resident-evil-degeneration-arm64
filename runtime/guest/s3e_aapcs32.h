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
 S3E_AAPCS32_E_NULL_POINTER=-5, S3E_AAPCS32_E_STRING_UNTERMINATED=-6,
 S3E_AAPCS32_E_POINTER_FIELD=-7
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
 * Destination and cursor are unchanged on validation failure.
 */
S3EAAPCS32Status s3e_aapcs32_cursor_copy_cstr(S3EAAPCS32Cursor*,const REGUESTMEMBUS*,char*,size_t,size_t);
/* A pointer member in a guest structure. guest_offset identifies a
 * 32-bit little-endian guest pointer in the raw structure image. A non-NULL
 * pointee must cover pointee_size bytes with required_permissions and the
 * requested alignment. nullable permits a zero pointer. */
typedef struct {
 uint32_t guest_offset;
 size_t pointee_size;
 uint32_t required_permissions;
 uint32_t alignment;
 uint8_t nullable;
} S3EAAPCS32PointerField;

/* Copy a raw guest structure image after validating all described pointer
 * members. This does not convert host ABI layouts or copy pointee payloads.
 * The caller supplies trusted structure size/field metadata and stable
 * guest mappings. Destination is unchanged on failure.
 */
S3EAAPCS32Status s3e_aapcs32_cursor_copy_struct_in(
 S3EAAPCS32Cursor*,const REGUESTMEMBUS*,void*,size_t,size_t,uint32_t,
 const S3EAAPCS32PointerField*,size_t);
S3EAAPCS32Status s3e_aapcs32_arg_word(const S3EAAPCS32Frame*,uint32_t,uint32_t*);
S3EAAPCS32Status s3e_aapcs32_arg_u64_even(const S3EAAPCS32Frame*,uint32_t,uint64_t*);
#ifdef __cplusplus
}
#endif
#endif
