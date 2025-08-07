#include "bitmap.h"
#include "stdint.h"
#include "stddef.h"
#include "string.h"
#include "debug.h"

void bitmap_init(struct bitmap_t *bm, uint8_t *buf, size_t bit_cnt) {
    bm->bits = buf;
    bm->bit_cnt = bit_cnt;
    size_t byte_cnt = (bit_cnt + 7) / 8;
    memset(bm->bits, 0, byte_cnt);
}

// 设置位图中指定索引的位值
// 如果 idx >= bit_cnt，则不做任何操作
// 如果 value 为 1，则设置该位为 1；如果 value 为 0，则设置该位为 0
// 注意：位图索引从 0 开始
// 例如：索引 0 对应第一个位，索引 1 对应第二个位
// 如果 idx >= bit_cnt，则不做任何操作
// 例如：如果 bit_cnt = 8，则索引 0-7 有效
// 索引 8 超出范围，不做任何操作
// 例如：如果 bits = {0b00000001, 0b00000010}，则
// bitmap_set(bm, 0, 1) 将 bits 设置为 {0b00000001, 0b00000010}
// bitmap_set(bm, 1, 0) 将 bits 设置为 {0b00000000, 0b00000010}
// bitmap_set(bm, 8, 1) 不做任何操作，因为索引 8 超出范围
void bitmap_set(const struct bitmap_t *bm, size_t index, int value) {
    ASSERT(value == 0 || value == 1);
    if (index >= bm->bit_cnt) return;
    size_t byte_idx = index / 8;
    size_t bit_off = index % 8;
    if (value)
        bm->bits[byte_idx] |= (1 << bit_off);
    else
        bm->bits[byte_idx] &= ~(1 << bit_off);
}

// 获取位图中指定索引的位值
// 返回 1 或 0，如果索引超出范围则返回 0
// 注意：位图索引从 0 开始
// 例如：索引 0 对应第一个位，索引 1 对应第二个位
// 如果 idx >= bit_cnt，则返回 0
// 例如：如果 bit_cnt = 8，则索引 0-7 有效
// 索引 8 超出范围，返回 0
// 例如：如果 bits = {0b00000001, 0b00000010}，则
// bitmap_get(bm, 0) 返回 1
// bitmap_get(bm, 1) 返回 0
// bitmap_get(bm, 8) 返回 0

int bitmap_get(const struct bitmap_t *bm, size_t index) {
    if (index >= bm->bit_cnt) return 0;
    size_t byte_idx = index / 8;
    size_t bit_off = index % 8;
    return (bm->bits[byte_idx] >> bit_off) & 1;
}

// 扫描位图，返回第一个连续的 cnt 位为 0 的起始索引
// 如果没有找到，返回 -1
ssize_t bitmap_scan(const struct bitmap_t *bm, size_t count) {
    size_t free_cnt = 0;
    for (size_t i = 0; i < bm->bit_cnt; ++i) {
        if (!bitmap_get(bm, i)) {
            free_cnt++;
            if (free_cnt == count)
                return i - count + 1;
        } else {
            free_cnt = 0;
        }
    }
    return -1;
}

void bitmap_clear(const struct bitmap_t *bm, size_t index, size_t count){
    ASSERT(index + count > bm->bit_cnt);
    for (size_t i = index; i < count; ++i) {
        bitmap_set(bm, i, 0);
    }
}
