#include "re_guest_elf32_pipeline.h"
#include "re_guest_elf32_startup.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
static void p16(uint8_t*p,uint16_t v){p[0]=(uint8_t)v;p[1]=(uint8_t)(v>>8);}
static void p32(uint8_t*p,uint32_t v){p[0]=(uint8_t)v;p[1]=(uint8_t)(v>>8);p[2]=(uint8_t)(v>>16);p[3]=(uint8_t)(v>>24);}
static void ph(uint8_t*p,uint32_t t,uint32_t o,uint32_t a,uint32_t fs,uint32_t ms,uint32_t f,uint32_t al){
 p32(p,t);p32(p+4,o);p32(p+8,a);p32(p+12,a);p32(p+16,fs);p32(p+20,ms);p32(p+24,f);p32(p+28,al);
}
static void dyn(uint8_t*p,uint32_t t,uint32_t v){p32(p,t);p32(p+4,v);}
static void make_module(uint8_t*b,int provider){
 memset(b,0,0x244);b[0]=0x7f;b[1]='E';b[2]='L';b[3]='F';b[4]=1;b[5]=1;b[6]=1;
 p16(b+16,RE_GUEST_ELF32_ET_DYN);p16(b+18,RE_GUEST_ELF32_EM_ARM);p32(b+20,1);
 p32(b+24,0x1000);p32(b+28,52);p16(b+40,52);p16(b+42,32);p16(b+44,provider?3:4);
 ph(b+52,RE_GUEST_ELF32_PT_LOAD,0,0x1000,0x240,0x240,RE_GUEST_ELF32_PF_R|RE_GUEST_ELF32_PF_X,0x1000);
 ph(b+84,RE_GUEST_ELF32_PT_LOAD,0x240,0x2000,4,8,RE_GUEST_ELF32_PF_R|RE_GUEST_ELF32_PF_W,4);
 ph(b+116,RE_GUEST_ELF32_PT_DYNAMIC,0x100,0x1100,provider?56:80,provider?56:80,RE_GUEST_ELF32_PF_R,4);
 if(!provider)ph(b+148,RE_GUEST_ELF32_PT_TLS,0x240,0x2000,4,8,0,4);
 dyn(b+0x100,4,0x1220);dyn(b+0x108,5,0x1180);dyn(b+0x110,10,20);
 dyn(b+0x118,6,0x11c0);dyn(b+0x120,11,16);
 if(provider){
   dyn(b+0x128,14,5);dyn(b+0x130,0,0);
 }else{
   dyn(b+0x128,17,0x1238);dyn(b+0x130,18,8);dyn(b+0x138,19,8);
   dyn(b+0x140,1,5);dyn(b+0x148,0,0);
 }
 memcpy(b+0x180,"\0foo\0libprovider.so\0",20);
 p32(b+0x1c0+16,1);b[0x1c0+16+12]=0x10;
 p16(b+0x1c0+16+14,provider?1:0);
 if(provider)p32(b+0x1c0+16+4,0x2000);
 p32(b+0x220,1);p32(b+0x224,2);p32(b+0x228,1);
 if(!provider){
   p32(b+0x238,0x2000);p32(b+0x23c,(1u<<8)|RE_ARM_R_ABS32);
   p32(b+0x240,4);
 }
}
int main(void){
 uint8_t root_elf[0x244],provider_elf[0x244];
 uint8_t root_code[0x240],root_data[8],provider_code[0x240],provider_data[8];
 REGUESTELF32LOADBUFFER root_buffers[2]={{root_code,sizeof(root_code)},{root_data,sizeof(root_data)}};
 REGUESTELF32LOADBUFFER provider_buffers[2]={{provider_code,sizeof(provider_code)},{provider_data,sizeof(provider_data)}};
 REGUESTELF32LINKSYMBOL root_symbols[4],provider_symbols[4];
 REGUESTELF32LINKRELOCATION root_decoded[4],provider_decoded[4];
 REGUESTRELOCATION root_prepared[4],provider_prepared[4];
 REGUESTELF32PIPELINEMODULE modules[2];
 REGUESTSYMBOL provider_scratch[8];
 REGUESTELF32PIPELINERESULT result;
 static REGUESTELF32PIPELINEWORKSPACE workspace;
 REGUESTMEMORY memory;REGUESTMEMBUS bus;REGUESTIMPORTTable imports;
 REGUESTELF32INITEXECSTATE exec_state={0};REGUESTELF32INITEXECRESULT exec_result;
 REGUESTELF32STARTUPRESULT startup_result;REGUESTELF32INITCALL init_calls[8];
 size_t failed_module=99,failed_index=99;int inner=0;
 make_module(root_elf,0);make_module(provider_elf,1);
 memset(modules,0,sizeof(modules));
 modules[0]=(REGUESTELF32PIPELINEMODULE){"game.so",root_elf,sizeof(root_elf),0x100000,
   root_buffers,2,root_symbols,4,root_decoded,4,root_prepared,4};
 modules[1]=(REGUESTELF32PIPELINEMODULE){"libprovider.so",provider_elf,sizeof(provider_elf),0x200000,
   provider_buffers,2,provider_symbols,4,provider_decoded,4,provider_prepared,4};
 re_guest_memory_init(&memory);
 re_guest_memory_bus_init(&bus,&memory);
 assert(re_guest_import_table_init(&imports,0x70000000)==RE_IMPORT_OK);
 /* The orchestration API propagates pipeline failure without running init. */
 assert(re_guest_elf32_load_and_run_constructors(&memory,&bus,&imports,
   modules,2,"missing.so",provider_scratch,8,&workspace,&result,
   init_calls,8,&exec_state,0x3200,0x6ffff000,16,&exec_result,
   &startup_result)==RE_GUEST_ELF32_STARTUP_E_PIPELINE);
 assert(startup_result.pipeline_status==RE_GUEST_ELF32_PIPELINE_E_METADATA);
 assert(exec_state.return_count==0&&!exec_state.active);
 assert(re_guest_memory_region_count(&memory)==0);
 assert(re_guest_elf32_load_pipeline_with_workspace(&memory,modules,2,"missing.so",
   provider_scratch,8,&workspace,&result,&failed_module,&failed_index,&inner)==
   RE_GUEST_ELF32_PIPELINE_E_METADATA);
 assert(workspace.pending.module_count==0&&workspace.loaded.module_count==0);
 assert(result.module_count==0&&re_guest_memory_region_count(&memory)==0);
 /* Fail after graph/provider collection but before mapping: relocation output
  * capacity is deliberately too small. The complete workspace must reset. */
 modules[0].prepared_relocation_capacity=0u;
 assert(re_guest_elf32_load_pipeline_with_workspace(&memory,modules,2,"game.so",
   provider_scratch,8,&workspace,&result,&failed_module,&failed_index,&inner)==
   RE_GUEST_ELF32_PIPELINE_E_RELOCATION);
 assert(workspace.pending.module_count==0&&workspace.pending.graph.order_count==0);
 assert(workspace.provider_modules[0].symbols==NULL);
 assert(workspace.desc[0].soname==NULL&&workspace.needed_names[0][0]==NULL);
 assert(workspace.loaded.module_count==0&&result.module_count==0);
 assert(re_guest_memory_region_count(&memory)==0);
 modules[0].prepared_relocation_capacity=4u;
 assert(re_guest_elf32_load_pipeline_with_workspace(&memory,modules,2,"game.so",
   provider_scratch,8,&workspace,&result,&failed_module,&failed_index,&inner)==RE_GUEST_ELF32_PIPELINE_OK);
 assert(result.module_count==2&&result.provider_count==1&&result.root_module_index==0);
 assert(result.tls_registry.count==1u);
 assert(result.metadata[0].tls_module_id==1u&&result.metadata[1].tls_module_id==0u);
 const REGUESTTLSMODULE *root_tls=re_guest_tls_find_module(&result.tls_registry,1u);
 assert(root_tls&&root_tls->alignment==4u&&root_tls->memory_size==8u&&root_tls->file_size==4u);
 assert(root_tls->template_bytes==root_elf+0x240u);
 assert(result.graph.order_count==2&&result.graph.order[0]==1&&result.graph.order[1]==0);
 assert(result.loaded.module_count==2&&re_guest_memory_region_count(&memory)==4);
 assert(root_data[0]==0x04&&root_data[1]==0x20&&root_data[2]==0x20&&root_data[3]==0x00);
 assert(!strcmp(provider_scratch[0].name,"foo")&&provider_scratch[0].value==0x202000);
 assert(failed_module==2&&inner==0);
 assert(workspace.pending.module_count==2&&workspace.loaded.module_count==2);
 assert(workspace.pending.graph.order_count==2);
 /* Reuse the same caller-owned workspace after a rejected invocation. */
 assert(re_guest_elf32_load_pipeline_with_workspace(&memory,modules,2,"missing.so",
   provider_scratch,8,&workspace,&result,&failed_module,&failed_index,&inner)==
   RE_GUEST_ELF32_PIPELINE_E_METADATA);
 assert(workspace.pending.module_count==0&&workspace.loaded.module_count==0);
 assert(workspace.pending.graph.order_count==0);
 assert(workspace.desc[0].soname==NULL&&workspace.needed_names[0][0]==NULL);
 assert(workspace.provider_modules[0].symbols==NULL);
 assert(workspace.batch[0].request==NULL&&workspace.requests[0].elf_bytes==NULL);
 assert(result.module_count==0&&re_guest_memory_region_count(&memory)==4);
 puts("Guest ELF32 unified multi-module pipeline tests: PASS");
 return 0;
}
