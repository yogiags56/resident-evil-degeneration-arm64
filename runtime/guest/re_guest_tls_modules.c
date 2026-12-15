#include "re_guest_tls_modules.h"
#include <string.h>
static int power_of_two(uint32_t v) { return v && (v & (v-1u))==0u; }
void re_guest_tls_registry_init(REGUESTTLSREGISTRY *r) { if(r){memset(r,0,sizeof(*r));r->next_module_id=1u;} }
REGUESTTLSMODULEStatus re_guest_tls_register_module(REGUESTTLSREGISTRY *r,uint32_t a,size_t mem,size_t file,const void *bytes,uint32_t *id) {
 REGUESTTLSMODULE p;
 if(!r||!id||(!bytes&&file))return RE_GUEST_TLS_MODULE_E_ARGUMENT;
 if(!mem||file>mem)return RE_GUEST_TLS_MODULE_E_LAYOUT;
 if(!a)a=1u;
 if(!power_of_two(a)||a>RE_GUEST_TLS_MAX_ALIGNMENT)return RE_GUEST_TLS_MODULE_E_LAYOUT;
 if(r->count>=RE_GUEST_TLS_MAX_MODULES||r->next_module_id==0u)return RE_GUEST_TLS_MODULE_E_CAPACITY;
 memset(&p,0,sizeof(p));p.module_id=r->next_module_id;p.alignment=a;p.memory_size=mem;p.file_size=file;p.template_bytes=(const uint8_t *)bytes;p.active=1u;
 r->modules[r->count++]=p;r->next_module_id++;*id=p.module_id;return RE_GUEST_TLS_MODULE_OK;
}
const REGUESTTLSMODULE *re_guest_tls_find_module(const REGUESTTLSREGISTRY *r,uint32_t id) {
 if(!r||!id)return NULL;for(size_t i=0;i<r->count;i++)if(r->modules[i].active&&r->modules[i].module_id==id)return &r->modules[i];return NULL;
}
void re_guest_tls_dtv_init(REGUESTTLSDTV *d) { if(d)memset(d,0,sizeof(*d)); }
const REGUESTTLSDTVENTRY *re_guest_tls_dtv_lookup(const REGUESTTLSDTV *d,uint32_t id) {
 if(!d||!id)return NULL;for(size_t i=0;i<d->count;i++)if(d->entries[i].active&&d->entries[i].module_id==id)return &d->entries[i];return NULL;
}
REGUESTTLSMODULEStatus re_guest_tls_dtv_bind(REGUESTTLSDTV *d,const REGUESTTLSREGISTRY *r,uint32_t id,const REGUESTTLSBLOCK *b) {
 const REGUESTTLSMODULE *m;REGUESTTLSDTVENTRY p;
 if(!d||!r||!b||!b->active)return RE_GUEST_TLS_MODULE_E_ARGUMENT;
 m=re_guest_tls_find_module(r,id);if(!m)return RE_GUEST_TLS_MODULE_E_NOT_FOUND;
 if(re_guest_tls_dtv_lookup(d,id))return RE_GUEST_TLS_MODULE_E_DUPLICATE;
 if(b->block_size<m->memory_size||(b->guest_base%m->alignment)!=0u||b->thread_pointer<b->guest_base||
    ((uint64_t)b->thread_pointer-(uint64_t)b->guest_base)>=(uint64_t)b->block_size||
    (((uint64_t)b->thread_pointer-(uint64_t)b->guest_base)&7u)!=0u)return RE_GUEST_TLS_MODULE_E_LAYOUT;
 if(d->count>=RE_GUEST_TLS_MAX_DTV_ENTRIES)return RE_GUEST_TLS_MODULE_E_CAPACITY;
 memset(&p,0,sizeof(p));p.module_id=id;p.guest_base=b->guest_base;p.thread_pointer=b->thread_pointer;p.block_size=b->block_size;p.thread_pointer_offset=(size_t)((uint64_t)b->thread_pointer-(uint64_t)b->guest_base);p.active=1u;
 d->entries[d->count++]=p;return RE_GUEST_TLS_MODULE_OK;
}
REGUESTTLSMODULEStatus re_guest_tls_dtv_unbind(REGUESTTLSDTV *d,uint32_t id) {
 if(!d||!id)return RE_GUEST_TLS_MODULE_E_ARGUMENT;
 for(size_t i=0;i<d->count;i++)if(d->entries[i].active&&d->entries[i].module_id==id){
  for(size_t j=i+1u;j<d->count;j++)d->entries[j-1u]=d->entries[j];
  memset(&d->entries[--d->count],0,sizeof(d->entries[0]));return RE_GUEST_TLS_MODULE_OK;
 }
 return RE_GUEST_TLS_MODULE_E_NOT_FOUND;
}
