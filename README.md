# hif-backend

**hif-backend** provides `hif2verilog` and `hif2vhdl` — code generators that translate the HDL-Independent Format (HIF) back into Verilog and VHDL. A third generator, `hif2sc` (SystemC), is built automatically when a SystemC installation is detected, and skipped otherwise.

Part of the HIF project. See https://github.com/hif-project for the
complete list of repositories and tools.

![CI](https://github.com/hif-project/hif-backend/actions/workflows/ci.yml/badge.svg?branch=develop)

## Requirements

- Linux (primary platform, tested in CI); macOS also works, see [Building on macOS](#building-on-macos)
- CMake ≥ 3.20, a C++17 compiler (GCC or Clang)
- Poco libraries (Foundation, Util, XML), required by hif-core
- A build of [hif-core](https://github.com/hif-project/hif-core)
- (Optional) SystemC — only needed to enable `hif2sc`; if not found, `hif2sc` is silently disabled and `hif2verilog`/`hif2vhdl` build normally (not included in the commands below)
- (Optional) A sibling [hif-frontend](https://github.com/hif-project/hif-frontend) build (needs Flex and Bison) and Icarus Verilog (`iverilog`), to run all the tests
- (Optional) Doxygen for documentation (also needs git and network access, to download the theme)
- (Optional) clang-tidy for static analysis

On Ubuntu/Debian:

```sh
# Option 1: required packages only
sudo apt install build-essential cmake libpoco-dev

# Option 2: everything, including tests, documentation and static analysis
sudo apt install build-essential cmake libpoco-dev flex bison iverilog git doxygen clang-tidy
```

## Building

All commands below are run from the repository root. `hif-core` is expected as a sibling directory (`../hif-core`); build it first (no install needed):

```sh
cmake -B ../hif-core/build -S ../hif-core
cmake --build ../hif-core/build --parallel
```

Then build this repository:

```sh
cmake -B build
cmake --build build --parallel
```

If `hif-core` is somewhere else and not installed system-wide, point CMake at its headers and library:

```sh
cmake -B build -DHIF_INCLUDE_DIR=/path/to/hif-core/include -DHIF_LIBRARY=/path/to/hif-core/build/libhif.so
```

## Running tests

```sh
ctest --test-dir build --output-on-failure
```

Some tests need a sibling `hif-frontend` build (`../hif-frontend/build`) and/or `iverilog`; they are skipped if these are not found — check the CMake configure output for "not found" lines. After installing or building them, run `cmake -B build` again.

## Code analysis

The clang-tidy targets exist only if `clang-tidy` is installed. clang-tidy also needs the compilation database, which this repository does not generate by default, so configure with it enabled first:

```sh
cmake -B build -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
cmake --build build --parallel
```

Then:

```sh
cmake --build build --target backend_clang_tidy       # report
cmake --build build --target backend_clang_tidy_fix   # apply automatic fixes
```

To save the report, or to check a single file:

```sh
cmake --build build --target backend_clang_tidy > build/tidy-report.txt 2>&1
clang-tidy -p build src/hif2verilog/hif2verilog.cpp
```

`backend_clang_tidy_fix` rewrites the sources, even where there are compiler errors: commit your work first and review the diff afterwards.

## Documentation

If Doxygen is available:

```sh
cmake --build build --target backend_documentation
```

## Building on macOS

Tested on Apple Silicon with AppleClang (Xcode Command Line Tools) and Homebrew. The steps are the same as on Linux, with these differences.

Install the dependencies with Homebrew:

```sh
# Option 1: required packages only
brew install cmake poco

# Option 2: everything, including tests, documentation and static analysis
brew install cmake poco bison flex icarus-verilog doxygen graphviz llvm
```

Build `hif-core` first, as described in its README (section "Building on macOS"). To run all the tests, also build `hif-frontend` as a sibling, as described in its README (section "Building on macOS").

The `hif-core` headers need C++17, and AppleClang defaults to an older standard (errors such as `no template named 'is_integral_v' in namespace 'std'`). Pass `-DCMAKE_CXX_STANDARD=17`. GCC on Linux already defaults to C++17.

```sh
cmake -B build -DCMAKE_CXX_STANDARD=17
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

Without SystemC, the configure output shows `SystemC not found: the hif2sc backend will be disabled.`: `hif2verilog` and `hif2vhdl` build normally.

If `hif-core` is not a sibling directory, the library is `libhif.dylib` instead of `libhif.so`:

```sh
cmake -B build -DCMAKE_CXX_STANDARD=17 -DHIF_INCLUDE_DIR=/path/to/hif-core/include -DHIF_LIBRARY=/path/to/hif-core/build/libhif.dylib
```

For the clang-tidy targets, put Homebrew's `llvm` at the end of the `PATH` before configuring (`export PATH="$PATH:$(brew --prefix llvm)/bin"`), as in the `hif-core` README.

`libhif.dylib` is a shared library: `hif2verilog` and `hif2vhdl` load it at every run, so rebuilding `hif-core` changes their behaviour without rebuilding this repository.

## License

BSD 2-Clause. See [LICENSE.md](LICENSE.md).
