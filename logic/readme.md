# 逻辑文本

`.logic` 文件由 `logic_runner` 直接读取。文件仅含空白字符时视为空运行：成功退出、不产生标准输出；非空表达式按布尔逻辑求值，并输出 `true` 或 `false`。

当前支持 `true`、`false`、`!`、`&&`、`||`、括号，以及 `runtime_is_w`、`program_is_w`、`direct_logic_run`、`this_run_counts_once` 四个布尔输入。`run_count_is_six` 根据命令行传入的非负整数 `run_count` 判断运行总数是否为 6。优先级从高到低为 `!`、`&&`、`||`。此运行器不执行 `.logic` 中的原生机器码。

`hard-real-time.logic` 要求上述四个布尔条件成立，且 `run_count` 等于 6。示例：`runtime_is_w=true program_is_w=true direct_logic_run=true this_run_counts_once=true run_count=6`。此运行器只使用调用方提供的运行总数，不会自动计数哪些计算或嵌套步骤算作运行，也不证明仓库已具备自托管 W 运行时。

其中 `(direct_logic_run && this_run_counts_once) && run_count_is_six` 表示：逻辑文本由运行时直接处理、当前执行计为一次，且调用方提供的总运行数为 6。

## 构建和运行

```sh
cmake -S tool -B /tmp/w-logic-build
cmake --build /tmp/w-logic-build
ctest --test-dir /tmp/w-logic-build --output-on-failure
/tmp/w-logic-build/logic_runner logic/hard-real-time/hard_real_time.logic runtime_is_w=true program_is_w=true direct_logic_run=true this_run_counts_once=true run_count=6
```

仓库中的 `logic_runner` 是 C 语言实现的逻辑表达式运行器，不是完整的 W 语言运行时。