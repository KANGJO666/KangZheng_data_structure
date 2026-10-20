# 测试结果与分析

## 章节说明

1. 先看测试方法，用来说明怎样用同一套用例检查两种实现。
2. 再看输入和预期结果，用来说明每组测试检查什么。
3. 接着记录实际输出，用来保存本次真正运行的结果。
4. 最后说明测试范围，用来区分已经检查和还没检查的内容。

## 1. 先看测试方法

首先，测试需要有明确的预期结果。比如同一个字符串插入两次，第一次应返回 1，第二次应返回 0。用 `assert` 把这些要求写出来，程序就会在结果不符合预期时停止。

接着，为了避免数组和链表各复制一份测试，公共用例统一放在 `tests/set_cases.h` 中。这个文件使用 `include/set.h` 中的 `Set` 和 `set_*` 名称。两个测试入口只选择不同实现，然后执行完全相同的检查。这里使用的类型别名和宏只负责对应名称，不会增加运行时的集合操作。

测试里的函数调用写在断言中，因此不能开启会关闭断言的 `NDEBUG`。共用测试文件已经加入编译检查，误用该选项时会直接报错，避免测试没有执行却显示通过。

本次复核日期为 2026-10-13，使用 Windows 下的 MinGW GCC。在 `task1` 目录执行：

```powershell
make test "CFLAGS=-std=c11 -Wall -Wextra -Wpedantic -Werror -O2"
```

本次输出中确认两个测试程序均重新编译。以上命令使用常用警告、额外警告、标准符合性警告，并把警告视为错误。Makefile 将编译和运行命令保存起来，平时执行 `make test` 即可。

## 2. 再看输入和预期结果

以下“通过”表示数组和链表两种实现都已实际通过对应检查。集合元素顺序不参与比较。

| 编号 | 输入或操作 | 预期结果 | 实际结果 |
|---|---|---|---|
| 01 | 创建空集，查询和删除 missing，再清空 | 大小 0，查询和删除均返回 0 | 通过 |
| 02 | 插入 apple、A、a、长字符串、空字符串和 mutable；重复插入 apple，修改原缓冲区 | 大小 6；重复返回 0；仍可找到 mutable，找不到 Xutable | 通过 |
| 03 | 清空后插入 reused | 先变为空集，再插入成功且能找到 reused | 通过 |
| 04 | 依次插入 first、middle、last，再删除 middle、last、first | 大小依次为 2、1、0，剩余元素仍可查询，重复删除返回 0 | 通过 |
| 05 | A={red,green}，B={green,blue}，求并集和交集 | 并集={red,green,blue}；交集={green} | 通过 |
| 06 | 对同一组 A、B 分别求 A−B 和 B−A | 分别为 {red} 和 {blue} | 通过 |
| 07 | 求 A∪A、A∩A、A−A | 分别为 A、A、空集 | 通过 |
| 08 | 空集与空集求并集，A 与空集求并交差，空集减 A | 分别为空集、A、空集、A、空集 | 通过 |
| 09 | 空集子集、自身子集、{red}⊆A、A⊆B、A⊆空集 | 前三种成立，后两种不成立 | 通过 |
| 10 | 求 A∪B，销毁两个输入，再查询结果 | 结果仍准确包含全部三个元素 | 通过 |
| 11 | 空指针参数，三种集合运算的输出与输入重合 | 被测试的错误调用返回 -1，输入仍为空集 | 通过 |

删除测试中，数组的顺序是 first、middle、last，链表头插后的顺序正好相反。因此相同的删除操作既覆盖了数组中间和末尾删除，也覆盖了链表中间、头节点及最后一个节点的删除。

下面是测试代码中实际使用的一段。它先删除中间项，再检查前后的元素：

```c
assert(set_remove(&a, "middle") == 1);
assert(set_size(&a) == 2);
assert(set_contains(&a, "middle") == 0);
assert(set_contains(&a, "first") == 1);
assert(set_contains(&a, "last") == 1);
```

## 3. 接着记录实际输出

本次两个程序的逐项输出如下，编译没有报告警告或错误，测试命令退出码为 0。

```text
PASS 01 empty: size=0, contains=0, remove=0
PASS 02 strings: duplicate=0, size=6, independent copy
PASS 03 clear and reuse: size=0 then insert=1
PASS 04 delete middle, ends and sole element: sizes=2,1,0
PASS 05 union={red,green,blue}, intersection={green}
PASS 06 A-B={red}, B-A={blue}
PASS 07 A union A=A, A intersection A=A, A-A={}
PASS 08 empty operands: union/intersection/difference
PASS 09 subsets: empty, self, proper and false cases
PASS 10 result survives destruction of both inputs
PASS 11 invalid arguments: return=-1, input unchanged
ArraySet: all tests passed.
PASS 01 empty: size=0, contains=0, remove=0
PASS 02 strings: duplicate=0, size=6, independent copy
PASS 03 clear and reuse: size=0 then insert=1
PASS 04 delete middle, ends and sole element: sizes=2,1,0
PASS 05 union={red,green,blue}, intersection={green}
PASS 06 A-B={red}, B-A={blue}
PASS 07 A union A=A, A intersection A=A, A-A={}
PASS 08 empty operands: union/intersection/difference
PASS 09 subsets: empty, self, proper and false cases
PASS 10 result survives destruction of both inputs
PASS 11 invalid arguments: return=-1, input unchanged
LinkedSet: all tests passed.
```

## 4. 最后说明测试范围

这些结果表明，在列出的输入范围内，两种实现满足相同的集合规则。双向差集结果不同，自交和自并保持原集合，自差得到空集。修改原字符串以及销毁输入集合之后的查询，也支持当前实现使用独立字符串副本的结论。

本次没有运行错误的固定数组版本、共享字符串版本或错误删除版本。`design.md` 中对这些写法的讨论是方案比较，不应当作为实际试错日志。实际发生的测试就是上面列出的用例和输出。

内存耗尽、分配失败注入以及接近 `size_t` 极限的运行情况尚未测试，也没有完成不同数据规模下的耗时对比。此前进行过 GCC 的 `-fanalyzer` 静态分析，但它不代替运行测试，也不能据此宣称所有内存问题都已排除。后续可以增加这些检查，并把新结果单独记录。
