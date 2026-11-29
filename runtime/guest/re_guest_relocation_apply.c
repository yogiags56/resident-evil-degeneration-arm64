#include "re_guest_relocation_apply.h"
#include "re_guest_arm_branch_reloc.h"
#include "re_guest_thumb16_branch_reloc.h"
#include <string.h>

typedef struct {
    uint8_t *destination;
    uint32_t value;
    uint8_t width;
} RE_RELOC_PLAN;

static uint32_t read_u32le(const uint8_t *p) {
    return (uint32_t)p[0] |
        ((uint32_t)p[1] << 8) |
        ((uint32_t)p[2] << 16) |
        ((uint32_t)p[3] << 24);
}

static uint16_t read_u16le(const uint8_t *p) {
    return (uint16_t)((uint16_t)p[0] | ((uint16_t)p[1] << 8));
}

static void write_u16le(uint8_t *p, uint16_t value) {
    p[0]=(uint8_t)value;
    p[1]=(uint8_t)(value >> 8);
}

static void write_u32le(uint8_t *p, uint32_t value) {
    p[0] = (uint8_t)value;
    p[1] = (uint8_t)(value >> 8);
    p[2] = (uint8_t)(value >> 16);
    p[3] = (uint8_t)(value >> 24);
}

static int is_a32_branch_relocation(uint32_t type) {
    return type==RE_ARM_R_PC24 || type==RE_ARM_R_PLT32 ||
           type==RE_ARM_R_CALL || type==RE_ARM_R_JUMP24;
}

static int is_thumb16_branch_relocation(uint32_t type) {
    return type==RE_ARM_R_THM_JUMP11 || type==RE_ARM_R_THM_JUMP8;
}

static int is_control_flow_relocation(uint32_t type) {
    switch(type) {
    case RE_ARM_R_PC24: case RE_ARM_R_THM_CALL: case RE_ARM_R_PLT32:
    case RE_ARM_R_CALL: case RE_ARM_R_JUMP24: case RE_ARM_R_THM_JUMP24:
    case RE_ARM_R_THM_JUMP19: case RE_ARM_R_THM_JUMP6:
    case RE_ARM_R_THM_JUMP11: case RE_ARM_R_THM_JUMP8:
        return 1;
    default:
        return 0;
    }
}

