#ifndef SET_H
#define SET_H

/* 编译时选择实现，调用者和共用测试只使用 Set 和 set_* 名称。 */
#ifdef SET_USE_LINKED
#include "linked_set.h"
typedef LinkedSet Set;
#define set_init linked_set_init
#define set_clear linked_set_clear
#define set_destroy linked_set_destroy
#define set_insert linked_set_insert
#define set_remove linked_set_remove
#define set_contains linked_set_contains
#define set_size linked_set_size
#define set_union linked_set_union
#define set_intersection linked_set_intersection
#define set_difference linked_set_difference
#define set_is_subset linked_set_is_subset
#else
#include "array_set.h"
typedef ArraySet Set;
#define set_init array_set_init
#define set_clear array_set_clear
#define set_destroy array_set_destroy
#define set_insert array_set_insert
#define set_remove array_set_remove
#define set_contains array_set_contains
#define set_size array_set_size
#define set_union array_set_union
#define set_intersection array_set_intersection
#define set_difference array_set_difference
#define set_is_subset array_set_is_subset
#endif

#endif
