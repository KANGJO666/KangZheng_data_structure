#include "array_set.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

static char *copy_string(const char *value) {
    size_t length;
    char *copy;
    if (value == NULL) {
        return NULL;
    }
    length = strlen(value);
    /* length + 1 还要保存字符串结尾的 '\0'，因此先检查上限。 */
    if (length == SIZE_MAX) {
        return NULL;
    }
    copy = (char *)malloc(length + 1);
    if (copy != NULL) {
        /* 集合保存独立副本，避免依赖调用者原字符串的生命周期。 */
        memcpy(copy, value, length + 1);
    }
    return copy;
}

static int find_index(const ArraySet *set, const char *value, size_t *index) {
    size_t i;
    if (set == NULL || value == NULL) {
        return -1;
    }
    for (i = 0; i < set->size; ++i) {
        if (strcmp(set->items[i], value) == 0) {
            if (index != NULL) {
                *index = i;
            }
            return 1;
        }
    }
    return 0;
}

static int reserve(ArraySet *set, size_t needed) {
    size_t capacity;
    char **new_items;
    if (needed <= set->capacity) {
        return 1;
    }
    capacity = set->capacity == 0 ? 4 : set->capacity;
    while (capacity < needed) {
        if (capacity > SIZE_MAX / 2) {
            capacity = needed;
            break;
        }
        capacity *= 2;
    }
    if (capacity > SIZE_MAX / sizeof(*new_items)) {
        return -1;
    }
    /* 先使用临时指针接收结果，避免 realloc 失败时丢失原数组地址。 */
    new_items = (char **)realloc(set->items, capacity * sizeof(*new_items));
    if (new_items == NULL) {
        return -1;
    }
    set->items = new_items;
    set->capacity = capacity;
    return 1;
}

int array_set_init(ArraySet *set) {
    if (set == NULL) {
        return -1;
    }
    set->items = NULL;
    set->size = 0;
    set->capacity = 0;
    return 1;
}

void array_set_clear(ArraySet *set) {
    size_t i;
    if (set == NULL) {
        return;
    }
    for (i = 0; i < set->size; ++i) {
        free(set->items[i]);
        set->items[i] = NULL;
    }
    set->size = 0;
}

void array_set_destroy(ArraySet *set) {
    if (set == NULL) {
        return;
    }
    array_set_clear(set);
    free(set->items);
    set->items = NULL;
    set->capacity = 0;
}

int array_set_insert(ArraySet *set, const char *value) {
    char *copy;
    int found = find_index(set, value, NULL);

    if (found == 1) {
        return 0;
    }
    if (found == -1 || set->size == SIZE_MAX) {
        return -1;
    }

    /* 先复制字符串；如果之后扩容失败，可以释放副本并保持原集合不变。 */
    copy = copy_string(value);
    if (copy == NULL) {
        return -1;
    }
    if (reserve(set, set->size + 1) == -1) {
        free(copy);
        return -1;
    }

    set->items[set->size] = copy;
    ++set->size;
    return 1;
}

int array_set_remove(ArraySet *set, const char *value) {
    size_t index;
    int found = find_index(set, value, &index);
    if (found != 1) {
        return found;
    }
    free(set->items[index]);
    if (index + 1 < set->size) {
        /* 前后区域会重叠，因此这里使用 memmove 移动指针。 */
        memmove(&set->items[index], &set->items[index + 1],
                (set->size - index - 1) * sizeof(*set->items));
    }
    --set->size;
    set->items[set->size] = NULL;
    return 1;
}

int array_set_contains(const ArraySet *set, const char *value) {
    return find_index(set, value, NULL);
}

size_t array_set_size(const ArraySet *set) {
    return set == NULL ? 0 : set->size;
}

static int copy_selected(const ArraySet *source, const ArraySet *other, ArraySet *out, int want_member) {
    size_t i;
    int member;
    if (source == NULL || other == NULL || out == NULL || out == source || out == other) {
        return -1;
    }
    if (array_set_init(out) == -1) {
        return -1;
    }
    for (i = 0; i < source->size; ++i) {
        member = array_set_contains(other, source->items[i]);
        if (member == -1) {
            array_set_destroy(out);
            return -1;
        }
        if (member == want_member && array_set_insert(out, source->items[i]) == -1) {
            array_set_destroy(out);
            return -1;
        }
    }
    return 1;
}

int array_set_union(const ArraySet *a, const ArraySet *b, ArraySet *out) {
    size_t i;
    if (a == NULL || b == NULL || out == NULL || out == a || out == b) {
        return -1;
    }
    if (array_set_init(out) == -1) {
        return -1;
    }
    for (i = 0; i < a->size; ++i) {
        if (array_set_insert(out, a->items[i]) == -1) {
            goto fail;
        }
    }
    for (i = 0; i < b->size; ++i) {
        if (array_set_insert(out, b->items[i]) == -1) {
            goto fail;
        }
    }
    return 1;
fail:
    array_set_destroy(out);
    return -1;
}

int array_set_intersection(const ArraySet *a, const ArraySet *b, ArraySet *out) {
    return copy_selected(a, b, out, 1);
}

int array_set_difference(const ArraySet *a, const ArraySet *b, ArraySet *out) {
    return copy_selected(a, b, out, 0);
}

int array_set_is_subset(const ArraySet *subset, const ArraySet *set) {
    size_t i;
    int member;
    if (subset == NULL || set == NULL) {
        return -1;
    }
    for (i = 0; i < subset->size; ++i) {
        member = array_set_contains(set, subset->items[i]);
        if (member != 1) return member;
    }
    return 1;
}
