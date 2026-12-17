#include "re_guest_thread_context.h"
#include <string.h>

REGUESTTHREADCONTEXTStatus re_guest_thread_context_init(
    REGUESTTHREADCONTEXT *context,uint32_t entry,int thumb) {
    if(!context)return RE_GUEST_THREAD_CONTEXT_E_ARGUMENT;
    memset(context,0,sizeof(*context));
    re_guest_cpu_reset(&context->cpu,entry,thumb);
    re_guest_pthread_keys_thread_init(&context->pthread_keys);
    context->lifecycle_state=RE_GUEST_THREAD_LIFECYCLE_RUNNING;
    context->active=1u;
    return RE_GUEST_THREAD_CONTEXT_OK;
}

REGUESTTHREADCONTEXTStatus re_guest_thread_context_destroy(
    REGUESTTHREADCONTEXT *context) {
    if(!context)return RE_GUEST_THREAD_CONTEXT_E_ARGUMENT;
    if(!context->active)return RE_GUEST_THREAD_CONTEXT_E_STATE;
    re_guest_pthread_keys_thread_clear(&context->pthread_keys);
    context->guest_thread_pointer=0u;
    context->guest_thread_pointer_valid=0u;
    context->active=0u;
    context->lifecycle_state=RE_GUEST_THREAD_LIFECYCLE_TERMINATED;
    return RE_GUEST_THREAD_CONTEXT_OK;
}

REGUESTTHREADCONTEXTStatus re_guest_thread_context_exit(
    REGUESTTHREADCONTEXT *context,const REGUESTPTHREADKEYREGISTRY *registry,
    uint32_t exit_value,uint32_t max_destructor_passes,
    REGUESTPTHREADDESTRUCTORINVOKE invoke,void *user_data) {
    int destructor_result;
    if(!context||!registry||!invoke||!max_destructor_passes)
        return RE_GUEST_THREAD_CONTEXT_E_ARGUMENT;
    if(!context->active||context->lifecycle_state!=RE_GUEST_THREAD_LIFECYCLE_RUNNING)
        return RE_GUEST_THREAD_CONTEXT_E_STATE;
    context->lifecycle_state=RE_GUEST_THREAD_LIFECYCLE_EXITING;
    destructor_result=re_guest_pthread_keys_run_destructor_iterations(
        registry,&context->pthread_keys,max_destructor_passes,invoke,user_data);
    /* The captured destructor pass has been drained even on callback failure.
     * Finalize this context exactly once; the caller observes the error. */
    re_guest_pthread_keys_thread_clear(&context->pthread_keys);
    context->guest_thread_pointer=0u;
    context->guest_thread_pointer_valid=0u;
    context->exit_value=exit_value;
    context->active=0u;
    context->lifecycle_state=RE_GUEST_THREAD_LIFECYCLE_TERMINATED;
    return destructor_result<0?RE_GUEST_THREAD_CONTEXT_E_STATE:RE_GUEST_THREAD_CONTEXT_OK;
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

REGUESTTHREADCONTEXTStatus re_guest_thread_context_bind_tls(
    REGUESTTHREADCONTEXT *context,const REGUESTTLSDTV *dtv,uint32_t module_id) {
    const REGUESTTLSDTVENTRY *match=NULL;
    if(!context||!dtv||!module_id)return RE_GUEST_THREAD_CONTEXT_E_ARGUMENT;
    if(!context->active)return RE_GUEST_THREAD_CONTEXT_E_STATE;
    if(dtv->count>RE_GUEST_TLS_MAX_DTV_ENTRIES)
        return RE_GUEST_THREAD_CONTEXT_E_STATE;
    for(size_t i=0u;i<dtv->count;i++) {
        const REGUESTTLSDTVENTRY *entry=&dtv->entries[i];
        if(!entry->active||entry->module_id!=module_id)continue;
        if(match)return RE_GUEST_THREAD_CONTEXT_E_STATE;
        match=entry;
    }
    if(!match)return RE_GUEST_THREAD_CONTEXT_E_TLS_MODULE;
    if(!match->block_size||match->thread_pointer_offset>=match->block_size||
       (uint64_t)match->guest_base+(uint64_t)match->thread_pointer_offset>0xffffffffULL||
       match->thread_pointer!=match->guest_base+(uint32_t)match->thread_pointer_offset)
        return RE_GUEST_THREAD_CONTEXT_E_STATE;
    context->guest_thread_pointer=match->thread_pointer;
    context->guest_thread_pointer_valid=1u;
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
