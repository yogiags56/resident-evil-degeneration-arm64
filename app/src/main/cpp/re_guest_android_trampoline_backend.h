#ifndef RE_GUEST_ANDROID_TRAMPOLINE_BACKEND_H
#define RE_GUEST_ANDROID_TRAMPOLINE_BACKEND_H
#include "re_guest_memory.h"
#include "re_guest_trampoline.h"
#ifdef __cplusplus
extern "C" {
#endif
typedef struct {
    REGUESTMEMORY *memory;
    uint32_t next_guest_base;
} REAndroidTrampolineBackend;
/* Caller owns memory and must serialize backend operations with guest dispatch. */
int re_android_trampoline_backend_init(REAndroidTrampolineBackend *backend,
    REGUESTMEMORY *memory,uint32_t first_guest_base,
    REGUESTTRAMPOLINEOPS *ops);
#ifdef __cplusplus
}
#endif
#endif
