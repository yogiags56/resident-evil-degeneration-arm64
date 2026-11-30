#include "re_guest_trampoline.h"
#include <string.h>

static void clear(REGUESTTRAMPOLINE *t) {
 if(t) memset(t,0,sizeof(*t));
}
REGUESTTRAMPOLINEStatus re_guest_trampoline_publish(
 const REGUESTTRAMPOLINEOPS *ops,const void *code,size_t code_size,
 size_t entry_offset,int thumb,REGUESTTRAMPOLINE *t) {
 void *token=NULL,*alias=NULL;
 uint32_t base=0;
 uint64_t entry;
 size_t fetch_width;
 if(t) clear(t);
 if(!ops||!ops->allocate_rw||!ops->sync_instruction_cache||
    !ops->seal_rx||!ops->release||!code||!code_size||!t||
    (thumb!=0&&thumb!=1)||entry_offset>=code_size)
  return RE_GUEST_TRAMPOLINE_E_ARGUMENT;
 fetch_width=thumb?2u:4u;
 if(code_size-entry_offset<fetch_width||
    (!thumb&&(entry_offset&3u))||(thumb&&(entry_offset&1u)))
  return RE_GUEST_TRAMPOLINE_E_RANGE;
 if(!ops->allocate_rw(ops->context,code_size,&token,&base,&alias)||
    !token||!base||!alias) {
  if(token) ops->release(ops->context,token,base,code_size);
  return RE_GUEST_TRAMPOLINE_E_BACKEND;
 }
 if((uint64_t)code_size>0x100000000ULL-(uint64_t)base) {
  ops->release(ops->context,token,base,code_size);
  return RE_GUEST_TRAMPOLINE_E_RANGE;
 }
 entry=(uint64_t)base+(uint64_t)entry_offset;
 if(entry>UINT32_MAX||(thumb?((entry&1u)!=0):((entry&3u)!=0))) {
  ops->release(ops->context,token,base,code_size);
  return RE_GUEST_TRAMPOLINE_E_RANGE;
 }
 memcpy(alias,code,code_size);
 if(!ops->sync_instruction_cache(ops->context,alias,code_size)||
    !ops->seal_rx(ops->context,token,base,code_size)) {
  ops->release(ops->context,token,base,code_size);
  return RE_GUEST_TRAMPOLINE_E_BACKEND;
 }
 t->token=token;t->guest_base=base;
 t->guest_function_pointer=(uint32_t)entry|(thumb?1u:0u);
 t->size=code_size;t->sealed=1u;
 return RE_GUEST_TRAMPOLINE_OK;
}
REGUESTTRAMPOLINEStatus re_guest_trampoline_acquire(
 REGUESTTRAMPOLINE *t,uint32_t *function_pointer) {
 if(function_pointer) *function_pointer=0;
 if(!t||!function_pointer) return RE_GUEST_TRAMPOLINE_E_ARGUMENT;
 if(!t->sealed||!t->token||!t->size) return RE_GUEST_TRAMPOLINE_E_STATE;
 if(t->active_calls==UINT32_MAX) return RE_GUEST_TRAMPOLINE_E_BUSY;
 t->active_calls++;
 *function_pointer=t->guest_function_pointer;
 return RE_GUEST_TRAMPOLINE_OK;
}
REGUESTTRAMPOLINEStatus re_guest_trampoline_release_call(REGUESTTRAMPOLINE *t) {
 if(!t) return RE_GUEST_TRAMPOLINE_E_ARGUMENT;
 if(!t->sealed||!t->active_calls) return RE_GUEST_TRAMPOLINE_E_STATE;
 t->active_calls--;
 return RE_GUEST_TRAMPOLINE_OK;
}
REGUESTTRAMPOLINEStatus re_guest_trampoline_destroy(
 const REGUESTTRAMPOLINEOPS *ops,REGUESTTRAMPOLINE *t) {
 if(!ops||!ops->release||!t) return RE_GUEST_TRAMPOLINE_E_ARGUMENT;
 if(!t->sealed||!t->token) return RE_GUEST_TRAMPOLINE_E_STATE;
 if(t->active_calls) return RE_GUEST_TRAMPOLINE_E_BUSY;
 ops->release(ops->context,t->token,t->guest_base,t->size);
 clear(t);
 return RE_GUEST_TRAMPOLINE_OK;
}
