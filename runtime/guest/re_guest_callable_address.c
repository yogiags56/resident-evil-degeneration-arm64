#include "re_guest_callable_address.h"

#include <stddef.h>
#include <string.h>

REGUESTCALLABLEStatus re_guest_callable_address_validate(
    const REGUESTMEMORY *memory, uint32_t function_pointer,
    REGUESTCALLABLEADDRESS *callable) {
    uint32_t entry;
    uint8_t thumb;
    size_t width;
    void *host = NULL;
    REGUESTMEMStatus memory_status;
    const REGUESTMEMRegion *owner = NULL;

    if (callable) memset(callable, 0, sizeof(*callable));
    if (!memory || !callable || !function_pointer)
        return RE_GUEST_CALLABLE_E_ARGUMENT;

    thumb = (uint8_t)(function_pointer & 1u);
    entry = function_pointer & ~1u;
    width = thumb ? 2u : 4u;

    if ((!thumb && (entry & 3u)) || (thumb && (entry & 1u)))
        return RE_GUEST_CALLABLE_E_ALIGNMENT;

    for (size_t i = 0; i < RE_GUEST_MEMORY_MAX_REGIONS; ++i) {
        const REGUESTMEMRegion *region = &memory->regions[i];
        uint64_t end = (uint64_t)entry + width;
        uint64_t region_end;
        if (!region->active) continue;
        region_end = (uint64_t)region->base + region->size;
        if (entry < region->base || end > region_end) continue;
        owner = region;
        break;
    }
    if (!owner) return RE_GUEST_CALLABLE_E_MAPPING;
    if (!(owner->permissions & RE_GUEST_MEM_EXEC) ||
        (owner->permissions & RE_GUEST_MEM_WRITE))
        return RE_GUEST_CALLABLE_E_PERMISSION;

    memory_status = re_guest_memory_resolve(memory, entry, width,
        RE_GUEST_MEM_EXEC, &host);
    if (memory_status != RE_GUEST_MEM_OK || !host)
        return RE_GUEST_CALLABLE_E_MAPPING;

    callable->entry_address = entry;
    callable->thumb_state = thumb;
    return RE_GUEST_CALLABLE_OK;
}
