#ifndef RE_GUEST_TRAMPOLINE_H
#define RE_GUEST_TRAMPOLINE_H
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
 RE_GUEST_TRAMPOLINE_OK=0,
 RE_GUEST_TRAMPOLINE_E_ARGUMENT=-1,
 RE_GUEST_TRAMPOLINE_E_BACKEND=-2,
 RE_GUEST_TRAMPOLINE_E_RANGE=-3,
 RE_GUEST_TRAMPOLINE_E_STATE=-4,
 RE_GUEST_TRAMPOLINE_E_BUSY=-5
} REGUESTTRAMPOLINEStatus;

typedef struct {
 void *token;
 uint32_t guest_base;
 uint32_t guest_function_pointer;
 size_t size;
 uint32_t active_calls;
 uint8_t sealed;
} REGUESTTRAMPOLINE;

typedef struct {
 void *context;
 /* Must allocate guest RW, never W+X; return writable host alias and guest base. */
 int (*allocate_rw)(void *context,size_t size,void **token,
                    uint32_t *guest_base,void **writable_alias);
 /* Must make written instructions visible to instruction fetch. */
 int (*sync_instruction_cache)(void *context,void *writable_alias,size_t size);
 /* Must atomically transition the allocation to guest RX, not RWX. */
 int (*seal_rx)(void *context,void *token,uint32_t guest_base,size_t size);
 /* Must unmap guest memory and release the backing allocation. */
 void (*release)(void *context,void *token,uint32_t guest_base,size_t size);
} REGUESTTRAMPOLINEOPS;

/*
 * Serialized lifecycle primitive. Caller must serialize all operations and
 * dispatch with guest mapping teardown. No host pointer is ever published.
 */
REGUESTTRAMPOLINEStatus re_guest_trampoline_publish(
 const REGUESTTRAMPOLINEOPS *ops,const void *code,size_t code_size,
 size_t entry_offset,int thumb,REGUESTTRAMPOLINE *trampoline);
REGUESTTRAMPOLINEStatus re_guest_trampoline_acquire(
 REGUESTTRAMPOLINE *trampoline,uint32_t *guest_function_pointer);
REGUESTTRAMPOLINEStatus re_guest_trampoline_release_call(
 REGUESTTRAMPOLINE *trampoline);
REGUESTTRAMPOLINEStatus re_guest_trampoline_destroy(
 const REGUESTTRAMPOLINEOPS *ops,REGUESTTRAMPOLINE *trampoline);
#ifdef __cplusplus
}
#endif
#endif
