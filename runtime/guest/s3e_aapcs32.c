#include "s3e_aapcs32.h"
#include <string.h>

static uint32_t load_le32(const uint8_t *p) {
    return (uint32_t)p[0] |
           ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) |
           ((uint32_t)p[3] << 24);
}

S3EAAPCS32Status s3e_aapcs32_arg_word(const S3EAAPCS32Frame *f,
                                      uint32_t i, uint32_t *out) {
    size_t offset;
    if (!f || !out) return S3E_AAPCS32_E_ARGUMENT;
    if (i < 4u) {
        *out = f->r[i];
        return S3E_AAPCS32_OK;
    }
    offset = (size_t)(i - 4u) * 4u;
    if (!f->stack_words || offset > f->stack_bytes ||
        f->stack_bytes - offset < 4u)
        return S3E_AAPCS32_E_STACK;
    *out = load_le32(f->stack_words + offset);
    return S3E_AAPCS32_OK;
}

S3EAAPCS32Status s3e_aapcs32_arg_u64_even(const S3EAAPCS32Frame *f,
                                         uint32_t i, uint64_t *out) {
    uint32_t lo, hi;
    S3EAAPCS32Status s;
    if (!out) return S3E_AAPCS32_E_ARGUMENT;
    if ((i & 1u) != 0u) return S3E_AAPCS32_E_ALIGNMENT;
    s = s3e_aapcs32_arg_word(f, i, &lo);
    if (s != S3E_AAPCS32_OK) return s;
    s = s3e_aapcs32_arg_word(f, i + 1u, &hi);
    if (s != S3E_AAPCS32_OK) return s;
    *out = ((uint64_t)hi << 32) | lo;
    return S3E_AAPCS32_OK;
}

S3EAAPCS32Status s3e_aapcs32_cursor_init(S3EAAPCS32Cursor *cursor,
                                         const S3EAAPCS32Frame *frame) {
    if (!cursor || !frame) return S3E_AAPCS32_E_ARGUMENT;
    cursor->frame = frame;
    cursor->next_word = 0u;
    return S3E_AAPCS32_OK;
}
S3EAAPCS32Status s3e_aapcs32_cursor_u32(S3EAAPCS32Cursor *cursor,
                                        uint32_t *out) {
    S3EAAPCS32Status status;
    if (!cursor || !cursor->frame || !out) return S3E_AAPCS32_E_ARGUMENT;
    status = s3e_aapcs32_arg_word(cursor->frame, cursor->next_word, out);
    if (status != S3E_AAPCS32_OK) return status;
    if (cursor->next_word == UINT32_MAX) return S3E_AAPCS32_E_STACK;
    cursor->next_word++;
    return S3E_AAPCS32_OK;
}
S3EAAPCS32Status s3e_aapcs32_cursor_u64(S3EAAPCS32Cursor *cursor,
                                        uint64_t *out) {
    S3EAAPCS32Status status;
    uint32_t aligned;
    if (!cursor || !cursor->frame || !out) return S3E_AAPCS32_E_ARGUMENT;
    if (cursor->next_word == UINT32_MAX) return S3E_AAPCS32_E_STACK;
    aligned = (cursor->next_word + 1u) & ~1u;
    status = s3e_aapcs32_arg_u64_even(cursor->frame, aligned, out);
    if (status != S3E_AAPCS32_OK) return status;
    if (aligned > UINT32_MAX - 2u) return S3E_AAPCS32_E_STACK;
    cursor->next_word = aligned + 2u;
    return S3E_AAPCS32_OK;
}

static int valid_buffer_alignment(uint32_t alignment) {
    return alignment==1u||alignment==2u||alignment==4u||alignment==8u;
}
S3EAAPCS32Status s3e_aapcs32_cursor_copy_in(
    S3EAAPCS32Cursor *cursor,const REGUESTMEMBUS *bus,
    void *destination,size_t length,uint32_t alignment) {
    uint32_t saved,address;
    void *host=NULL;
    REGUESTMEMStatus ms;
    if(!cursor||!cursor->frame||!bus||!bus->memory||
       !destination||!length||!valid_buffer_alignment(alignment))
        return S3E_AAPCS32_E_ARGUMENT;
    saved=cursor->next_word;
    if(s3e_aapcs32_cursor_u32(cursor,&address)!=S3E_AAPCS32_OK)
        return S3E_AAPCS32_E_STACK;
    if(!address||(address&(alignment-1u))) {
        cursor->next_word=saved;
        return S3E_AAPCS32_E_ALIGNMENT;
    }
    ms=re_guest_memory_resolve(bus->memory,address,length,
        RE_GUEST_MEM_READ,&host);
    if(ms!=RE_GUEST_MEM_OK) {
        cursor->next_word=saved;
        return S3E_AAPCS32_E_MEMORY;
    }
    memcpy(destination,host,length);
    return S3E_AAPCS32_OK;
}
S3EAAPCS32Status s3e_aapcs32_cursor_copy_out(
    S3EAAPCS32Cursor *cursor,REGUESTMEMBUS *bus,
    const void *source,size_t length,uint32_t alignment) {
    uint32_t saved,address;
    void *host=NULL;
    REGUESTMEMStatus ms;
    if(!cursor||!cursor->frame||!bus||!bus->memory||
       !source||!length||!valid_buffer_alignment(alignment))
        return S3E_AAPCS32_E_ARGUMENT;
    saved=cursor->next_word;
    if(s3e_aapcs32_cursor_u32(cursor,&address)!=S3E_AAPCS32_OK)
        return S3E_AAPCS32_E_STACK;
    if(!address||(address&(alignment-1u))) {
        cursor->next_word=saved;
        return S3E_AAPCS32_E_ALIGNMENT;
    }
    ms=re_guest_memory_resolve(bus->memory,address,length,
        RE_GUEST_MEM_WRITE,&host);
    if(ms!=RE_GUEST_MEM_OK) {
        cursor->next_word=saved;
        return S3E_AAPCS32_E_MEMORY;
    }
    memcpy(host,source,length);
    return S3E_AAPCS32_OK;
}
