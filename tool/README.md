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
named inputs shown in the hard-real-time example. Arithmetic files begin with
`calc` followed by an expression using numeric literals, unary `+`/`-`,
parentheses, and `+`, `-`, `*`, `/`. Multiplication and division take precedence
over addition and subtraction; arithmetic results use floating-point numbers.
For example:

```text
calc (12 + 8) * 3 / 2 - 5
```

The program prints the resulting number for arithmetic expressions and
`true`/`false` for boolean expressions. Division by zero, invalid syntax, and
file errors are reported to stderr with a non-zero exit status. Empty files
produce no output. This runtime does not execute native machine code embedded
in a `.logic` file and is not a general W runtime for `.w` files.
