#include "list.h"
#include "stdint.h"

/* Initialize a list head */
void list_init(struct list_head *list) {
    list->next = list;
    list->prev = list;
}

/* Insert a new entry between two known consecutive entries */
static void __list_add(struct list_head *new,
                       struct list_head *prev,
                       struct list_head *next) {
    next->prev = new;
    new->next = next;
    new->prev = prev;
    prev->next = new;
}

/* Add a new entry after the specified head */
void list_add(struct list_head *new, struct list_head *head) {
    __list_add(new, head, head->next);
}

/* Add a new entry before the specified head */
void list_add_tail(struct list_head *new, struct list_head *head) {
    __list_add(new, head->prev, head);
}

/* Delete a list entry by making the prev/next entries point to each other */
static void __list_del(struct list_head *prev, struct list_head *next) {
    next->prev = prev;
    prev->next = next;
}

/* Deletes entry from list */
void list_del(struct list_head *entry) {
    __list_del(entry->prev, entry->next);
    entry->next = entry;
    entry->prev = entry;
}

/* Check if the list is empty */
bool list_empty(const struct list_head *head) {
    return head->next == head;
}