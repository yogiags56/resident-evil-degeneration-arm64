#ifndef RE_GUEST_THREAD_CONTEXT_H
#define RE_GUEST_THREAD_CONTEXT_H
#include "re_guest_cpu.h"
#ifdef __cplusplus
extern "C" {
#endif

/* Per-guest-thread architectural state. This is guest state only: it must
 * never alias host TLS or host TPIDR registers. The TP field is opaque until
 * the original guest ABI establishes its exact register convention. */
typedef struct {
    REGUESTCPU cpu;
    uint32_t guest_thread_pointer;
    uint8_t guest_thread_pointer_valid;
    uint8_t active;
} REGUESTTHREADCONTEXT;

typedef enum {
    RE_GUEST_THREAD_CONTEXT_OK=0,
    RE_GUEST_THREAD_CONTEXT_E_ARGUMENT=-940,
    RE_GUEST_THREAD_CONTEXT_E_STATE=-941,
    RE_GUEST_THREAD_CONTEXT_E_TP_UNSET=-942
} REGUESTTHREADCONTEXTStatus;

/* Initialize a standalone guest thread context at an ARM/Thumb entry point. */
REGUESTTHREADCONTEXTStatus re_guest_thread_context_init(
    REGUESTTHREADCONTEXT *context,uint32_t entry,int thumb);
/* Store an ABI-opaque guest TP value without touching host registers. */
REGUESTTHREADCONTEXTStatus re_guest_thread_context_set_tp(
    REGUESTTHREADCONTEXT *context,uint32_t guest_tp);
REGUESTTHREADCONTEXTStatus re_guest_thread_context_clear_tp(
    REGUESTTHREADCONTEXT *context);
REGUESTTHREADCONTEXTStatus re_guest_thread_context_get_tp(
    const REGUESTTHREADCONTEXT *context,uint32_t *guest_tp);
/* Atomically snapshot/restore the currently modeled guest CPU and opaque TP.
 * This is a context-state primitive, not a scheduler or host-register switch. */
REGUESTTHREADCONTEXTStatus re_guest_thread_context_save(
    REGUESTTHREADCONTEXT *context,const REGUESTCPU *cpu,
    uint32_t guest_tp,int guest_tp_valid);
REGUESTTHREADCONTEXTStatus re_guest_thread_context_restore(
    const REGUESTTHREADCONTEXT *context,REGUESTCPU *cpu,
    uint32_t *guest_tp,int *guest_tp_valid);
#ifdef __cplusplus
}
#endif
#endif