REGUESTRELOCApplyStatus re_guest_relocations_apply(
    REGUESTMEMORY *memory,
    const REGUESTRELOCATION *relocations,
    size_t count,
    size_t *failed_index) {
    RE_RELOC_PLAN plans[RE_GUEST_MEMORY_MAX_REGIONS];

    if (failed_index) *failed_index = count;
    if (!memory || (!relocations && count) ||
        count > RE_GUEST_MEMORY_MAX_REGIONS)
        return RE_GUEST_RELOC_APPLY_E_ARGUMENT;

    /* Preflight: validate every relocation and compute every result. */
    for (size_t i = 0; i < count; ++i) {
        const REGUESTRELOCATION *r = &relocations[i];
        uint32_t addend = r->addend;
        uint32_t value;
        uint32_t instruction = 0;
        uint16_t thumb_instruction = 0;
        uint16_t encoded_thumb = 0;
        uint8_t width = is_thumb16_branch_relocation(r->type) ? 2u : 4u;
        void *target = NULL;

        plans[i].destination = NULL;
        plans[i].value = 0;

        if ((r->target & (uint32_t)(width-1u)) != 0u) {
            if (failed_index) *failed_index = i;
            return RE_GUEST_RELOC_APPLY_E_ALIGNMENT;
        }
        if (r->has_explicit_addend > 1u || r->symbol_resolved > 1u) {
            if (failed_index) *failed_index = i;
            return RE_GUEST_RELOC_APPLY_E_ARGUMENT;
        }
        if (is_control_flow_relocation(r->type) &&
            !is_a32_branch_relocation(r->type) &&
            !is_thumb16_branch_relocation(r->type)) {
            if (failed_index) *failed_index = i;
            return RE_GUEST_RELOC_APPLY_E_CONTROL_FLOW;
        }
        if (r->type != RE_ARM_R_ABS32 &&
            r->type != RE_ARM_R_GLOB_DAT &&
            r->type != RE_ARM_R_JUMP_SLOT &&
            r->type != RE_ARM_R_RELATIVE &&
            !is_a32_branch_relocation(r->type) &&
            !is_thumb16_branch_relocation(r->type)) {
            if (failed_index) *failed_index = i;
            return RE_GUEST_RELOC_APPLY_E_UNSUPPORTED;
        }
        if (r->type == RE_ARM_R_RELATIVE && r->symbol_index != 0u) {
            if (failed_index) *failed_index = i;
            return RE_GUEST_RELOC_APPLY_E_RELATIVE_SYMBOL;
        }
        if ((r->type == RE_ARM_R_ABS32 ||
             r->type == RE_ARM_R_GLOB_DAT ||
             r->type == RE_ARM_R_JUMP_SLOT ||
             is_a32_branch_relocation(r->type) ||
             is_thumb16_branch_relocation(r->type)) && !r->symbol_resolved) {
            if (failed_index) *failed_index = i;
            return RE_GUEST_RELOC_APPLY_E_SYMBOL;
        }
        for (size_t j = 0; j < i; ++j) {
            uint32_t previous_width =
                is_thumb16_branch_relocation(relocations[j].type) ? 2u : 4u;
            uint64_t a0=r->target, a1=a0+width;
            uint64_t b0=relocations[j].target, b1=b0+previous_width;
            if (a0 < b1 && b0 < a1) {
                if (failed_index) *failed_index = i;
                return RE_GUEST_RELOC_APPLY_E_DUPLICATE;
            }
        }

        if (is_thumb16_branch_relocation(r->type)) {
            if (re_guest_memory_resolve(memory,r->target,2u,
                    RE_GUEST_MEM_READ,&target)!=RE_GUEST_MEM_OK) {
                if (failed_index) *failed_index=i;
                return RE_GUEST_RELOC_APPLY_E_TARGET;
            }
            thumb_instruction=read_u16le((const uint8_t *)target);
            value=(uint32_t)encoded_thumb;
        } else if (is_a32_branch_relocation(r->type)) {
            if (re_guest_memory_resolve(memory, r->target, 4u,
                    RE_GUEST_MEM_READ, &target) != RE_GUEST_MEM_OK) {
                if (failed_index) *failed_index = i;
                return RE_GUEST_RELOC_APPLY_E_TARGET;
            }
            instruction = read_u32le((const uint8_t *)target);
        } else if (!r->has_explicit_addend &&
            (r->type == RE_ARM_R_ABS32 || r->type == RE_ARM_R_RELATIVE)) {
            if (re_guest_memory_resolve(memory, r->target, 4u,
                    RE_GUEST_MEM_READ, &target) != RE_GUEST_MEM_OK) {
                if (failed_index) *failed_index = i;
                return RE_GUEST_RELOC_APPLY_E_TARGET;
            }
            addend = read_u32le((const uint8_t *)target);
        }

        target = NULL;
        if (re_guest_memory_resolve(memory, r->target, width,
                RE_GUEST_MEM_WRITE, &target) != RE_GUEST_MEM_OK) {
            if (failed_index) *failed_index = i;
            return RE_GUEST_RELOC_APPLY_E_PERMISSION;
        }

        if (is_thumb16_branch_relocation(r->type)) {
            REGUESTTHUMB16BRANCHRELOCStatus thumb_status =
                re_guest_thumb16_branch_reloc_encode(r->type,thumb_instruction,
                    r->target,r->symbol_value,(int32_t)r->addend,
                    r->has_explicit_addend,&encoded_thumb);
            if (thumb_status != RE_GUEST_THUMB16_BRANCH_RELOC_OK) {
                if (failed_index) *failed_index=i;
                if (thumb_status==RE_GUEST_THUMB16_BRANCH_RELOC_E_ALIGNMENT)
                    return RE_GUEST_RELOC_APPLY_E_ALIGNMENT;
                if (thumb_status==RE_GUEST_THUMB16_BRANCH_RELOC_E_RANGE)
                    return RE_GUEST_RELOC_APPLY_E_TARGET;
                return RE_GUEST_RELOC_APPLY_E_CONTROL_FLOW;
            }
        } else if (is_a32_branch_relocation(r->type)) {
            REGUESTARMBRANCHRELOCStatus branch_status =
                re_guest_arm_branch_reloc_encode(r->type, instruction,
                    r->target, r->symbol_value, (int32_t)r->addend,
                    r->has_explicit_addend, &value);
            if (branch_status != RE_GUEST_ARM_BRANCH_RELOC_OK) {
                if (failed_index) *failed_index = i;
                if (branch_status == RE_GUEST_ARM_BRANCH_RELOC_E_ALIGNMENT)
                    return RE_GUEST_RELOC_APPLY_E_ALIGNMENT;
                if (branch_status == RE_GUEST_ARM_BRANCH_RELOC_E_RANGE)
                    return RE_GUEST_RELOC_APPLY_E_TARGET;
                return RE_GUEST_RELOC_APPLY_E_CONTROL_FLOW;
            }
        } else switch (r->type) {
        case RE_ARM_R_RELATIVE:
            value = r->load_bias + addend;
            break;
        case RE_ARM_R_ABS32:
            value = r->symbol_value + addend;
            break;
        case RE_ARM_R_GLOB_DAT:
        case RE_ARM_R_JUMP_SLOT:
            value = r->symbol_value;
            break;
        default:
            if (failed_index) *failed_index = i;
            return RE_GUEST_RELOC_APPLY_E_UNSUPPORTED;
        }
        plans[i].destination = (uint8_t *)target;
        plans[i].value = value;
        plans[i].width = width;
    }

    /* Commit: bounded byte stores only; no further lookup can fail. */
    for (size_t i = 0; i < count; ++i) {
        if (plans[i].width==2u)
            write_u16le(plans[i].destination,(uint16_t)plans[i].value);
        else
            write_u32le(plans[i].destination,plans[i].value);
    }

    return RE_GUEST_RELOC_APPLY_OK;
}
