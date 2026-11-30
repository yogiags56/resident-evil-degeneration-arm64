#ifndef S3E_AAPCS32_H
#define S3E_AAPCS32_H
#include <stddef.h>
#include <stdint.h>
#include "re_guest_memory_bus.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    S3E_AAPCS32_OK = 0,
    S3E_AAPCS32_E_ARGUMENT = -1,
    S3E_AAPCS32_E_STACK = -2,
    S3E_AAPCS32_E_ALIGNMENT = -3,
    S3E_AAPCS32_E_MEMORY = -4
} S3EAAPCS32Status;

/* Guest-entry snapshot. stack_words points to guest memory at entry SP.
 * It is not a host pointer into native process memory.
 */
typedef struct {
    uint32_t r[4];
    uint32_t sp;
    const uint8_t *stack_words;
    size_t stack_bytes;
} S3EAAPCS32Frame;


/* Stateful core-register/stack argument cursor for explicitly described
 * scalar prototypes. 64-bit values are aligned to an even core-word index.
 * This is marshalling only; it does not invoke a host function.
 */
typedef struct {
    const S3EAAPCS32Frame *frame;
    uint32_t next_word;
} S3EAAPCS32Cursor;
S3EAAPCS32Status s3e_aapcs32_cursor_init(S3EAAPCS32Cursor *cursor,
                                         const S3EAAPCS32Frame *frame);
S3EAAPCS32Status s3e_aapcs32_cursor_u32(S3EAAPCS32Cursor *cursor,
                                        uint32_t *out);
S3EAAPCS32Status s3e_aapcs32_cursor_u64(S3EAAPCS32Cursor *cursor,
                                        uint64_t *out);
/* Consume one guest pointer argument and copy a fixed-size buffer through the
 * permission-checked guest memory bus. Alignment must be 1, 2, 4, or 8.
 * Cursor position is restored if pointer validation or copying fails.
 */
S3EAAPCS32Status s3e_aapcs32_cursor_copy_in(
    S3EAAPCS32Cursor *cursor,const REGUESTMEMBUS *bus,
    void *destination,size_t length,uint32_t alignment);
S3EAAPCS32Status s3e_aapcs32_cursor_copy_out(
    S3EAAPCS32Cursor *cursor,REGUESTMEMBUS *bus,
    const void *source,size_t length,uint32_t alignment);

/* Fetch one 32-bit core argument by zero-based AAPCS32 argument-word index.
 * Words 0..3 come from r0..r3; later words come from [entry_sp + 4*(i-4)].
 * This primitive does not infer C parameter alignment or aggregate layout.
 */
S3EAAPCS32Status s3e_aapcs32_arg_word(const S3EAAPCS32Frame *frame,
                                      uint32_t word_index, uint32_t *out);

/* Fetch a 64-bit value from an explicitly supplied even word index.
 * The caller must derive the correct core-register/stack allocation from
 * the function prototype; this helper does not allocate arguments.
 */
S3EAAPCS32Status s3e_aapcs32_arg_u64_even(const S3EAAPCS32Frame *frame,
                                         uint32_t even_word_index, uint64_t *out);

#ifdef __cplusplus
}
#endif
#endif
