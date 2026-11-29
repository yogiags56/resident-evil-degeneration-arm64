#include "re_guest_relocation_apply.h"
#include "re_guest_thumb16_branch_reloc.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static uint32_t get32(const uint8_t *p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
        ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}
static void put32(uint8_t *p, uint32_t v) {
    p[0]=(uint8_t)v; p[1]=(uint8_t)(v>>8);
    p[2]=(uint8_t)(v>>16); p[3]=(uint8_t)(v>>24);
}

int main(void) {
    REGUESTMEMORY memory;
    uint8_t image[64];
    size_t failed = 999;
    REGUESTRELOCATION relocs[4];

    memset(image, 0, sizeof(image));
    re_guest_memory_init(&memory);
    assert(re_guest_memory_map(&memory, 0x1000, sizeof(image), image,
        RE_GUEST_MEM_READ | RE_GUEST_MEM_WRITE) == RE_GUEST_MEM_OK);

    put32(image + 0, 0x24);
    put32(image + 4, 0x10);
    relocs[0] = (REGUESTRELOCATION){0x1000, RE_ARM_R_RELATIVE, 0, 0,
        0x4000, 0, 0, 0}; /* REL: B + *(P) */
    relocs[1] = (REGUESTRELOCATION){0x1004, RE_ARM_R_ABS32, 3, 0x2000,
        0, 0, 0, 1}; /* REL: S + *(P) */
    relocs[2] = (REGUESTRELOCATION){0x1008, RE_ARM_R_GLOB_DAT, 4, 0x3000,
        0, 0, 1, 1};
    relocs[3] = (REGUESTRELOCATION){0x100C, RE_ARM_R_JUMP_SLOT, 5, 0x5000,
        0, 0, 1, 1};
    assert(re_guest_relocations_apply(&memory, relocs, 4, &failed)
        == RE_GUEST_RELOC_APPLY_OK);
    assert(failed == 4);
    assert(get32(image + 0) == 0x4024);
    assert(get32(image + 4) == 0x2010);
    assert(get32(image + 8) == 0x3000);
    assert(get32(image + 12) == 0x5000);

    /* A32 branch relocation is encoded transactionally; Thumb stays guarded. */
    put32(image + 28, 0xeb000000u); /* BL */
    relocs[0]=(REGUESTRELOCATION){0x101C,RE_ARM_R_CALL,1,0x1024,
        0,0,1,1};
    assert(re_guest_relocations_apply(&memory,relocs,1,&failed)
        ==RE_GUEST_RELOC_APPLY_OK);
    assert(failed==1 && get32(image+28)==0xeb000002u);

    /* Out-of-range A32 branch fails before any write. */
    put32(image+28,0xeb000000u);
    relocs[0]=(REGUESTRELOCATION){0x101C,RE_ARM_R_CALL,1,0xfffffffcu,
        0,0,1,1};
    assert(re_guest_relocations_apply(&memory,relocs,1,&failed)
        ==RE_GUEST_RELOC_APPLY_E_TARGET);
    assert(failed==0 && get32(image+28)==0xeb000000u);

    /* All Thumb instruction relocations remain fail-closed. */
    {
        const uint32_t thumb_types[]={RE_ARM_R_THM_CALL,
            RE_ARM_R_THM_JUMP24,RE_ARM_R_THM_JUMP19,RE_ARM_R_THM_JUMP6,
            RE_ARM_R_THM_JUMP11,RE_ARM_R_THM_JUMP8};
        for(size_t i=0;i<sizeof(thumb_types)/sizeof(thumb_types[0]);i++) {
            relocs[0]=(REGUESTRELOCATION){0x101C,thumb_types[i],1,0x2000,
                0,0,1,1};
            assert(re_guest_relocations_apply(&memory,relocs,1,&failed)
                ==RE_GUEST_RELOC_APPLY_E_CONTROL_FLOW);
            assert(failed==0 && get32(image+28)==0xeb000000u);
        }
    }


    /* Thumb-1 16-bit branch patching is transactional and preserves neighbors. */
    image[32]=0x00; image[33]=0xe0; /* B.n */
    image[34]=0x5a; image[35]=0xa5; /* neighboring halfword */
    relocs[0]=(REGUESTRELOCATION){0x1020,RE_ARM_R_THM_JUMP11,1,0x1030,
        0,0,1,1};
    assert(re_guest_relocations_apply(&memory,relocs,1,&failed)
        ==RE_GUEST_RELOC_APPLY_OK);
    assert(failed==1 && image[32]==0x08 && image[33]==0xe0);
    assert(image[34]==0x5a && image[35]==0xa5);

    /* Conditional Thumb branch keeps its condition field. */
    image[36]=0x00; image[37]=0xd1;
    relocs[0]=(REGUESTRELOCATION){0x1024,RE_ARM_R_THM_JUMP8,1,0x1034,
        0,0,1,1};
    assert(re_guest_relocations_apply(&memory,relocs,1,&failed)
        ==RE_GUEST_RELOC_APPLY_OK);
    assert(image[36]==0x08 && image[37]==0xd1);

    /* Out-of-range Thumb branch must not mutate its original instruction. */
    image[38]=0x00; image[39]=0xe0;
    relocs[0]=(REGUESTRELOCATION){0x1026,RE_ARM_R_THM_JUMP11,1,0x1900,
        0,0,1,1};
    assert(re_guest_relocations_apply(&memory,relocs,1,&failed)
        ==RE_GUEST_RELOC_APPLY_E_TARGET);
    assert(failed==0 && image[38]==0x00 && image[39]==0xe0);

    /* 16-bit/32-bit overlapping writes are rejected before commit. */
    put32(image+40,0xeb000000u); /* BL opcode required by R_ARM_CALL. */
    /* Do not overwrite the upper halfword: the A32 decoder validates it. */
    relocs[0]=(REGUESTRELOCATION){0x1028,RE_ARM_R_CALL,1,0x1030,
        0,0,1,1};
    /* Same starting address: guaranteed 16/32-bit write overlap. */
    relocs[1]=(REGUESTRELOCATION){0x1028,RE_ARM_R_THM_JUMP11,1,0x1030,
        0,0,1,1};
    {
        REGUESTRELOCApplyStatus overlap_status =
            re_guest_relocations_apply(&memory,relocs,2,&failed);
        fprintf(stderr,"mixed-width overlap status=%d failed=%zu\\n",
            (int)overlap_status,failed);
        assert(overlap_status==RE_GUEST_RELOC_APPLY_E_DUPLICATE);
    }
    assert(failed==1 && get32(image+40)==0xeb000000u);

    /* RELA uses its explicit addend and does not read target contents. */
    put32(image + 16, 0xDEADBEEF);
    relocs[0] = (REGUESTRELOCATION){0x1010, RE_ARM_R_ABS32, 7, 0x100,
        0, 0x20, 1, 1};
    assert(re_guest_relocations_apply(&memory, relocs, 1, &failed)
        == RE_GUEST_RELOC_APPLY_OK);
    assert(get32(image + 16) == 0x120);

    /* Invalid last relocation leaves earlier target bytes unchanged. */
    put32(image + 20, 0x11111111);
    put32(image + 24, 0x22222222);
    relocs[0] = (REGUESTRELOCATION){0x1014, RE_ARM_R_RELATIVE, 0, 0,
        0x1000, 4, 1, 0};
    relocs[1] = (REGUESTRELOCATION){0x1018, 0x7f, 0, 0,
        0, 0, 1, 0};
    assert(re_guest_relocations_apply(&memory, relocs, 2, &failed)
        == RE_GUEST_RELOC_APPLY_E_UNSUPPORTED);
    assert(failed == 1);
    assert(get32(image + 20) == 0x11111111);
    assert(get32(image + 24) == 0x22222222);

    relocs[0] = (REGUESTRELOCATION){0x1014, RE_ARM_R_RELATIVE, 1, 0,
        0, 0, 1, 0};
    assert(re_guest_relocations_apply(&memory, relocs, 1, &failed)
        == RE_GUEST_RELOC_APPLY_E_RELATIVE_SYMBOL);
    assert(get32(image + 20) == 0x11111111);

    relocs[0] = (REGUESTRELOCATION){0x1014, RE_ARM_R_GLOB_DAT, 1, 0,
        0, 0, 1, 0};
    assert(re_guest_relocations_apply(&memory, relocs, 1, &failed)
        == RE_GUEST_RELOC_APPLY_E_SYMBOL);

    relocs[0] = (REGUESTRELOCATION){0x1015, RE_ARM_R_RELATIVE, 0, 0,
        0, 0, 1, 0};
    assert(re_guest_relocations_apply(&memory, relocs, 1, &failed)
        == RE_GUEST_RELOC_APPLY_E_ALIGNMENT);

    relocs[0] = (REGUESTRELOCATION){0x1014, RE_ARM_R_RELATIVE, 0, 0,
        0, 0, 1, 0};
    /* A 16-bit Thumb write at +2 overlaps the preceding 32-bit word. */
    relocs[1] = (REGUESTRELOCATION){0x1016, RE_ARM_R_THM_JUMP11, 1, 0x1020,
        0, 0, 1, 1};
    assert(re_guest_relocations_apply(&memory, relocs, 2, &failed)
        == RE_GUEST_RELOC_APPLY_E_DUPLICATE);
    assert(failed == 1);

    assert(re_guest_relocations_apply(&memory, NULL, 0, &failed)
        == RE_GUEST_RELOC_APPLY_OK);
    assert(failed == 0);
    puts("Guest relocation application tests: PASS");
    return 0;
}
