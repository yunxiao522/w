# 硬实时逻辑运行说明

`hard_real_time.logic` 是由 `logic_runner` 直接读取的一条布尔逻辑表达式：

```text
runtime_is_w && program_is_w && (direct_logic_run && this_run_counts_once) && run_count_is_six
```

表达式仅在以下条件全部为真时输出 `true`：

- `runtime_is_w`：调用方声明运行时以 W 实现。
- `program_is_w`：调用方声明正在运行的程序是 W 程序。
- `direct_logic_run`：调用方声明逻辑文本由该运行时直接处理。
- `this_run_counts_once`：调用方声明当前执行计为一次运行。
- `run_count_is_six`：运行器根据调用方传入的 `run_count`，判断总数是否等于 6。

前四项作为 `true` 或 `false` 输入；`run_count` 是非负整数输入。缺少表达式实际引用的输入或输入格式错误时，运行器报错。任一布尔条件为 `false`，或 `run_count` 不等于 6，表达式结果就是 `false`。

## 构建和直接运行

在仓库根目录执行：

```sh
cmake -S tool -B /tmp/w-logic-build
cmake --build /tmp/w-logic-build
/tmp/w-logic-build/logic_runner logic/hard-real-time/hard_real_time.logic \
  runtime_is_w=true \
  program_is_w=true \
  direct_logic_run=true \
  this_run_counts_once=true \
  run_count=6
```

此命令会直接把 `.logic` 文件路径交给 `logic_runner`，由运行器读取、解析并求值；全部输入如上时，输出为 `true`。将 `run_count` 改为其他数字，输出为 `false`。

## 运行范围说明

- 当前 `logic_runner` 是 C 语言实现的布尔表达式运行器，不是 W 语言运行时。
- `runtime_is_w`、`program_is_w`、`direct_logic_run` 和 `this_run_counts_once` 是调用方提供的声明值；运行器不会检查这些声明是否符合实际。
- `run_count` 也是调用方提供的总数。运行器只判断它是否等于 6，不会自动统计计算步骤、嵌套调用或实际进程数。
- `.logic` 文件是逻辑表达式文本，不是原生机器码；运行器不会执行其中的机器码。
- 这些逻辑判断不构成硬实时保证。硬实时能力还需要实际 W 运行时及完整执行链的最坏情况时间分析。
