#ifndef ARRAY_SET_H
#define ARRAY_SET_H

#include <stddef.h>

typedef struct {
    char **items;      /* 按顺序保存各字符串副本的地址 */
    size_t size;       /* 当前实际元素个数 */
    size_t capacity;   /* items 当前能够容纳的指针个数 */
} ArraySet;

/* 返回值：1 表示成功/成立，0 表示元素已存在、不存在或判定不成立，-1 表示参数或内存错误。 */
int array_set_init(ArraySet *set);
void array_set_clear(ArraySet *set);
void array_set_destroy(ArraySet *set);
int array_set_insert(ArraySet *set, const char *value);
int array_set_remove(ArraySet *set, const char *value);
int array_set_contains(const ArraySet *set, const char *value);
size_t array_set_size(const ArraySet *set);

/* out 必须是未初始化的独立对象，不能与 a 或 b 指向同一个集合。 */
int array_set_union(const ArraySet *a, const ArraySet *b, ArraySet *out);
int array_set_intersection(const ArraySet *a, const ArraySet *b, ArraySet *out);
int array_set_difference(const ArraySet *a, const ArraySet *b, ArraySet *out);
int array_set_is_subset(const ArraySet *subset, const ArraySet *set);

#endif
