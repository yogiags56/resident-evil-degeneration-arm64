#include "re_guest_thread_context.h"
#include <string.h>

REGUESTTHREADCONTEXTStatus re_guest_thread_context_init(
    REGUESTTHREADCONTEXT *context,uint32_t entry,int thumb) {
    if(!context)return RE_GUEST_THREAD_CONTEXT_E_ARGUMENT;
    memset(context,0,sizeof(*context));
    re_guest_cpu_reset(&context->cpu,entry,thumb);
    context->active=1u;
    return RE_GUEST_THREAD_CONTEXT_OK;
}

REGUESTTHREADCONTEXTStatus re_guest_thread_context_set_tp(
    REGUESTTHREADCONTEXT *context,uint32_t guest_tp) {
    if(!context)return RE_GUEST_THREAD_CONTEXT_E_ARGUMENT;
    if(!context->active)return RE_GUEST_THREAD_CONTEXT_E_STATE;
    context->guest_thread_pointer=guest_tp;
    context->guest_thread_pointer_valid=1u;
    return RE_GUEST_THREAD_CONTEXT_OK;
}

REGUESTTHREADCONTEXTStatus re_guest_thread_context_clear_tp(
    REGUESTTHREADCONTEXT *context) {
    if(!context)return RE_GUEST_THREAD_CONTEXT_E_ARGUMENT;
    if(!context->active)return RE_GUEST_THREAD_CONTEXT_E_STATE;
    context->guest_thread_pointer=0u;
    context->guest_thread_pointer_valid=0u;
    return RE_GUEST_THREAD_CONTEXT_OK;
}

REGUESTTHREADCONTEXTStatus re_guest_thread_context_get_tp(
    const REGUESTTHREADCONTEXT *context,uint32_t *guest_tp) {
    if(!context||!guest_tp)return RE_GUEST_THREAD_CONTEXT_E_ARGUMENT;
    if(!context->active)return RE_GUEST_THREAD_CONTEXT_E_STATE;
    if(!context->guest_thread_pointer_valid)return RE_GUEST_THREAD_CONTEXT_E_TP_UNSET;
    *guest_tp=context->guest_thread_pointer;
    return RE_GUEST_THREAD_CONTEXT_OK;
}

REGUESTTHREADCONTEXTStatus re_guest_thread_context_save(
    REGUESTTHREADCONTEXT *context,const REGUESTCPU *cpu,
    uint32_t guest_tp,int guest_tp_valid) {
    if(!context||!cpu||(guest_tp_valid!=0&&guest_tp_valid!=1))
        return RE_GUEST_THREAD_CONTEXT_E_ARGUMENT;
    if(!context->active)return RE_GUEST_THREAD_CONTEXT_E_STATE;
    context->cpu=*cpu;
    context->guest_thread_pointer=guest_tp_valid?guest_tp:0u;
    context->guest_thread_pointer_valid=(uint8_t)guest_tp_valid;
    return RE_GUEST_THREAD_CONTEXT_OK;
}

REGUESTTHREADCONTEXTStatus re_guest_thread_context_restore(
    const REGUESTTHREADCONTEXT *context,REGUESTCPU *cpu,
    uint32_t *guest_tp,int *guest_tp_valid) {
    if(!context||!cpu||!guest_tp||!guest_tp_valid)
        return RE_GUEST_THREAD_CONTEXT_E_ARGUMENT;
    if(!context->active)return RE_GUEST_THREAD_CONTEXT_E_STATE;
    *cpu=context->cpu;
    *guest_tp=context->guest_thread_pointer;
    *guest_tp_valid=(int)context->guest_thread_pointer_valid;
    return RE_GUEST_THREAD_CONTEXT_OK;
}
