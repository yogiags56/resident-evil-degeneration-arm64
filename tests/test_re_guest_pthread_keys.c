#include "re_guest_pthread_keys.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>

int main(void) {
    REGUESTPTHREADKEYREGISTRY registry={0};
    REGUESTPTHREADKEYTHREAD a={0},b={0};
    uint32_t key=0u,key2=0u,value=0u,destructor=0u;
    uint32_t taken_key=0u,taken_destructor=0u,taken_value=0u;
    re_guest_pthread_keys_registry_init(&registry);
    re_guest_pthread_keys_thread_init(&a);
    re_guest_pthread_keys_thread_init(&b);

    assert(re_guest_pthread_key_create(&registry,0x1001u,&key)==RE_GUEST_PTHREAD_KEYS_OK);
    assert(key!=0u);
    assert(re_guest_pthread_key_get_destructor(&registry,key,&destructor)==RE_GUEST_PTHREAD_KEYS_OK);
    assert(destructor==0x1001u);
    assert(re_guest_pthread_setspecific(&registry,&a,key,0x61000000u)==RE_GUEST_PTHREAD_KEYS_OK);
    assert(re_guest_pthread_setspecific(&registry,&b,key,0x62000000u)==RE_GUEST_PTHREAD_KEYS_OK);
    assert(re_guest_pthread_getspecific(&registry,&a,key,&value)==RE_GUEST_PTHREAD_KEYS_OK && value==0x61000000u);
    assert(re_guest_pthread_getspecific(&registry,&b,key,&value)==RE_GUEST_PTHREAD_KEYS_OK && value==0x62000000u);

    /* A null value clears the calling thread's key only. */
    assert(re_guest_pthread_setspecific(&registry,&a,key,0u)==RE_GUEST_PTHREAD_KEYS_OK);
    assert(re_guest_pthread_getspecific(&registry,&a,key,&value)==RE_GUEST_PTHREAD_KEYS_OK && value==0u);
    assert(re_guest_pthread_getspecific(&registry,&b,key,&value)==RE_GUEST_PTHREAD_KEYS_OK && value==0x62000000u);

    /* Destructors are returned to the runtime, never invoked as host pointers. */
    assert(re_guest_pthread_keys_take_destructor(&registry,&b,&taken_key,&taken_destructor,&taken_value)==1);
    assert(taken_key==key && taken_destructor==0x1001u && taken_value==0x62000000u);
    assert(re_guest_pthread_getspecific(&registry,&b,key,&value)==RE_GUEST_PTHREAD_KEYS_OK && value==0u);
    assert(re_guest_pthread_keys_take_destructor(&registry,&b,&taken_key,&taken_destructor,&taken_value)==0);

    /* A destructor pass snapshots all callbacks before any guest callback runs. */
    {
        REGUESTPTHREADDESTRUCTORCALL calls[RE_GUEST_PTHREAD_KEY_VALUES_MAX];
        int count=0;
        assert(re_guest_pthread_setspecific(&registry,&b,key,0x62000004u)==RE_GUEST_PTHREAD_KEYS_OK);
        count=re_guest_pthread_keys_collect_destructor_pass(&registry,&b,calls,
            RE_GUEST_PTHREAD_KEY_VALUES_MAX);
        assert(count==1);
        assert(calls[0].key_id==key && calls[0].destructor_guest_address==0x1001u);
        assert(calls[0].guest_value==0x62000004u);
        /* Model a guest destructor repopulating the same key. It is deferred. */
        assert(re_guest_pthread_setspecific(&registry,&b,key,0x62000008u)==RE_GUEST_PTHREAD_KEYS_OK);
        count=re_guest_pthread_keys_collect_destructor_pass(&registry,&b,calls,
            RE_GUEST_PTHREAD_KEY_VALUES_MAX);
        assert(count==1 && calls[0].guest_value==0x62000008u);
    }

    assert(re_guest_pthread_key_create(&registry,0u,&key2)==RE_GUEST_PTHREAD_KEYS_OK);
    assert(re_guest_pthread_setspecific(&registry,&a,key2,0x63000000u)==RE_GUEST_PTHREAD_KEYS_OK);
    assert(re_guest_pthread_keys_take_destructor(&registry,&a,&taken_key,&taken_destructor,&taken_value)==0);
    /* Keys without a destructor keep their value until thread teardown. */
    assert(re_guest_pthread_getspecific(&registry,&a,key2,&value)==RE_GUEST_PTHREAD_KEYS_OK && value==0x63000000u);
    assert(re_guest_pthread_keys_take_destructor(&registry,&a,&taken_key,&taken_destructor,&taken_value)==0);
    assert(re_guest_pthread_getspecific(&registry,&a,key2,&value)==RE_GUEST_PTHREAD_KEYS_OK && value==0x63000000u);

    assert(re_guest_pthread_key_delete(&registry,key)==RE_GUEST_PTHREAD_KEYS_OK);
    assert(re_guest_pthread_key_delete(&registry,key)==RE_GUEST_PTHREAD_KEYS_E_KEY);
    assert(re_guest_pthread_getspecific(&registry,&b,key,&value)==RE_GUEST_PTHREAD_KEYS_E_KEY && value==0u);
    assert(re_guest_pthread_setspecific(&registry,&b,key,0x64000000u)==RE_GUEST_PTHREAD_KEYS_E_KEY);
    assert(re_guest_pthread_key_get_destructor(&registry,key,&destructor)==RE_GUEST_PTHREAD_KEYS_E_KEY);

    /* Deleted-key slots are reclaimed without leaking stale values to new keys. */
    assert(re_guest_pthread_key_create(&registry,0u,&key)==RE_GUEST_PTHREAD_KEYS_OK);
    assert(key!=key2);
    assert(re_guest_pthread_setspecific(&registry,&a,key,0x65000000u)==RE_GUEST_PTHREAD_KEYS_OK);
    assert(re_guest_pthread_getspecific(&registry,&a,key,&value)==RE_GUEST_PTHREAD_KEYS_OK && value==0x65000000u);

    assert(re_guest_pthread_key_create(NULL,0u,&key)==RE_GUEST_PTHREAD_KEYS_E_ARGUMENT);
    assert(re_guest_pthread_setspecific(&registry,NULL,key,1u)==RE_GUEST_PTHREAD_KEYS_E_ARGUMENT);
    assert(re_guest_pthread_getspecific(&registry,&a,key,NULL)==RE_GUEST_PTHREAD_KEYS_E_ARGUMENT);
    assert(re_guest_pthread_keys_take_destructor(NULL,&a,&taken_key,&taken_destructor,&taken_value)==RE_GUEST_PTHREAD_KEYS_E_ARGUMENT);

    for(uint32_t i=0u;i<RE_GUEST_PTHREAD_KEYS_MAX-2u;i++) {
        uint32_t extra=0u;
        assert(re_guest_pthread_key_create(&registry,0u,&extra)==RE_GUEST_PTHREAD_KEYS_OK);
    }
    {
        uint32_t extra=0u;
        assert(re_guest_pthread_key_create(&registry,0u,&extra)==RE_GUEST_PTHREAD_KEYS_E_CAPACITY);
    }
    /* Capacity failure must not partially consume a destructor pass. */
    {
        REGUESTPTHREADDESTRUCTORCALL calls[1];
        uint32_t extra_key=0u;
        assert(re_guest_pthread_key_create(&registry,0x2001u,&extra_key)==RE_GUEST_PTHREAD_KEYS_OK);
        assert(re_guest_pthread_setspecific(&registry,&a,key,0x66000000u)==RE_GUEST_PTHREAD_KEYS_OK);
        assert(re_guest_pthread_setspecific(&registry,&a,extra_key,0x67000000u)==RE_GUEST_PTHREAD_KEYS_OK);
        assert(re_guest_pthread_keys_collect_destructor_pass(&registry,&a,calls,1u)==RE_GUEST_PTHREAD_KEYS_E_CAPACITY);
        assert(re_guest_pthread_getspecific(&registry,&a,key,&value)==RE_GUEST_PTHREAD_KEYS_OK && value==0x66000000u);
        assert(re_guest_pthread_getspecific(&registry,&a,extra_key,&value)==RE_GUEST_PTHREAD_KEYS_OK && value==0x67000000u);
    }
    /* Thread teardown discards values even for keys without destructors. */
    re_guest_pthread_keys_thread_clear(&a);
    assert(re_guest_pthread_getspecific(&registry,&a,key2,&value)==RE_GUEST_PTHREAD_KEYS_OK && value==0u);

    puts("Guest pthread key registry and per-thread value tests: PASS");
    return 0;
}
