#include "re_guest_elf32_reloc_plan.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
int main(void) {
    REGUESTELF32DYNAMIC dynamic={0};
    REGUESTELF32LINKSYMBOL symbols[4]={0};
    REGUESTELF32LINKRELOCATION input[4]={0};
    REGUESTSYMBOL providers[1]={{"foo",0x9000,RE_GUEST_STB_GLOBAL,
        RE_GUEST_STV_DEFAULT,1,NULL,NULL}};
    REGUESTRELOCATION output[4],before[4];
    size_t failed=99;
    dynamic.entry_count=1;dynamic.entries[0].tag=RE_GUEST_ELF32_DT_NULL;
    symbols[1].name[0]='x';symbols[1].name[1]=0;
    symbols[1].binding=RE_GUEST_STB_GLOBAL;symbols[1].section_index=1;
    symbols[1].value=0x1000;
    strcpy(symbols[2].name,"foo");symbols[2].binding=RE_GUEST_STB_GLOBAL;
    strcpy(symbols[3].name,"weak");symbols[3].binding=RE_GUEST_STB_WEAK;
    input[0]=(REGUESTELF32LINKRELOCATION){0x2000,0,RE_ARM_R_RELATIVE,0,0,0};
    input[1]=(REGUESTELF32LINKRELOCATION){0x2004,1,RE_ARM_R_ABS32,-4,1,0};
    input[2]=(REGUESTELF32LINKRELOCATION){0x2008,2,RE_ARM_R_GLOB_DAT,0,1,0};
    input[3]=(REGUESTELF32LINKRELOCATION){0x200c,3,RE_ARM_R_JUMP_SLOT,0,1,1};
    memset(output,0xa5,sizeof(output));
    assert(re_guest_elf32_prepare_relocations(&dynamic,symbols,4,input,4,
        providers,1,0x100000,output,4,&failed)==RE_GUEST_ELF32_RELOC_PLAN_OK);
    assert(failed==4);
    assert(output[0].target==0x102000&&output[0].type==RE_ARM_R_RELATIVE);
    assert(output[1].target==0x102004&&output[1].symbol_value==0x101000);
    assert(output[1].has_explicit_addend&&output[1].addend==(uint32_t)-4);
    assert(output[2].symbol_value==0x9000&&output[2].symbol_resolved);
    assert(output[3].symbol_value==0&&output[3].symbol_resolved);
    memcpy(before,output,sizeof(output));

    input[2].symbol_index=99;
    assert(re_guest_elf32_prepare_relocations(&dynamic,symbols,4,input,4,
        providers,1,0x100000,output,4,&failed)==RE_GUEST_ELF32_RELOC_PLAN_E_SYMBOL);
    assert(failed==2&&memcmp(output,before,sizeof(output))==0);

    /* Reserved section indices (for example SHN_COMMON) are not ordinary definitions. */
    input[1].symbol_index=1;symbols[1].section_index=0xfff2u;
    assert(re_guest_elf32_prepare_relocations(&dynamic,symbols,4,input,2,
        providers,1,0x100000,output,4,&failed)==RE_GUEST_ELF32_RELOC_PLAN_E_UNSUPPORTED);
    assert(failed==1&&memcmp(output,before,sizeof(output))==0);
    symbols[1].section_index=1;
    /* GNU IFUNC requires resolver execution and is intentionally unsupported. */
    symbols[1].type=10u;
    assert(re_guest_elf32_prepare_relocations(&dynamic,symbols,4,input,2,
        providers,1,0x100000,output,4,&failed)==RE_GUEST_ELF32_RELOC_PLAN_E_UNSUPPORTED);
    assert(failed==1&&memcmp(output,before,sizeof(output))==0);
    symbols[1].type=0u;input[1].symbol_index=1;
    /* A32 branch types pass planner with the same resolved symbol contract. */
    {
        const uint32_t a32_types[]={1u,27u,28u,29u};
        for(size_t bi=0;bi<sizeof(a32_types)/sizeof(a32_types[0]);bi++) {
            input[0]=(REGUESTELF32LINKRELOCATION){0x2000,1,a32_types[bi],0,1,0};
            assert(re_guest_elf32_prepare_relocations(&dynamic,symbols,4,input,1,
                providers,1,0x100000,output,4,&failed)==RE_GUEST_ELF32_RELOC_PLAN_OK);
            assert(failed==1&&output[0].type==a32_types[bi]);
            assert(output[0].target==0x102000&&output[0].symbol_value==0x101000);
        }
        memcpy(before,output,sizeof(output));
        /* Supported Thumb-1 branch types pass planner; other Thumb types fail closed. */
        const uint32_t thumb_types[]={102u,103u};
        for(size_t bi=0;bi<sizeof(thumb_types)/sizeof(thumb_types[0]);bi++) {
            input[0]=(REGUESTELF32LINKRELOCATION){0x2000,1,thumb_types[bi],0,1,0};
            assert(re_guest_elf32_prepare_relocations(&dynamic,symbols,4,input,1,
                providers,1,0x100000,output,4,&failed)==RE_GUEST_ELF32_RELOC_PLAN_OK);
            assert(failed==1&&output[0].type==thumb_types[bi]);
            assert(output[0].target==0x102000&&output[0].symbol_value==0x101000);
        }
        memcpy(before,output,sizeof(output));
        const uint32_t unsupported_thumb[]={10u,30u,51u,52u};
        for(size_t bi=0;bi<sizeof(unsupported_thumb)/sizeof(unsupported_thumb[0]);bi++) {
            input[0].type=unsupported_thumb[bi];
            assert(re_guest_elf32_prepare_relocations(&dynamic,symbols,4,input,1,
                providers,1,0x100000,output,4,&failed)==RE_GUEST_ELF32_RELOC_PLAN_E_CONTROL_FLOW);
            assert(failed==0&&memcmp(output,before,sizeof(output))==0);
        }
        input[0]=(REGUESTELF32LINKRELOCATION){0x2000,0,RE_ARM_R_RELATIVE,0,0,0};
    }
    input[2].symbol_index=2;dynamic.entries[0].tag=0x6ffffffeu;
    assert(re_guest_elf32_prepare_relocations(&dynamic,symbols,4,input,4,
        providers,1,0x100000,output,4,&failed)==RE_GUEST_ELF32_RELOC_PLAN_E_UNSUPPORTED);
    assert(memcmp(output,before,sizeof(output))==0);
    dynamic.entries[0].tag=RE_GUEST_ELF32_DT_NULL;

    /* ARM TLS relocation families must fail closed until a TLS module,
     * DTV, and thread-pointer ABI are explicitly implemented. */
    {
        const uint32_t tls_types[]={17u,18u,19u,104u,105u,106u,107u,108u,109u,110u,111u,129u,130u};
        for(size_t ti=0;ti<sizeof(tls_types)/sizeof(tls_types[0]);ti++) {
            input[0]=(REGUESTELF32LINKRELOCATION){0x2000,1,tls_types[ti],0,1,0};
            assert(re_guest_elf32_prepare_relocations(&dynamic,symbols,4,input,1,
                providers,1,0x100000,output,4,&failed)==
                RE_GUEST_ELF32_RELOC_PLAN_E_TLS_MODEL);
            assert(failed==0&&memcmp(output,before,sizeof(output))==0);
        }
        input[0]=(REGUESTELF32LINKRELOCATION){0x2000,1,RE_ARM_R_ABS32,0,1,0};
        symbols[1].type=6u;
        assert(re_guest_elf32_prepare_relocations(&dynamic,symbols,4,input,1,
            providers,1,0x100000,output,4,&failed)==
            RE_GUEST_ELF32_RELOC_PLAN_E_TLS_MODEL);
        assert(failed==0&&memcmp(output,before,sizeof(output))==0);
        symbols[1].type=0u;
        /* Restore the RELATIVE record used by the range/symbol tests below. */
        input[0]=(REGUESTELF32LINKRELOCATION){0x2000,1,RE_ARM_R_RELATIVE,0,0,0};
    }
    input[0].offset=0xfffffff0u;
    assert(re_guest_elf32_prepare_relocations(&dynamic,symbols,4,input,1,
        providers,1,0x100000,output,4,&failed)==RE_GUEST_ELF32_RELOC_PLAN_E_RANGE);
    assert(memcmp(output,before,sizeof(output))==0);
    input[0].offset=0x2000;input[0].symbol_index=1;
    assert(re_guest_elf32_prepare_relocations(&dynamic,symbols,4,input,1,
        providers,1,0x100000,output,4,&failed)==RE_GUEST_ELF32_RELOC_PLAN_E_SYMBOL);
    puts("Guest ELF32 relocation planning tests: PASS");return 0;
}
