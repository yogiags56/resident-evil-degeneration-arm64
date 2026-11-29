#include "re_guest_thumb16_branch_reloc.h"

#include <limits.h>

#define RE_ARM_R_THM_JUMP11 102u
#define RE_ARM_R_THM_JUMP8 103u

static int32_t sign_extend(uint32_t value, unsigned bits) {
    uint32_t sign = 1u << (bits - 1u);
    uint32_t mask = (1u << bits) - 1u;
    value &= mask;
    return (value & sign) ? (int32_t)value - (int32_t)(1u << bits)
                          : (int32_t)value;
}

REGUESTTHUMB16BRANCHRELOCStatus re_guest_thumb16_branch_reloc_encode(
    uint32_t type, uint16_t instruction, uint32_t place,
    uint32_t symbol_value, int32_t explicit_addend,
    uint8_t has_explicit_addend, uint16_t *encoded_instruction) {
    int64_t addend, displacement;
    uint32_t immediate;

    if (!encoded_instruction || has_explicit_addend > 1u)
        return RE_GUEST_THUMB16_BRANCH_RELOC_E_ARGUMENT;
    if (type != RE_ARM_R_THM_JUMP11 && type != RE_ARM_R_THM_JUMP8)
        return RE_GUEST_THUMB16_BRANCH_RELOC_E_TYPE;
    if ((place & 1u) != 0u || (symbol_value & 1u) != 0u)
        return RE_GUEST_THUMB16_BRANCH_RELOC_E_ALIGNMENT;

    if (type == RE_ARM_R_THM_JUMP11) {
        if ((instruction & 0xf800u) != 0xe000u)
            return RE_GUEST_THUMB16_BRANCH_RELOC_E_OPCODE;
        immediate = instruction & 0x07ffu;
        addend = has_explicit_addend ? (int64_t)explicit_addend
                                    : (int64_t)sign_extend(immediate, 11u) * 2;
    } else {
        uint32_t condition;
        if ((instruction & 0xf000u) != 0xd000u)
            return RE_GUEST_THUMB16_BRANCH_RELOC_E_OPCODE;
        condition = (instruction >> 8) & 0x0fu;
        if (condition >= 0x0eu)
            return RE_GUEST_THUMB16_BRANCH_RELOC_E_OPCODE;
        immediate = instruction & 0x00ffu;
        addend = has_explicit_addend ? (int64_t)explicit_addend
                                    : (int64_t)sign_extend(immediate, 8u) * 2;
    }

    displacement = (int64_t)(uint64_t)symbol_value + addend -
                   (int64_t)(uint64_t)place;
    if ((displacement & 1) != 0)
        return RE_GUEST_THUMB16_BRANCH_RELOC_E_ALIGNMENT;

    if (type == RE_ARM_R_THM_JUMP11) {
        if (displacement < -2048 || displacement > 2046)
            return RE_GUEST_THUMB16_BRANCH_RELOC_E_RANGE;
        *encoded_instruction = (uint16_t)((instruction & 0xf800u) |
            (((uint32_t)(displacement >> 1)) & 0x07ffu));
    } else {
        if (displacement < -256 || displacement > 254)
            return RE_GUEST_THUMB16_BRANCH_RELOC_E_RANGE;
        *encoded_instruction = (uint16_t)((instruction & 0xff00u) |
            (((uint32_t)(displacement >> 1)) & 0x00ffu));
    }
    return RE_GUEST_THUMB16_BRANCH_RELOC_OK;
}
