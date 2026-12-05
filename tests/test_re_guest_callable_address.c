#include "re_guest_callable_address.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

int main(void) {
    static uint8_t rx[64], rw[64], rwx[64];
    REGUESTMEMORY memory;
    REGUESTCALLABLEADDRESS callable;

    re_guest_memory_init(&memory);
    assert(re_guest_memory_map_ex(&memory, 0x1000u, sizeof(rx), rx,
        RE_GUEST_MEM_READ | RE_GUEST_MEM_EXEC,
        RE_GUEST_MEM_TYPE_NORMAL) == RE_GUEST_MEM_OK);
    assert(re_guest_memory_map_ex(&memory, 0x2000u, sizeof(rw), rw,
        RE_GUEST_MEM_READ | RE_GUEST_MEM_WRITE,
        RE_GUEST_MEM_TYPE_NORMAL) == RE_GUEST_MEM_OK);
    assert(re_guest_memory_map_ex(&memory, 0x3000u, sizeof(rwx), rwx,
        RE_GUEST_MEM_READ | RE_GUEST_MEM_WRITE | RE_GUEST_MEM_EXEC,
        RE_GUEST_MEM_TYPE_NORMAL) == RE_GUEST_MEM_OK);

    /* A32 function pointers must be word-aligned and point into RX memory. */
    assert(re_guest_callable_address_validate(&memory, 0x1000u,
        &callable) == RE_GUEST_CALLABLE_OK);
    assert(callable.entry_address == 0x1000u && callable.thumb_state == 0u);
    assert(re_guest_callable_address_validate(&memory, 0x1002u,
        &callable) == RE_GUEST_CALLABLE_E_ALIGNMENT);

    /* Thumb function pointers carry bit 0; execution starts at bit0-cleared PC. */
    assert(re_guest_callable_address_validate(&memory, 0x1001u,
        &callable) == RE_GUEST_CALLABLE_OK);
    assert(callable.entry_address == 0x1000u && callable.thumb_state == 1u);
    assert(re_guest_callable_address_validate(&memory, 0x1003u,
        &callable) == RE_GUEST_CALLABLE_OK);
    assert(callable.entry_address == 0x1002u && callable.thumb_state == 1u);

    /* Data-only, writable, and W+X regions are never callable. */
    assert(re_guest_callable_address_validate(&memory, 0x2000u,
        &callable) == RE_GUEST_CALLABLE_E_PERMISSION);
    assert(re_guest_callable_address_validate(&memory, 0x3000u,
        &callable) == RE_GUEST_CALLABLE_E_PERMISSION);

    /* Reject null, unmapped and instruction-width boundary crossings. */
    assert(re_guest_callable_address_validate(&memory, 0u,
        &callable) == RE_GUEST_CALLABLE_E_ARGUMENT);
    assert(re_guest_callable_address_validate(&memory, 0x4000u,
        &callable) == RE_GUEST_CALLABLE_E_MAPPING);
    assert(re_guest_callable_address_validate(&memory, 0x1041u,
        &callable) == RE_GUEST_CALLABLE_E_MAPPING);

    /* Failure clears the output so stale callable state cannot escape. */
    memset(&callable, 0xa5, sizeof(callable));
    assert(re_guest_callable_address_validate(&memory, 0x2001u,
        &callable) == RE_GUEST_CALLABLE_E_PERMISSION);
    assert(callable.entry_address == 0u && callable.thumb_state == 0u);

    puts("Guest ARM/Thumb callable address tests: PASS");
    return 0;
}
