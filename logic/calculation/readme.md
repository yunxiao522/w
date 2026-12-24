# 算术运算逻辑

`arithmetic.logic` 定义一次基于输入数据的四则运算：

```text
input left operator right
calculate left operator right
count 1
output result calculations
```

## 输入

- `left`：左操作数，须为有限数值。
- `operator`：运算符，支持 `+`、`-`、`*`、`/`。
- `right`：右操作数，须为有限数值。

除法的右操作数不能为零。输入缺失、格式无效、除数为零或结果溢出时，运行器会报错并以非零状态退出。

## 计算与输出

运行器根据运算符计算结果，并输出 `result` 和 `calculations`。每次成功执行记为一次计算；计数不跨次累计或持久化。

例如，输入 `left=12`、`operator=*`、`right=3` 时，输出为：

```text
result=36 calculations=1
```

## 运行

在仓库根目录构建运行器后执行：

```sh
cmake -S tool -B tool/build -DCMAKE_BUILD_TYPE=Release
cmake --build tool/build --config Release
./tool/build/tool logic/calculation/arithmetic.logic left=12 'operator=*' right=3
```

此文件由仓库中的 C `.logic` 运行器解释，不是 W 语言程序；该运行器也不提供实时或硬实时保证。更多构建和语法说明见 [tool/README.md](../../tool/README.md)。
