#ifndef RE_GUEST_THREAD_CONTEXT_H
#define RE_GUEST_THREAD_CONTEXT_H
#include "re_guest_cpu.h"
#include "re_guest_tls_modules.h"
#include "re_guest_pthread_keys.h"
#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    RE_GUEST_THREAD_LIFECYCLE_RUNNING=1,
    RE_GUEST_THREAD_LIFECYCLE_EXITING=2,
    RE_GUEST_THREAD_LIFECYCLE_TERMINATED=3
} REGUESTTHREADLIFECYCLE;

/* Per-guest-thread architectural state. This is guest state only: it must
 * never alias host TLS or host TPIDR registers. The TP field is opaque until
 * the original guest ABI establishes its exact register convention. */
typedef struct {
    REGUESTCPU cpu;
    uint32_t guest_thread_pointer;
    uint8_t guest_thread_pointer_valid;
    uint8_t active;
    uint8_t lifecycle_state;
    uint32_t exit_value;
    REGUESTPTHREADKEYTHREAD pthread_keys;
} REGUESTTHREADCONTEXT;

typedef enum {
    RE_GUEST_THREAD_CONTEXT_OK=0,
    RE_GUEST_THREAD_CONTEXT_E_ARGUMENT=-940,
    RE_GUEST_THREAD_CONTEXT_E_STATE=-941,
    RE_GUEST_THREAD_CONTEXT_E_TP_UNSET=-942,
    RE_GUEST_THREAD_CONTEXT_E_TLS_MODULE=-943
} REGUESTTHREADCONTEXTStatus;

/* Finalize a guest context and discard its per-thread pthread key values. */
/* Run guest pthread destructors, then finalize the context. The max_passes
 * value must come from verified target ABI evidence. TLS arena ownership stays
 * with the thread manager and must be released separately. */
REGUESTTHREADCONTEXTStatus re_guest_thread_context_exit(
    REGUESTTHREADCONTEXT *context,const REGUESTPTHREADKEYREGISTRY *registry,
    uint32_t exit_value,uint32_t max_destructor_passes,
    REGUESTPTHREADDESTRUCTORINVOKE invoke,void *user_data);
REGUESTTHREADCONTEXTStatus re_guest_thread_context_destroy(
    REGUESTTHREADCONTEXT *context);
REGUESTTHREADCONTEXTStatus re_guest_thread_context_init(
    REGUESTTHREADCONTEXT *context,uint32_t entry,int thumb);
REGUESTTHREADCONTEXTStatus re_guest_thread_context_set_tp(
    REGUESTTHREADCONTEXT *context,uint32_t guest_tp);
REGUESTTHREADCONTEXTStatus re_guest_thread_context_clear_tp(
    REGUESTTHREADCONTEXT *context);
REGUESTTHREADCONTEXTStatus re_guest_thread_context_get_tp(
    const REGUESTTHREADCONTEXT *context,uint32_t *guest_tp);
/* Bind the opaque TP from one module's per-thread DTV entry. This does not
 * assign TPIDR/ABI semantics; it only transfers the allocator's guest address. */
REGUESTTHREADCONTEXTStatus re_guest_thread_context_bind_tls(
    REGUESTTHREADCONTEXT *context,const REGUESTTLSDTV *dtv,uint32_t module_id);
/* Snapshot/restore the currently modeled guest CPU and opaque TP. */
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
