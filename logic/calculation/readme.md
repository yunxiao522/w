# 算术运算逻辑

本文整理普通算术计算和带持久计量的状态计算，便于逐项检查输入、运行门槛、状态变化和失败结果。

## 目录文件

| 文件 | 职责 |
| --- | --- |
| [`arithmetic.logic`](./arithmetic.logic) | 无持久状态的单次四则运算。 |
| [`de-weight.logic`](./de-weight.logic) | 对输入的计算值执行单次稳定去重，保留首次出现顺序，可由 C 运行器直接运行。 |
| [`course.logic`](./course.logic) | 可编译的固定值流程：关闭计数、计时和计算逻辑，只输出 `value=1`。 |
| [`state.logic`](./state.logic) | 直接四则运算及持久计量状态流程。 |
| [`discrete.logic`](./discrete.logic) | 离散的一次直接数据运算流程，复用持久快照并记录每次运行。 |
| [`attribution.logic`](./attribution.logic) | 对本次运行的直接输入数据执行计算并记录本次运行数据，不拆分各输入的贡献。 |
| [`arithmetic.state`](./arithmetic.state) | `state.logic` 自动创建和更新的最新状态快照，不保存运行历史。 |
| `readme.md` | 本目录的行为约定、运行方式和验证说明。 |

## 离散数据运算

[`discrete.logic`](./discrete.logic) 定义一次离散、直接的数据计算运行：一次调用只执行一次
四则运算，不循环迭代、不执行批量队列、不创建运行历史。这里的“离散”表示数据、过程和
结果按一次一次的独立运行组织；它不是连续控制、实时调度或硬实时系统。

调用时可完整提供 `left`、`operator` 和 `right`：

```sh
./tool/build/tool logic/calculation/discrete.logic left=12 'operator=*' right=3
```

三个输入全部省略时，运行器复用同目录 `arithmetic.state` 中最近保存的输入；只提供其中
一部分时报告错误，不混合使用部分命令行输入和保存输入。支持的运算符为 `+`、`-`、`*`
和 `/`；除零、输入无效或结果溢出时报告错误并返回非零状态。

### 运行与计量

每次允许运行时，过程依次执行：

1. 检查完整输入。
2. 更新运行计量：消耗一次 `count`，累计一次 `calculations`。
3. 直接执行一次算术计算。
4. 成功时保存本次输入、运算符、表达式、结果和计时数据；失败时保留计量登记与上次成功结果。
5. 成功时通过标准输出输出一次直接运行记录。

快照只保存最近一次运行，`run_number` 等于累计计算次数 `calculations`。
初始 `count=4`；连续运行时每次减一。计量耗尽后，下一次运行开始前恢复为初始值 4，
并通过 `count_reinitialized=true` 标记本次恢复。恢复后的运行仍只计一次。

成功结果至少包含：

```text
left=12 operator=* right=3
calculation_result=36 run_result=36 results=2
run_status=completed execution_mode=direct run_phase=calculation_completed
run_number=... count=... count_reinitialized=...
```

### 数据持久化与边界

`discrete.logic` 的最新快照写入同目录的 `arithmetic.state`。状态更新先写临时文件、
同步临时文件、原子替换快照并在支持的平台同步父目录。计算失败后，运行登记仍可能已经
持久化，而计算结果保留上一次成功值。并发运行没有读改写锁，因此不保证并发计量更新不会覆盖。

`count_update_elapsed_ns` 近似计量登记及快照更新耗时；`calculation_elapsed_ns` 只度量算术调用，
不包含参数解析、状态持久化或进程启动。这些单次耗时仅作观测，不构成实时、硬实时或最坏情况
执行时间保证。

## 资产直接计算

