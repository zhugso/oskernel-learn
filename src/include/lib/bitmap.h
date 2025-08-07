#pragma once
#include "stdint.h"
#include "stddef.h"

struct bitmap_t {
    uint8_t *bits;  // 位图数据
    size_t bit_cnt; // 位图大小（位数）
};

void bitmap_init(struct bitmap_t *bm, uint8_t *buf, size_t bit_cnt);
void bitmap_set(const struct bitmap_t *bm, size_t index, int value);
int bitmap_get(const struct bitmap_t *bm, size_t index);
ssize_t bitmap_scan(const struct bitmap_t *bm, size_t count);
void bitmap_clear(const struct bitmap_t *bm, size_t index, size_t count);
