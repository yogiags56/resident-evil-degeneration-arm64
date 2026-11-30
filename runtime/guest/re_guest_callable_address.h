#ifndef RE_GUEST_CALLABLE_ADDRESS_H
#define RE_GUEST_CALLABLE_ADDRESS_H

#include <stdint.h>
#include "re_guest_memory.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    RE_GUEST_CALLABLE_OK = 0,
    RE_GUEST_CALLABLE_E_ARGUMENT = -1,
    RE_GUEST_CALLABLE_E_ALIGNMENT = -2,
    RE_GUEST_CALLABLE_E_MAPPING = -3,
    RE_GUEST_CALLABLE_E_PERMISSION = -4
} REGUESTCALLABLEStatus;

typedef struct {
    uint32_t entry_address;
    uint8_t thumb_state;
} REGUESTCALLABLEADDRESS;

/*
 * Validate an ELF-style ARM32 function pointer against guest executable
 * mappings. Bit 0 selects Thumb state; the returned entry address is
 * canonical (bit 0 cleared). Executable mappings must not be writable.
 * This validates an existing guest target; it does not create a trampoline.
 */
REGUESTCALLABLEStatus re_guest_callable_address_validate(
    const REGUESTMEMORY *memory, uint32_t function_pointer,
    REGUESTCALLABLEADDRESS *callable);

#ifdef __cplusplus
}
#endif
#endif