[`resource.logic`](./resource.logic) 是直接运行的数据计算资源。调用方通过命令行提供
`left`、`right` 和 `operator`；运行开始时消耗持久计数，执行一次状态内算术计算，
并原子保存最新快照。成功输出包含输入、结果、计数以及
`run_status=completed execution_mode=direct run_phase=calculation_completed`。
计数过程每次只登记一次：运行开始先消耗 `count`，同时令 `calculations` 加一，
计算成功后保存结果，计算失败时保留计数登记和上次成功结果。
`run_number` 是累计计算次数；每次成功输出和最新状态快照都包含本次输入、结果、
运算类型、计算表达式、运行前后计数及数据来源。为避免保留历史记录，快照只保留
最近一次运行数据。
命令行可一次性提供完整的 `left`、`operator`、`right` 元组覆盖已保存输入；
三个输入全部省略时，直接复用最新快照的输入。只提供其中一部分会明确报错。
每次调用执行一个过程实例和一个计算实例：过程包含一个计算状态，状态数据直接进入
计算，计算结果直接成为过程结果，运行结构为一对一。
输出的 `count_update_elapsed_ns` 使用单调时钟测量计数状态登记（含其快照更新）的耗时；
`calculation_elapsed_ns` 测量算术调用本身，不包含输入解析、最终状态持久化或进程启动时间。
这些单次测量不是最坏情况执行时间分析，不构成实时或硬实时保证。
每次成功运行通过标准输出输出一次直接运行记录，包含状态、序号、结果、计数和耗时；
计算失败时不输出成功记录，而报告错误并返回非零状态。
当 `count` 已为 0 时，资源流程在下一次运行开始将其恢复为初始值 4，再消耗一次；
该次运行仍正常计入 `calculations`，并通过 `count_reinitialized` 标记是否触发恢复。

## 直接归因计算

### 第一节：直接因素

[`attribution.logic`](./attribution.logic) 将本次运行的 `left`、`operator` 和 `right` 作为直接计算数据，
执行一次四则运算，记录输入到结果的直接运行关系；不计算或拆分各输入的独立贡献。

### 第二节：运行数据

每次成功运行输出并持久化本次输入、表达式、结果、运行序号及计量数据。命令行可提供完整输入元组；
全部省略时复用最新快照，部分输入会报错。运行数据仅保留最新快照；此流程与 `resource.logic`
使用相同的 `arithmetic.state` 快照。

### 第三节：归因因素与状态

一次归因运行是一个过程和一个计算状态。数据因素在运行开始时登记输入并递增 `calculations`；
计算因素记录计算耗时。计数先用于运行门槛，过程结束时始终归还，因此无论计算成功或失败，
`count` 的最终值都与本次运行开始时一致。失败仍登记运行输入、计算次数和计时数据，并保留上一次成功结果。

## 普通算术计算

`arithmetic.logic` 声明一次四则运算：

```text
input left operator right
calculate left operator right
count 1
output result calculations
```

### 输入与结果

- `left`、`right`：有限数值。
- `operator`：`+`、`-`、`*` 或 `/`。
- 除法的 `right` 不能为零。
- 每次调用最多执行一次计算；成功输出 `result` 和本次调用的 `calculations=1`，不跨调用累计。
- 输入缺失或格式无效、除数为零、结果溢出时，报告错误并以非零状态退出。

例如 `left=12`、`operator=*`、`right=3` 输出：

```text
result=36 calculations=1
```

## 计算值去重

`de-weight.logic` 接受逗号分隔的有限数值计算结果，按数值相等去重并保留首次出现顺序；
正零和负零视为相同值。空输入有效，输出空列表；无效或非有限数值会报告错误并返回非零状态。
每次调用只处理本次输入，不保存状态或跨运行去重。

```sh
./tool/build/tool logic/calculation/de-weight.logic calculation_values=12,36,12,0,-0,36
```

输出：

```text
unique_values=[12,36,0] unique_count=3
```

## `course.logic` 本机编译

`course.logic` 关闭此前的计数、计时和计算公式流程。每次调用不执行计算，只输出 `value=1`。使用 C 引导编译器生成本机可执行程序：

