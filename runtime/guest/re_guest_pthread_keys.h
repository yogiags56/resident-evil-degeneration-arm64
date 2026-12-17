#ifndef RE_GUEST_PTHREAD_KEYS_H
#define RE_GUEST_PTHREAD_KEYS_H
#include <stdint.h>
#include <stddef.h>
#ifdef __cplusplus
extern "C" {
#endif

#define RE_GUEST_PTHREAD_KEYS_MAX 64u
#define RE_GUEST_PTHREAD_KEY_VALUES_MAX 64u

typedef enum {
    RE_GUEST_PTHREAD_KEYS_OK=0,
    RE_GUEST_PTHREAD_KEYS_E_ARGUMENT=-960,
    RE_GUEST_PTHREAD_KEYS_E_CAPACITY=-961,
    RE_GUEST_PTHREAD_KEYS_E_KEY=-962,
    RE_GUEST_PTHREAD_KEYS_E_STATE=-963,
    RE_GUEST_PTHREAD_KEYS_E_CALLBACK=-964
} REGUESTPTHREADKEYSStatus;

typedef struct {
    uint32_t key_id;
    uint32_t value;
} REGUESTPTHREADKEYVALUE;

typedef struct {
    REGUESTPTHREADKEYVALUE values[RE_GUEST_PTHREAD_KEY_VALUES_MAX];
} REGUESTPTHREADKEYTHREAD;

typedef struct {
    uint32_t key_id;
    uint32_t destructor_guest_address;
    uint8_t active;
} REGUESTPTHREADKEYDEF;

typedef struct {
    uint32_t key_id;
    uint32_t destructor_guest_address;
    uint32_t guest_value;
} REGUESTPTHREADDESTRUCTORCALL;

typedef int (*REGUESTPTHREADDESTRUCTORINVOKE)(
    uint32_t destructor_guest_address,uint32_t guest_value,void *user_data);


typedef struct {
    REGUESTPTHREADKEYDEF entries[RE_GUEST_PTHREAD_KEYS_MAX];
    uint32_t next_key_id;
    uint8_t active;
} REGUESTPTHREADKEYREGISTRY;

void re_guest_pthread_keys_registry_init(REGUESTPTHREADKEYREGISTRY *registry);
void re_guest_pthread_keys_thread_init(REGUESTPTHREADKEYTHREAD *thread);
/* Discard every per-thread value during guest thread teardown. */
void re_guest_pthread_keys_thread_clear(REGUESTPTHREADKEYTHREAD *thread);
REGUESTPTHREADKEYSStatus re_guest_pthread_key_create(
    REGUESTPTHREADKEYREGISTRY *registry,uint32_t destructor_guest_address,
    uint32_t *key_out);
REGUESTPTHREADKEYSStatus re_guest_pthread_key_delete(
    REGUESTPTHREADKEYREGISTRY *registry,uint32_t key_id);
REGUESTPTHREADKEYSStatus re_guest_pthread_setspecific(
    const REGUESTPTHREADKEYREGISTRY *registry,REGUESTPTHREADKEYTHREAD *thread,
    uint32_t key_id,uint32_t guest_value);
REGUESTPTHREADKEYSStatus re_guest_pthread_getspecific(
    const REGUESTPTHREADKEYREGISTRY *registry,
    const REGUESTPTHREADKEYTHREAD *thread,uint32_t key_id,
    uint32_t *guest_value_out);
REGUESTPTHREADKEYSStatus re_guest_pthread_key_get_destructor(
    const REGUESTPTHREADKEYREGISTRY *registry,uint32_t key_id,
    uint32_t *destructor_guest_address_out);
/* Removes one non-null value with a registered destructor before returning
 * its callback and value. The runtime must invoke the guest callback itself.
 * Returns 1 when a callback is ready, 0 when none remain, or a negative status.
 */
/* Snapshot one destructor pass. Values are cleared before callbacks run,
 * so values re-established by a callback are deferred to the next pass.
 * Returns a negative status on error, otherwise the number of callbacks.
 */
int re_guest_pthread_keys_collect_destructor_pass(
    const REGUESTPTHREADKEYREGISTRY *registry,REGUESTPTHREADKEYTHREAD *thread,
    REGUESTPTHREADDESTRUCTORCALL *calls,size_t call_capacity);
/* Run bounded destructor passes. The caller supplies the ABI-derived
 * iteration limit and a bridge that invokes guest callbacks. Returns the
 * callback count or a negative REGUESTPTHREADKEYSStatus.
 */
int re_guest_pthread_keys_run_destructor_iterations(
    const REGUESTPTHREADKEYREGISTRY *registry,REGUESTPTHREADKEYTHREAD *thread,
    uint32_t max_passes,REGUESTPTHREADDESTRUCTORINVOKE invoke,void *user_data);
int re_guest_pthread_keys_take_destructor(
    const REGUESTPTHREADKEYREGISTRY *registry,REGUESTPTHREADKEYTHREAD *thread,
    uint32_t *key_id_out,uint32_t *destructor_guest_address_out,
    uint32_t *guest_value_out);

#ifdef __cplusplus
}
#endif
#endif
