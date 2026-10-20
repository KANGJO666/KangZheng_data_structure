#ifndef LINKED_SET_H
#define LINKED_SET_H

#include <stddef.h>

typedef struct LinkedSetNode {
    char *value;                 /* 当前节点保存的字符串副本 */
    struct LinkedSetNode *next;  /* 指向下一个节点 */
} LinkedSetNode;

typedef struct {
    LinkedSetNode *head;  /* 链表头指针 */
    size_t size;          /* 当前实际元素个数 */
} LinkedSet;

/* 返回值：1 表示成功/成立，0 表示元素已存在、不存在或判定不成立，-1 表示参数或内存错误。 */
int linked_set_init(LinkedSet *set);
void linked_set_clear(LinkedSet *set);
void linked_set_destroy(LinkedSet *set);
int linked_set_insert(LinkedSet *set, const char *value);
int linked_set_remove(LinkedSet *set, const char *value);
int linked_set_contains(const LinkedSet *set, const char *value);
size_t linked_set_size(const LinkedSet *set);

/* out 必须是未初始化的独立对象，不能与 a 或 b 指向同一个集合。 */
int linked_set_union(const LinkedSet *a, const LinkedSet *b, LinkedSet *out);
int linked_set_intersection(const LinkedSet *a, const LinkedSet *b, LinkedSet *out);
int linked_set_difference(const LinkedSet *a, const LinkedSet *b, LinkedSet *out);
int linked_set_is_subset(const LinkedSet *subset, const LinkedSet *set);

#endif
