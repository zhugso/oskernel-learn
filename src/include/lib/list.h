#pragma once
#include <stdbool.h>
struct list_head {
    struct list_head *next;  // 指向下一个节点
    struct list_head *prev;  // 指向上一个节点
};

void list_init(struct list_head *list);
void list_add(struct list_head *new, struct list_head *head);
void list_add_tail(struct list_head *new, struct list_head *head);
void list_del(struct list_head *entry);
bool list_empty(const struct list_head *head);

