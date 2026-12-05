#include "re_guest_module_session_load.h"
#include <string.h>
#include <stdlib.h>

REGUESTMODULESESSIONLOADSTATUS re_guest_module_session_load_with_workspace(
 REGUESTMODULESESSION *session,REGUESTMEMORY *memory,
 const REGUESTELF32PIPELINEMODULE *modules,size_t module_count,
 const char *root_name,REGUESTSYMBOL *provider_scratch,
 size_t provider_capacity,REGUESTELF32PIPELINEWORKSPACE *workspace,
 REGUESTELF32PIPELINERESULT *result,size_t *failed_module,
 size_t *failed_index,int *inner_status) {
 size_t root=session?session->manifest.root_module_index:0u;
 if(failed_module)*failed_module=0u;
 if(failed_index)*failed_index=0u;
 if(inner_status)*inner_status=0;
 if(!session||!memory||!modules||!root_name||!workspace||!result||
    (!provider_scratch&&provider_capacity))
  return RE_GUEST_SESSION_LOAD_E_ARGUMENT;
 if(session->state!=RE_GUEST_SESSION_READY)
  return RE_GUEST_SESSION_LOAD_E_NOT_READY;
 if(module_count!=session->manifest.module_count||
    root>=module_count||strcmp(root_name,session->manifest.modules[root].soname)!=0)
  return RE_GUEST_SESSION_LOAD_E_INVENTORY;
 for(size_t i=0;i<module_count;i++) {
  const REGUESTMODULEMANIFESTENTRY *entry=&session->manifest.modules[i];
  const REGUESTMATERIALIZEDMODULE *asset=&session->materialized.modules[i];
  if(!modules[i].module_name||strcmp(modules[i].module_name,entry->soname)!=0||
     modules[i].elf_bytes!=asset->bytes||modules[i].elf_size!=asset->size)
   return RE_GUEST_SESSION_LOAD_E_INVENTORY;
 }
 REGUESTELF32PIPELINEStatus status=re_guest_elf32_load_pipeline_with_workspace(
  memory,modules,module_count,root_name,provider_scratch,provider_capacity,
  workspace,result,failed_module,failed_index,inner_status);
 if(status!=RE_GUEST_ELF32_PIPELINE_OK)
  return RE_GUEST_SESSION_LOAD_E_PIPELINE;
 session->state=RE_GUEST_SESSION_LOADED;
 return RE_GUEST_SESSION_LOAD_OK;
}

/* Compatibility entry point: allocate temporary workspace for legacy callers.
 * Callers with repeated loads should use the workspace-taking API above. */
REGUESTMODULESESSIONLOADSTATUS re_guest_module_session_load(
 REGUESTMODULESESSION *session,REGUESTMEMORY *memory,
 const REGUESTELF32PIPELINEMODULE *modules,size_t module_count,
 const char *root_name,REGUESTSYMBOL *provider_scratch,
 size_t provider_capacity,REGUESTELF32PIPELINERESULT *result,
 size_t *failed_module,size_t *failed_index,int *inner_status) {
 REGUESTELF32PIPELINEWORKSPACE *workspace;
 REGUESTMODULESESSIONLOADSTATUS status;
 if(!session||!memory||!modules||!root_name||!result||
    (!provider_scratch&&provider_capacity)) {
  if(failed_module)*failed_module=0u;
  if(failed_index)*failed_index=0u;
  if(inner_status)*inner_status=0;
  return RE_GUEST_SESSION_LOAD_E_ARGUMENT;
 }
 workspace=(REGUESTELF32PIPELINEWORKSPACE *)calloc(1u,sizeof(*workspace));
 if(!workspace)return RE_GUEST_SESSION_LOAD_E_PIPELINE;
 status=re_guest_module_session_load_with_workspace(session,memory,modules,
  module_count,root_name,provider_scratch,provider_capacity,workspace,result,
  failed_module,failed_index,inner_status);
 free(workspace);
 return status;
}
