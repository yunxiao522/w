# Native C build

This directory builds a small C runtime for the boolean `.logic` expression
subset documented in the root README. The generated machine code is
platform-specific; build it on each target platform or use a matching
cross-compilation toolchain.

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

The program reads one file containing a boolean expression and prints `true` or
`false`. Invalid syntax and file errors are reported to stderr with a non-zero
exit status. This runtime does not execute native machine code embedded in a
`.logic` file and is not a general W runtime for `.w` files.
