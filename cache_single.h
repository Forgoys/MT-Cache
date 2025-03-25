#include "hthread_device.h"

#define CACHEs_ENV()
#define CACHEs_INIT(__name, __type, __Ea, __sets, __lines)                                                             \
    size_t de_cline_shift_##__name = __lines;                                                                          \
    size_t de_cline_mask_##__name = (1UL << __lines) - 1;                                                              \
    size_t de_cline_num_##__name = (1UL << __lines);                                                                   \
    char *de_sm_buffer_##__name = scalar_malloc(de_cline_num_##__name);                                                \
    size_t de_memTag_##__name = 0; /* 当前缓存块的标签 */                                                              \
    char de_dirty_##__name = 0;                                                                                        \
    typedef __type de_type_##__name;                                                                                   \
    size_t de_tmp_addr_##__name = 0;

#define CACHEs_SEC_W_RD_K(__name, __addr, __value)                                                                     \
    do {                                                                                                               \
        size_t de_mem_addr = (size_t)(__addr);                                                                         \
        size_t req_tag = de_mem_addr >> de_cline_shift_##__name;                                                       \
        if (req_tag != de_memTag_##__name) {                                                                           \
            if (de_dirty_##__name) {                                                                                   \
                scalar_store(de_sm_buffer_##__name, (void *)(de_memTag_##__name << de_cline_shift_##__name),           \
                             de_cline_num_##__name);                                                                   \
            }                                                                                                          \
            scalar_load((void *)(req_tag << de_cline_shift_##__name), de_sm_buffer_##__name, de_cline_num_##__name);   \
            de_memTag_##__name = req_tag;                                                                              \
            de_dirty_##__name = 0;                                                                                     \
        }                                                                                                              \
        size_t de_sm_off = de_mem_addr & de_cline_mask_##__name;                                                       \
        de_tmp_addr_##__name = (size_t)(de_sm_buffer_##__name + de_sm_off);                                            \
    } while (0)

#define CACHEs_RD(__name, __addr, __value)                                                                             \
    do {                                                                                                               \
        CACHEs_SEC_W_RD_K(__name, __addr, __value);                                                                    \
        (__value) = *(de_type_##__name *)(de_tmp_addr_##__name);                                                       \
    } while (0)

#define CACHEs_WT(__name, __addr, __value)                                                                             \
    do {                                                                                                               \
        CACHEs_SEC_W_RD_K(__name, __addr, __value);                                                                    \
        de_dirty_##__name = 1;                                                                                         \
        *(de_type_##__name *)(de_tmp_addr_##__name) = (__value);                                                       \
    } while (0)

#define CACHEs_FLUSH(__name)                                                                                           \
    do {                                                                                                               \
        if (de_dirty_##__name == 1) {                                                                                  \
            scalar_store((void *)de_sm_buffer_##__name, (void *)(de_memTag_##__name << de_cline_shift_##__name),       \
                         de_cline_num_##__name);                                                                       \
        }                                                                                                              \
        scalar_free(de_sm_buffer_##__name);                                                                            \
    } while (0)

#define CACHEs_INVALID(__name)                                                                                         \
    do {                                                                                                               \
        scalar_free(de_sm_buffer_##__name);                                                                            \
    } while (0)
    