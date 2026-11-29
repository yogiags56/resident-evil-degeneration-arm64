#include "re_guest_elf32_pipeline.h"
#include "re_guest_elf32_batch_loader.h"
#include "re_guest_elf32_module_graph.h"
#include "re_guest_elf32_provider_catalog.h"
#include "re_guest_module_session.h"
#include "re_guest_module_session_load.h"
#include <assert.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdint.h>

static size_t add_size(size_t a,size_t b) {
    assert(a<=SIZE_MAX-b);
    return a+b;
}

int main(void) {
    /* Explicit automatic-storage inventory from pipeline.c. This is a
     * conservative lower bound: it excludes compiler spills and callees. */
    const size_t pipeline_frame_floor =
        sizeof(REGUESTELF32PIPELINERESULT) +
        sizeof(REGUESTELF32MODULEDESC) * RE_GUEST_ELF32_MAX_MODULES +
        sizeof(const char *) * RE_GUEST_ELF32_MAX_MODULES *
            RE_GUEST_ELF32_MAX_MODULE_NEEDED +
        sizeof(REGUESTELF32PROVIDERMODULE) * RE_GUEST_ELF32_MAX_MODULES +
        sizeof(REGUESTELF32BATCHITEM) * RE_GUEST_ELF32_MAX_MODULES +
        sizeof(REGUESTELF32LOADREQUEST) * RE_GUEST_ELF32_MAX_MODULES +
        sizeof(REGUESTELF32BATCHRESULT);

    /* session_load.c keeps a complete result while calling the pipeline.
     * Add the known batch-loader snapshot and preflight range scratch to
     * show why this path must not be entered on a small JNI stack. */
    const size_t nested_frame_floor = add_size(
        sizeof(REGUESTELF32PIPELINERESULT),
        add_size(pipeline_frame_floor,
            add_size(sizeof(REGUESTMEMORY),
                sizeof(uint32_t) * 2u * RE_GUEST_MEMORY_MAX_REGIONS)));

    printf("Guest ELF32 workspace size report (host ABI)\n");
    printf("pointer_bytes=%zu size_t_bytes=%zu\n",sizeof(void *),sizeof(size_t));
    printf("pipeline_module=%zu\n",sizeof(REGUESTELF32PIPELINEMODULE));
    printf("pipeline_result=%zu\n",sizeof(REGUESTELF32PIPELINERESULT));
    printf("pipeline_workspace=%zu\\n",sizeof(REGUESTELF32PIPELINEWORKSPACE));
    printf("batch_result=%zu\n",sizeof(REGUESTELF32BATCHRESULT));
    printf("module_graph=%zu\n",sizeof(REGUESTELF32MODULEGRAPH));
    printf("module_session=%zu\n",sizeof(REGUESTMODULESESSION));
    printf("module_manifest=%zu\n",sizeof(REGUESTMODULEMANIFEST));
    printf("module_preflight=%zu\n",sizeof(REGUESTMODULEPREFLIGHT));
    printf("pipeline_frame_floor=%zu\n",pipeline_frame_floor);
    printf("session_load_nested_frame_floor=%zu\n",nested_frame_floor);
    puts("NOTE: frame floors exclude callees, compiler spills, sanitizer redzones and platform ABI overhead.");
    return 0;
}
