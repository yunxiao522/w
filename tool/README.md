# Native C build

This directory builds a small C runtime for boolean and arithmetic `.logic`
expressions. The generated machine code is platform-specific; build it on each
target platform or use a matching cross-compilation toolchain.

## Build and test

Requires CMake 3.16 or newer and a C11 compiler.

```sh
cmake -S tool -B tool/build -DCMAKE_BUILD_TYPE=Release
cmake --build tool/build --config Release
ctest --test-dir tool/build --build-config Release --output-on-failure
```

## Run

On Linux or macOS:

```sh
./tool/build/tool logic/hard-real-time/hard_real_time.logic
```

On Windows with a Visual Studio generator:

```powershell
.\tool\build\Release\tool.exe logic\hard-real-time\hard_real_time.logic
```

Boolean files may use `true`, `false`, `!`, `&&`, `||`, parentheses, and the
named inputs shown in the hard-real-time example. The arithmetic calculator file declares its operands, a per-run count, and
output fields:

```text
input left operator right
calculate left operator right
count 1
output result calculations
```

Pass numeric operands and one of `+`, `-`, `*`, `/` through named inputs:

```sh
./tool/build/tool logic/calculation/arithmetic.logic left=12 'operator=*' right=3
```

This prints `result=36 calculations=1`. The count is declared by the text and
applies to each successful run; it is not a cumulative count persisted across
executions.

The direct calculation-value deduplicator accepts a comma-separated list of
finite numbers and preserves the first occurrence of each numeric value:

```sh
./tool/build/tool logic/calculation/de-weight.logic \
    calculation_values=12,36,12,0,-0,36
```

This prints `unique_values=[12,36,0] unique_count=3`. An empty value list is
valid and produces `unique_values=[] unique_count=0`.

## Compile course logic to a native program

`course_compiler` is a small C bootstrap compiler for the fixed
`logic/calculation/course.logic` flow. It validates the constant-value process
and invokes the C compiler selected by CMake to build a native executable:

```sh
./tool/build/course_compiler logic/calculation/course.logic -o tool/build/course-run
./tool/build/course-run
```

The generated process does not run the previous counter, timing, or formula
logic; it prints exactly `value=1`. The program accepts no arguments and
reports `status=error` on stderr if any are supplied. The compiler supports
this fixed logic form only; it is not a general W compiler.

`logic/calculation/state.logic` performs one iteration per successful run.
The input data is stored in separate `left` and `right` states. A nested
calculation state produces `calculation_result`, and the containing process
state emits the same value as `run_result`. Each successful run produces two
results; no aggregate state count is emitted. `count` carries
the calculation measurement state: it starts at four when no saved count
exists and must be positive to run. Each run immediately decrements and
persists it; calculation never increases the count. Zero rejects execution. A later calculation failure still
consumes the count, records the attempted inputs, and preserves the previous
calculation results. The
persistent `calculations` counter increases once for every admitted run,
including a calculation that later fails; exhausted runs change neither
counter.
The state snapshot records `iterations=1`. Calculation runs directly on its
inputs and may fail (for example, division by zero); failures are reported,
produce no success output. Inputs are used directly without a health-threshold
comparison. The state atomically stores the latest snapshot beside the logic
file. This state execution is provided by the C logic runner; it does not
imply that a W language runtime exists.

Arithmetic expressions begin with `calc` and use numeric literals, unary
`+`/`-`, parentheses, and `+`, `-`, `*`, `/`. Multiplication and division take
precedence over addition and subtraction; arithmetic results use
floating-point numbers. For example:

```text
calc (12 + 8) * 3 / 2 - 5
```

The program prints the result and calculation count for arithmetic expressions,
and `true`/`false` for boolean expressions. Division by zero, invalid syntax,
missing inputs, and file errors are reported to stderr with a non-zero exit
status. Empty files produce no output. This runtime does not execute native
machine code embedded in a `.logic` file and is not a general W runtime for
`.w` files.
