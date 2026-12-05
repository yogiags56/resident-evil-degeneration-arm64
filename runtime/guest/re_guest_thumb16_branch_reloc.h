#ifndef RE_GUEST_THUMB16_BRANCH_RELOC_H
#define RE_GUEST_THUMB16_BRANCH_RELOC_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    RE_GUEST_THUMB16_BRANCH_RELOC_OK = 0,
    RE_GUEST_THUMB16_BRANCH_RELOC_E_ARGUMENT = -720,
    RE_GUEST_THUMB16_BRANCH_RELOC_E_TYPE = -721,
    RE_GUEST_THUMB16_BRANCH_RELOC_E_OPCODE = -722,
    RE_GUEST_THUMB16_BRANCH_RELOC_E_ALIGNMENT = -723,
    RE_GUEST_THUMB16_BRANCH_RELOC_E_RANGE = -724
} REGUESTTHUMB16BRANCHRELOCStatus;

/* Encode AAELF32 R_ARM_THM_JUMP11 (102) and R_ARM_THM_JUMP8 (103).
 * place is the 16-bit instruction address; symbol_value is the Thumb
 * instruction address with bit 0 clear. REL addends are decoded from the
 * instruction immediate; RELA addends are signed byte displacements.
 * This helper only encodes Thumb-1 B/B<cond>; it creates no veneers.
 */
REGUESTTHUMB16BRANCHRELOCStatus re_guest_thumb16_branch_reloc_encode(
    uint32_t relocation_type, uint16_t instruction, uint32_t place,
    uint32_t symbol_value, int32_t explicit_addend,
    uint8_t has_explicit_addend, uint16_t *encoded_instruction);

#ifdef __cplusplus
}
#endif
#endif
