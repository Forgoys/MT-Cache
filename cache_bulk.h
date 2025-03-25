#include "hthread_device.h"

// 辅助宏：用于内存对齐计算
#define ALIGN_UP_64BIT(addr) ((((addr) + 7) >> 3) << 3)
#define ALIGN_DOWN_64BIT(addr) ((addr) >> 3 << 3)
#define IS_64BIT_ALIGNED(addr) (!((addr) & 7))

// 修改后的批量读取宏，保证64位对齐
#define CACHEb_RD_K(__name, __Ea, __size, __type)                                                                      \
    size_t _interface_original_##__name = (size_t)__name;                                                              \
    size_t _interface_Ea_aligned_##__name = (__Ea) & ~7ULL;                                                            \
    size_t _interface_Ea_offset_##__name = (__Ea) & 7ULL;                                                              \
    size_t _interface_total_size_##__name = ((__size + _interface_Ea_offset_##__name + 7) & ~7ULL);                    \
    void *_interface_raw_buffer_##__name = scalar_malloc(_interface_total_size_##__name + 8);                          \
    __type *_interface_buffer_##__name = (__type *)(((size_t)_interface_raw_buffer_##__name + 7) & ~7ULL);             \
    scalar_load((void *)_interface_Ea_aligned_##__name, _interface_buffer_##__name, _interface_total_size_##__name);   \
    __name = (__type *)(((char *)_interface_buffer_##__name) + _interface_Ea_offset_##__name);

// 修改后的批量写回宏，保证64位对齐
#define CACHEb_WR_K(__name)                                                                                            \
    scalar_store(_interface_buffer_##__name, (void *)_interface_Ea_aligned_##__name, _interface_total_size_##__name);

// 初始化缓存，确保大小是8的倍数（修正元素数量到字节数的转换）
#define CACHEb_INIT(__name, __type, __Ea, __sets, __lines)                                                             \
    size_t de_size_##__name = ALIGN_UP_64BIT((__lines));                                                               \
    typedef __type de_type_##__name;                                                                                   \
    CACHEb_RD_K(__name, (size_t)(__Ea), de_size_##__name, de_type_##__name);

// 读取缓存中的值
#define CACHEb_RD(__name, __addr, __value)                                                                             \
    do {                                                                                                               \
        __value = *(de_type_##__name *)(__addr);                                                                       \
    } while (0)

// 写入值到缓存
#define CACHEb_WT(__name, __addr, __value)                                                                             \
    do {                                                                                                               \
        *(de_type_##__name *)(__addr) = __value;                                                                       \
    } while (0)

// 刷新缓存并释放资源
#define CACHEb_FLUSH(__name)                                                                                           \
    do {                                                                                                               \
        CACHEb_WR_K(__name);                                                                                           \
        __name = (de_type_##__name *)_interface_original_##__name;                                                     \
        scalar_free(_interface_raw_buffer_##__name);                                                                   \
    } while (0)

// 无效化缓存并释放资源
#define CACHEb_INVALID(__name)                                                                                         \
    do {                                                                                                               \
        __name = (de_type_##__name *)_interface_original_##__name;                                                     \
        scalar_free(_interface_raw_buffer_##__name);                                                                   \
    } while (0)
