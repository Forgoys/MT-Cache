#include "hthread_device.h"
#include <limits.h>

#define CACHEd_INIT(__name, __type, __Ea, __sets, __lines)                                                             \
    typedef __type de_type_##__name;                                                                                   \
    int de_csets_##__name = __sets;                                                                                    \
    int de_cline_##__name = __lines;                                                                                   \
    int de_csets_num_##__name = 1 << de_csets_##__name;                                                                \
    int de_cline_num_##__name = 1 << de_cline_##__name;                                                                \
    char *de_buffer_##__name = scalar_malloc(de_csets_num_##__name * de_cline_num_##__name);                           \
    size_t de_tag_##__name[de_csets_num_##__name];                                                                     \
    char de_dirty_##__name[de_csets_num_##__name];                                                                     \
    size_t de_offsetMask_##__name = de_cline_num_##__name - 1;                                                         \
    size_t de_indexMask_##__name = de_csets_num_##__name - 1;                                                          \
    size_t de_alignMask_##__name = ~de_offsetMask_##__name;                                                            \
    for (int i = 0; i < de_csets_num_##__name; i++) {                                                                  \
        de_tag_##__name[i] = ULONG_MAX;                                                                                \
        de_dirty_##__name[i] = 0;                                                                                      \
    }

#define CACHEd_RD(__name, __addr, __value)                                                                             \
    do {                                                                                                               \
        size_t point_p = (size_t)((de_type_##__name *)(__addr));                                                       \
        size_t offset = point_p & de_offsetMask_##__name;                                                              \
        size_t index = (point_p >> de_cline_##__name) & de_indexMask_##__name;                                         \
        size_t tag = point_p >> (de_cline_##__name + de_csets_##__name);                                               \
        size_t align = point_p & de_alignMask_##__name;                                                                \
        char *line_addr_buffer = de_buffer_##__name + index * de_cline_num_##__name;                                   \
        if (de_tag_##__name[index] != tag) {                                                                           \
            if (de_dirty_##__name[index] == 1) {                                                                       \
                size_t Ea = (de_tag_##__name[index] << (de_cline_##__name + de_csets_##__name)) +                      \
                            (index << de_cline_##__name);                                                              \
                scalar_store((void *)line_addr_buffer, (void *)Ea, de_cline_num_##__name);                             \
            }                                                                                                          \
            scalar_load((void *)align, (void *)line_addr_buffer, de_cline_num_##__name);                               \
            de_tag_##__name[index] = tag;                                                                              \
            de_dirty_##__name[index] = 0;                                                                              \
        }                                                                                                              \
        __value = *((de_type_##__name *)(line_addr_buffer + offset));                                                  \
    } while (0)

#define CACHEd_WT(__name, __addr, __value)                                                                             \
    do {                                                                                                               \
        size_t point_p = (size_t)((de_type_##__name *)(__addr));                                                       \
        size_t offset = point_p & de_offsetMask_##__name;                                                              \
        size_t index = (point_p >> de_cline_##__name) & de_indexMask_##__name;                                         \
        size_t tag = point_p >> (de_cline_##__name + de_csets_##__name);                                               \
        size_t align = point_p & de_alignMask_##__name;                                                                \
        char *line_addr_buffer = de_buffer_##__name + index * de_cline_num_##__name;                                   \
        if (de_tag_##__name[index] != tag) {                                                                           \
            if (de_dirty_##__name[index] == 1) {                                                                       \
                size_t Ea = (de_tag_##__name[index] << (de_cline_##__name + de_csets_##__name)) +                      \
                            (index << de_cline_##__name);                                                              \
                scalar_store((void *)line_addr_buffer, (void *)Ea, de_cline_num_##__name);                             \
            }                                                                                                          \
            scalar_load((void *)align, (void *)line_addr_buffer, de_cline_num_##__name);                               \
            de_tag_##__name[index] = tag;                                                                              \
        }                                                                                                              \
        *((de_type_##__name *)(line_addr_buffer + offset)) = __value;                                                  \
        de_dirty_##__name[index] = 1;                                                                                  \
    } while (0)

#define CACHEd_FLUSH(__name)                                                                                           \
    do {                                                                                                               \
        for (int i = 0; i < de_csets_num_##__name; i++) {                                                              \
            if (de_tag_##__name[i] != ULONG_MAX && de_dirty_##__name[i] == 1) {                                        \
                size_t Ea =                                                                                            \
                    (de_tag_##__name[i] << (de_cline_##__name + de_csets_##__name)) + (i << de_cline_##__name);        \
                size_t addr_buffer = (size_t)(de_buffer_##__name + i * de_cline_num_##__name);                         \
                scalar_store((void *)addr_buffer, (void *)Ea, de_cline_num_##__name);                                  \
            }                                                                                                          \
        }                                                                                                              \
        scalar_free(de_buffer_##__name);                                                                               \
    } while (0)

#define CACHEd_INVALID(__name)                                                                                         \
    do {                                                                                                               \
        scalar_free(de_buffer_##__name);                                                                               \
    } while (0)
