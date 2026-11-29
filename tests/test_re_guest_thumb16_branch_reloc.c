#include "re_guest_thumb16_branch_reloc.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>

int main(void) {
    uint16_t out = 0xbeefu;

    /* JUMP11: P=0x1000, S=0x1100 => +0x100 => imm11=0x80. */
    assert(re_guest_thumb16_branch_reloc_encode(102u,0xe000u,0x1000u,
        0x1100u,0,1,&out)==RE_GUEST_THUMB16_BRANCH_RELOC_OK);
    assert(out==0xe080u);

    /* JUMP11 REL: preserve decoded signed immediate addend. */
    assert(re_guest_thumb16_branch_reloc_encode(102u,0xe7ffu,0x1000u,
        0x1000u,0,0,&out)==RE_GUEST_THUMB16_BRANCH_RELOC_OK);
    assert(out==0xe7ffu);

    /* JUMP8 conditional branch: preserve condition field. */
    assert(re_guest_thumb16_branch_reloc_encode(103u,0xd100u,0x1000u,
        0x1010u,0,1,&out)==RE_GUEST_THUMB16_BRANCH_RELOC_OK);
    assert(out==0xd108u);

    /* Negative and inclusive range boundaries. */
    assert(re_guest_thumb16_branch_reloc_encode(102u,0xe000u,0x1800u,
        0x1000u,0,1,&out)==RE_GUEST_THUMB16_BRANCH_RELOC_OK);
    assert(out==0xe400u);
    assert(re_guest_thumb16_branch_reloc_encode(103u,0xd000u,0x1100u,
        0x1000u,0,1,&out)==RE_GUEST_THUMB16_BRANCH_RELOC_OK);
    assert(out==0xd080u);

    out=0xbeefu;
    assert(re_guest_thumb16_branch_reloc_encode(102u,0xe000u,0x1000u,
        0x1800u,0,1,&out)==RE_GUEST_THUMB16_BRANCH_RELOC_E_RANGE);
    assert(out==0xbeefu);
    assert(re_guest_thumb16_branch_reloc_encode(103u,0xd000u,0x1000u,
        0x1100u,0,1,&out)==RE_GUEST_THUMB16_BRANCH_RELOC_E_RANGE);
    assert(re_guest_thumb16_branch_reloc_encode(103u,0xde00u,0x1000u,
        0x1000u,0,1,&out)==RE_GUEST_THUMB16_BRANCH_RELOC_E_OPCODE);
    assert(re_guest_thumb16_branch_reloc_encode(103u,0xdf00u,0x1000u,
        0x1000u,0,1,&out)==RE_GUEST_THUMB16_BRANCH_RELOC_E_OPCODE);
    assert(re_guest_thumb16_branch_reloc_encode(102u,0xd000u,0x1000u,
        0x1000u,0,1,&out)==RE_GUEST_THUMB16_BRANCH_RELOC_E_OPCODE);
    assert(re_guest_thumb16_branch_reloc_encode(102u,0xe000u,0x1001u,
        0x1000u,0,1,&out)==RE_GUEST_THUMB16_BRANCH_RELOC_E_ALIGNMENT);
    assert(re_guest_thumb16_branch_reloc_encode(30u,0xe000u,0x1000u,
        0x1000u,0,1,&out)==RE_GUEST_THUMB16_BRANCH_RELOC_E_TYPE);
    assert(re_guest_thumb16_branch_reloc_encode(102u,0xe000u,0x1000u,
        0x1000u,0,2,&out)==RE_GUEST_THUMB16_BRANCH_RELOC_E_ARGUMENT);

    puts("Thumb-1 16-bit branch relocation tests: PASS");
    return 0;
}
