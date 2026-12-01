#include "external_sort.h"
#include "internal_sort.h"
#include "loser_tree.h"
#include "min_heap.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* 第 pass 趟第 i 个顺串的文件名。 */
static void run_name(char *name, const char *out, int pass, int i) {
    snprintf(name, 600, "%s.p%d_r%d.tmp", out, pass, i);
}

/* ========== 第一步：生成初始顺串 ========== */
static int make_runs(const char *in, const char *out, int *mem, int B, int sort_type, SortReport *rep) {
    char name[600];
    int *data = mem;
    int *tmp = mem + rep->run_size;  /* 归并排序用内存的后一半当辅助数组 */
    FILE *fin = fopen(in, "rb");
    if (fin == NULL) return 0;

    while (1) {
        /* 1. 分块读入，直到内存装满或者文件读完 */
        int n = 0, got = 0;
        while (n < rep->run_size) {
            int want = rep->run_size - n < B ? rep->run_size - n : B;
            got = read_block(fin, data + n, want, &rep->run_io);
            n += got;
            if (got < want) break;
        }
        if (n == 0) break;

        /* 2. 内存里排序 */
        if (sort_type == QUICK) quick_sort(data, 0, n - 1);
        else if (sort_type == HEAP) heap_sort(data, n);
        else merge_sort(data, tmp, n);

        /* 3. 写回磁盘，成为一个顺串 */
        {
            FILE *fout;
            int i;
            run_name(name, out, 0, rep->runs);
            fout = fopen(name, "wb");
            if (fout == NULL) {
                fclose(fin);
                return 0;
            }
            for (i = 0; i < n; i += B) write_block(fout, data + i, n - i < B ? n - i : B, &rep->run_io);
            fclose(fout);
        }
        rep->runs++;
        rep->n += n;
        if (n < rep->run_size) break;  /* 没装满说明文件读完了 */
    }
    fclose(fin);
    return 1;
}

/* ========== 第二步：k 路归并 ========== */

/* 把第 pass 趟的第 first 到 first+cnt-1 个顺串合成一个，写到 target。
 * 内存划分：第 i 路的输入缓冲区是 mem[i*B .. (i+1)*B)，输出缓冲区放在 k 路后面。 */
static int merge_group(const char *out, int pass, int first, int cnt, const char *target, int *mem, int B, int k,
                       int merge_type, SortReport *rep) {
    Reader *r = malloc(cnt * sizeof(Reader));
    int *key = malloc(cnt * sizeof(int));   /* 每路当前的数 */
    int *done = malloc(cnt * sizeof(int));  /* 每路是不是取完了 */
    int *ls = malloc(cnt * sizeof(int));    /* 败者树 */
    HeapNode *nodes = malloc(cnt * sizeof(HeapNode));
    char name[600];
    Writer w;
    int i, ok = 1;

    for (i = 0; i < cnt; i++) {
        run_name(name, out, pass, first + i);
        if (!reader_open(&r[i], name, mem + i * B, B, &rep->merge_io)) ok = 0;
        else done[i] = !reader_next(&r[i], &key[i]);  /* 先把每路的第一个数取出来 */
    }
    if (ok && !writer_open(&w, target, mem + k * B, B, &rep->merge_io)) ok = 0;

    if (ok && merge_type == SCAN) {
        /* 方法一：顺序扫描，每次把 cnt 路挨个比一遍 */
        while (1) {
            int best = -1;
            for (i = 0; i < cnt; i++) {
                if (done[i]) continue;
                if (best == -1) best = i;
                else {
                    compare_count++;
                    if (key[i] < key[best]) best = i;
                }
            }
            if (best == -1) break;  /* 全都取完了 */
            writer_put(&w, key[best]);
            done[best] = !reader_next(&r[best], &key[best]);
        }
    } else if (ok && merge_type == MIN_HEAP) {
        /* 方法二：小顶堆，堆顶就是最小的，取走后换上同一路的下一个数 */
        MinHeap h;
        h.data = nodes;
        h.size = 0;
        for (i = 0; i < cnt; i++) {
            if (!done[i]) {
                HeapNode x;
                x.key = key[i];
                x.from = i;
                heap_push(&h, x);
            }
        }
        while (h.size > 0) {
            int from = h.data[0].from;
            writer_put(&w, h.data[0].key);
            done[from] = !reader_next(&r[from], &key[from]);
            if (done[from]) {
                heap_pop(&h);
            } else {
                HeapNode x;
                x.key = key[from];
                x.from = from;
                heap_replace_top(&h, x);
            }
        }
    } else if (ok) {
        /* 方法三：败者树，冠军就是最小的，取走后那一路换新数，往上重新比 */
        loser_build(ls, cnt, key, done);
        while (!done[ls[0]]) {
            int s = ls[0];
            writer_put(&w, key[s]);
            done[s] = !reader_next(&r[s], &key[s]);
            loser_adjust(ls, cnt, key, done, s);
        }
    }

    if (ok) writer_close(&w);
    for (i = 0; i < cnt; i++) reader_close(&r[i]);
    free(r);
    free(key);
    free(done);
    free(ls);
    free(nodes);
    return ok;
}

int external_sort(const char *in, const char *out, int M, int B, int k, int sort_type, int merge_type,
                  SortReport *rep) {
    char name[600];
    int *mem;
    int runs, pass = 0, i;
    unsigned long long before;

    memset(rep, 0, sizeof(*rep));
    if (B <= 0 || M / B < 3) return 0;  /* 至少要 2 路输入 + 1 路输出 */
    if (k == 0) k = M / B - 1;
    if (k < 2 || (k + 1) * B > M) return 0;
    rep->k = k;
    rep->run_size = sort_type == MERGE ? M / 2 : M;
    mem = malloc(M * sizeof(int));  /* 整个程序放数据的内存只有这一块 */
    if (mem == NULL) return 0;

    before = compare_count;
    if (!make_runs(in, out, mem, B, sort_type, rep)) {
        free(mem);
        return 0;
    }
    rep->sort_compares = compare_count - before;

    if (rep->runs == 0) {  /* 空文件，结果也是空文件 */
        FILE *fp = fopen(out, "wb");
        if (fp != NULL) fclose(fp);
    } else if (rep->runs == 1) {  /* 一次就装得下：退化成内部排序，直接改名 */
        run_name(name, out, 0, 0);
        remove(out);
        rename(name, out);
    }

    before = compare_count;
    runs = rep->runs;
    while (runs > 1) {
        int groups = (runs + k - 1) / k;  /* 这一趟合成几个 */
        for (i = 0; i < groups; i++) {
            int first = i * k;
            int cnt = runs - first < k ? runs - first : k;
            int j;
            char target[600];
            if (groups == 1) strcpy(target, out);  /* 最后一趟直接写结果 */
            else run_name(target, out, pass + 1, i);
            if (!merge_group(out, pass, first, cnt, target, mem, B, k, merge_type, rep)) {
                free(mem);
                return 0;
            }
            for (j = 0; j < cnt; j++) {  /* 合完的顺串没用了，删掉 */
                run_name(name, out, pass, first + j);
                remove(name);
            }
        }
        runs = groups;
        pass++;
    }
    rep->passes = pass;
    rep->merge_compares = compare_count - before;
    free(mem);
    return 1;
}