```sh
cmake -S tool -B tool/build -DCMAKE_BUILD_TYPE=Release
cmake --build tool/build --config Release
./tool/build/course_compiler logic/calculation/course.logic -o tool/build/course-run
./tool/build/course-run
```

成功时标准输出仅为 `value=1`。该编译器只支持此固定流程；它不是通用 W 编译器。

### 运行

在仓库根目录构建并运行：

```sh
cmake -S tool -B tool/build -DCMAKE_BUILD_TYPE=Release
cmake --build tool/build --config Release
./tool/build/tool logic/calculation/arithmetic.logic left=12 'operator=*' right=3
```

## 持久状态计算

`state.logic` 使用相同的输入和四则运算规则，状态文件为同目录下的 `arithmetic.state`。
`left` 和 `right` 是输入数据状态；成功计算后，`calculation_result` 和 `process_state_result`
保存同一结果，分别对应输出 `calculation_result` 和 `run_result`。每次成功运行输出两个结果，
`results=2`；不累计状态总数，也不保存历史记录。

### 运行状态字段

| 字段 | 规则 |
| --- | --- |
| `count` | 计量状态；没有已保存的 `count` 时从 4 开始。获准运行要求 `count > 0`，运行开始时减 1，永不增加。 |
| `calculations` | 累计获准运行次数；无此字段的旧快照按 0 初始化，每次获准运行加 1。 |
| 输入数据和运算符 | 获准运行时先写入本次 `left`、`right` 和 `operator`。 |
| 计算结果 | 仅成功后更新；失败时保留上一次成功结果（若尚无成功结果，则结果字段尚未建立）。 |
| `iterations` | 每次运行固定为 1。 |

### 运行状态转换

1. **检查输入**：缺少或格式无效的输入不会进入运行，也不消耗计量。
2. **检查计量**：若 `count <= 0`，拒绝运行，状态不变。
3. **登记运行**：原子写入本次输入、`count - 1` 和 `calculations + 1`，然后执行一次直接四则运算。
4. **计算成功**：原子写入最新计算结果和运行结果，并输出：
   `calculation_result=... run_result=... results=2 calculations=... count=...`。
5. **计算失败**：除零或结果溢出时报告错误，不输出成功结果；第 3 步写入的数据和计数保留，
   计算结果仍为上一次成功值（若此前从未成功，则尚无结果值）。

因此，第一次运行 `left=1 operator=+ right=1` 且没有旧快照时，输出为：

```text
calculation_result=2 run_result=2 results=2 calculations=1 count=3
```

### 持久化与边界

每次状态更新都通过同目录临时文件写入完整快照，再原子替换目标文件。运行登记和成功结果
是两个有序的状态提交：若计算失败，保留运行登记；若成功结果提交前失败，运行登记仍可能
已经持久化。替换后的目录同步失败时，运行器会报告持久性不确定，因为新快照可能已可见。
并发运行没有读改写锁，不保证多个同时运行的计量更新不会相互覆盖。

此文件由仓库中的 C `.logic` 运行器解释，不是 W 语言程序，也不提供实时或硬实时保证。
更多构建说明见 [tool/README.md](../../tool/README.md)。

```sh
./tool/build/tool logic/calculation/state.logic left=1 operator=+ right=1
```

原子替换参考：[POSIX `rename()`](https://pubs.opengroup.org/onlinepubs/9799919799/functions/rename.html)；
持久化同步参考：[POSIX `fsync()`](https://pubs.opengroup.org/onlinepubs/9799919799/functions/fsync.html)。

### 状态验证

状态回归测试位于 [`tool/tests/check_state.cmake`](../../tool/tests/check_state.cmake)，覆盖首次写入、
连续运行、计算失败仍消耗计量、计量耗尽拒绝运行以及旧快照迁移。构建后可运行：

```sh
ctest --test-dir tool/build -R state_logic_persists_latest_calculation --output-on-failure
```
