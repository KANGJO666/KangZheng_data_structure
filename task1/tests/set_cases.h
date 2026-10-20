#ifndef SET_CASES_H
#define SET_CASES_H

/* assert 内包含测试操作，禁止 NDEBUG 将操作一起移除。 */
#ifdef NDEBUG
#error Tests require assertions: remove NDEBUG
#endif
#include "set.h"
#include <assert.h>
#include <stdio.h>

static void expect_set(const Set *s, const char *const *values, size_t count) {
    size_t i;
    assert(set_size(s) == count);
    for (i = 0; i < count; ++i) {
        assert(set_contains(s, values[i]) == 1);
    }
}

static void run_set_tests(void) {
    Set a, b, empty, r;
    char original[] = "mutable";
    const char *a_values[] = {"red", "green"};
    const char *b_values[] = {"green", "blue"};
    const char *all[] = {"red", "green", "blue"};
    const char *green[] = {"green"};
    const char *red[] = {"red"};
    const char *blue[] = {"blue"};
    const char *basic[] = {"apple", "A", "a", "a much longer string", "", "mutable"};
    size_t i;
    assert(set_init(&a) == 1);
    assert(set_init(&b) == 1);
    assert(set_init(&empty) == 1);
    expect_set(&a, NULL, 0);
    assert(set_contains(&a, "missing") == 0);
    assert(set_remove(&a, "missing") == 0);
    set_clear(&a);
    puts("PASS 01 empty: size=0, contains=0, remove=0");

    for (i = 0; i < 5; ++i) assert(set_insert(&a, basic[i]) == 1);
    assert(set_insert(&a, original) == 1);
    assert(set_insert(&a, "apple") == 0);
    original[0] = 'X';
    expect_set(&a, basic, 6);
    assert(set_contains(&a, "Xutable") == 0);
    puts("PASS 02 strings: duplicate=0, size=6, independent copy");
    set_clear(&a);
    expect_set(&a, NULL, 0);
    assert(set_insert(&a, "reused") == 1);
    assert(set_contains(&a, "reused") == 1);
    set_clear(&a);
    puts("PASS 03 clear and reuse: size=0 then insert=1");

    /* 数组顺序 first,middle,last；头插链表顺序相反，两边都覆盖首尾。 */
    assert(set_insert(&a, "first") == 1);
    assert(set_insert(&a, "middle") == 1);
    assert(set_insert(&a, "last") == 1);
    assert(set_remove(&a, "middle") == 1);
    assert(set_size(&a) == 2);
    assert(set_contains(&a, "middle") == 0);
    assert(set_contains(&a, "first") == 1);
    assert(set_contains(&a, "last") == 1);
    assert(set_remove(&a, "last") == 1);
    assert(set_size(&a) == 1);
    assert(set_contains(&a, "first") == 1);
    assert(set_remove(&a, "first") == 1);
    expect_set(&a, NULL, 0);
    assert(set_remove(&a, "first") == 0);
    puts("PASS 04 delete middle, ends and sole element: sizes=2,1,0");

    for (i = 0; i < 2; ++i) {
        assert(set_insert(&a, a_values[i]) == 1);
        assert(set_insert(&b, b_values[i]) == 1);
    }
    assert(set_union(&a, &b, &r) == 1);
    expect_set(&r, all, 3);
    set_destroy(&r);
    assert(set_intersection(&a, &b, &r) == 1);
    expect_set(&r, green, 1);
    set_destroy(&r);
    assert(set_difference(&a, &b, &r) == 1);
    expect_set(&r, red, 1);
    set_destroy(&r);
    assert(set_difference(&b, &a, &r) == 1);
    expect_set(&r, blue, 1);
    set_destroy(&r);
    puts("PASS 05 union={red,green,blue}, intersection={green}");
    puts("PASS 06 A-B={red}, B-A={blue}");

    assert(set_union(&a, &a, &r) == 1);
    expect_set(&r, a_values, 2);
    set_destroy(&r);
    assert(set_intersection(&a, &a, &r) == 1);
    expect_set(&r, a_values, 2);
    set_destroy(&r);
    assert(set_difference(&a, &a, &r) == 1);
    expect_set(&r, NULL, 0);
    set_destroy(&r);
    puts("PASS 07 A union A=A, A intersection A=A, A-A={}");

    assert(set_union(&empty, &empty, &r) == 1);
    expect_set(&r, NULL, 0);
    set_destroy(&r);
    assert(set_union(&a, &empty, &r) == 1);
    expect_set(&r, a_values, 2);
    set_destroy(&r);
    assert(set_intersection(&a, &empty, &r) == 1);
    expect_set(&r, NULL, 0);
    set_destroy(&r);
    assert(set_difference(&a, &empty, &r) == 1);
    expect_set(&r, a_values, 2);
    set_destroy(&r);
    assert(set_difference(&empty, &a, &r) == 1);
    expect_set(&r, NULL, 0);
    set_destroy(&r);
    puts("PASS 08 empty operands: union/intersection/difference");

    assert(set_is_subset(&empty, &a) == 1);
    assert(set_is_subset(&a, &a) == 1);
    assert(set_is_subset(&a, &b) == 0);
    assert(set_is_subset(&a, &empty) == 0);
    assert(set_insert(&empty, "red") == 1);
    assert(set_is_subset(&empty, &a) == 1);
    set_clear(&empty);
    puts("PASS 09 subsets: empty, self, proper and false cases");

    assert(set_union(&a, &b, &r) == 1);
    set_destroy(&a);
    set_destroy(&b);
    expect_set(&r, all, 3);
    set_destroy(&r);
    puts("PASS 10 result survives destruction of both inputs");

    assert(set_init(NULL) == -1);
    assert(set_insert(&empty, NULL) == -1);
    assert(set_insert(NULL, "x") == -1);
    assert(set_remove(&empty, NULL) == -1);
    assert(set_contains(NULL, "x") == -1);
    assert(set_is_subset(NULL, &empty) == -1);
    assert(set_union(&empty, &empty, &empty) == -1);
    assert(set_intersection(&empty, &empty, &empty) == -1);
    assert(set_difference(&empty, &empty, &empty) == -1);
    assert(set_union(&empty, NULL, &r) == -1);
    expect_set(&empty, NULL, 0);
    set_destroy(&empty);
    puts("PASS 11 invalid arguments: return=-1, input unchanged");
}
#endif
