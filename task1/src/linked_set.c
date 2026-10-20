#include "linked_set.h"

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

int linked_set_init(LinkedSet *set) {
    if (set == NULL) {
        return -1;
    }
    set->head = NULL;
    set->size = 0;
    return 1;
}

void linked_set_clear(LinkedSet *set) {
    LinkedSetNode *node;
    LinkedSetNode *next;
    if (set == NULL) {
        return;
    }
    node = set->head;
    while (node != NULL) {
        next = node->next;
        free(node->value);
        free(node);
        node = next;
    }
    set->head = NULL;
    set->size = 0;
}

void linked_set_destroy(LinkedSet *set) {
    linked_set_clear(set);
}

int linked_set_contains(const LinkedSet *set, const char *value) {
    LinkedSetNode *node;
    if (set == NULL || value == NULL) {
        return -1;
    }
    for (node = set->head; node != NULL; node = node->next) {
        if (strcmp(node->value, value) == 0) {
            return 1;
        }
    }
    return 0;
}

int linked_set_insert(LinkedSet *set, const char *value) {
    LinkedSetNode *node;
    int found = linked_set_contains(set, value);
    if (found == 1) {
        return 0;
    }
    if (found == -1 || set->size == SIZE_MAX) {
        return -1;
    }

    node = (LinkedSetNode *)malloc(sizeof(*node));
    if (node == NULL) {
        return -1;
    }
    node->value = copy_string(value);
    if (node->value == NULL) {
        free(node);
        return -1;
    }
    node->next = set->head;
    set->head = node;
    ++set->size;
    return 1;
}

int linked_set_remove(LinkedSet *set, const char *value) {
    LinkedSetNode *node;
    LinkedSetNode *previous = NULL;
    if (set == NULL || value == NULL) {
        return -1;
    }
    for (node = set->head; node != NULL; previous = node, node = node->next) {
        if (strcmp(node->value, value) == 0) {
            if (previous == NULL) {
                set->head = node->next;
            } else {
                previous->next = node->next;
            }
            free(node->value);
            free(node);
            --set->size;
            return 1;
        }
    }
    return 0;
}

size_t linked_set_size(const LinkedSet *set) {
    return set == NULL ? 0 : set->size;
}

static int copy_selected(const LinkedSet *source, const LinkedSet *other, LinkedSet *out, int want_member) {
    LinkedSetNode *node;
    int member;
    if (source == NULL || other == NULL || out == NULL || out == source || out == other) {
        return -1;
    }
    if (linked_set_init(out) == -1) {
        return -1;
    }
    for (node = source->head; node != NULL; node = node->next) {
        member = linked_set_contains(other, node->value);
        if (member == -1) {
            linked_set_destroy(out);
            return -1;
        }
        if (member == want_member && linked_set_insert(out, node->value) == -1) {
            linked_set_destroy(out);
            return -1;
        }
    }
    return 1;
}

int linked_set_union(const LinkedSet *a, const LinkedSet *b, LinkedSet *out) {
    LinkedSetNode *node;
    if (a == NULL || b == NULL || out == NULL || out == a || out == b) {
        return -1;
    }
    if (linked_set_init(out) == -1) {
        return -1;
    }
    for (node = a->head; node != NULL; node = node->next) {
        if (linked_set_insert(out, node->value) == -1) {
            goto fail;
        }
    }
    for (node = b->head; node != NULL; node = node->next) {
        if (linked_set_insert(out, node->value) == -1) {
            goto fail;
        }
    }
    return 1;
fail:
    linked_set_destroy(out);
    return -1;
}

int linked_set_intersection(const LinkedSet *a, const LinkedSet *b, LinkedSet *out) {
    return copy_selected(a, b, out, 1);
}

int linked_set_difference(const LinkedSet *a, const LinkedSet *b, LinkedSet *out) {
    return copy_selected(a, b, out, 0);
}

int linked_set_is_subset(const LinkedSet *subset, const LinkedSet *set) {
    LinkedSetNode *node;
    int member;
    if (subset == NULL || set == NULL) {
        return -1;
    }
    for (node = subset->head; node != NULL; node = node->next) {
        member = linked_set_contains(set, node->value);
        if (member != 1) return member;
    }
    return 1;
}
