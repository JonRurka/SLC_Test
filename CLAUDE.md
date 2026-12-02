# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project Overview

C++17 integration/validation test suite (`SLC_Test`) that exercises the `slcompute` GPU compute library against GNU Scientific Library (GSL) as a CPU reference. Each SLCompute kernel result is compared element-wise to the equivalent GSL function output.

## Dependencies

Managed via **Conan 2** (`conanfile.py`):
- `gsl/2.7.1` — GNU Scientific Library (CPU reference)
- `slcompute/0.0.1` — custom Vulkan-backed compute library (must be in local Conan cache)

SLCompute source lives in the Conan cache at:
`/home/jon/.conan2/p/b/slcom0072a9b58e3ea/b/` (headers under `include/`, sources under `src/`)

## Build Workflow

Conan generates the CMake toolchain and presets into `build/Debug/` or `build/Release/`.

```bash
# Install dependencies (run once, or after conanfile changes)
conan install . --output-folder=build/Debug --build=missing -s build_type=Debug
conan install . --output-folder=build/Release --build=missing -s build_type=Release

# Configure
cmake --preset conan-debug     # or conan-release

# Build
cmake --build --preset conan-debug    # outputs to build/Debug/SLC_Test
cmake --build --preset conan-release  # outputs to build/Release/SLC_Test

# Run
./build/Debug/SLC_Test
```

Build uses `Unix Makefiles` with `-j24` parallelism.

## File Structure

```
include/
  slcompute_base.h      — aggregates all SLCompute public headers (single include point)
  Test.h                — abstract Test base class + do_test_N macros + utility statics
  Test_Driver.h         — test orchestrator (holds vector<unique_ptr<Test>>)
  Functionality_Tests.h — pool lifecycle / cross-pool tests
  Complex_Tests.h       — GPU kernel validation against GSL
  Utilities.h           — utility declarations (currently empty)
src/
  main.cpp              — entry point; calls Test_Driver::Global_Setup() + Run_Tests()
  Test.cpp              — Test static method implementations (RNG, comparison, logging)
  Test_Driver.cpp       — Global_Setup(), Run_Tests() implementations
  Functionality_Tests.cpp
  Complex_Tests.cpp
  Utilities.cpp         — empty
```

## Test Framework Architecture

```
Test (abstract base, Test.h/Test.cpp)
├── Functionality_Tests  — pool lifecycle, cross-pool operations (Static + Dynamic pools)
└── Complex_Tests        — parametrized GPU kernel vs. GSL verification
```

**Execution flow:**
```
Test_Driver::Global_Setup()
  → ProgramController::Enable(Programs::COMPLEX)   // must precede any Create()
  → SL_Complex_struct::Enable()                     // register complex datatype
  → Test::Init_RND()                                // seed RNG

Test_Driver::Run_Tests()
  for each test: Setup(settings) → Run() → Dispose()
```

`Test_Driver` has `TEST_SIZE = 1`; individual test classes use `test_size = 10`.

## SLCompute API Pattern

```cpp
// 1. Enable programs/datatypes (in Global_Setup, before any Create)
ProgramController::Enable(Programs::COMPLEX);
SL_Complex_struct::Enable();

// 2. Create instance + pool
auto program = ProgramController::Create(settings);
auto pool    = ProgramController::CreatePool(program, pool_settings);  // Static or Dynamic

// 3. Allocate GPU buffers
SL_Complex buf = pool->Get_Complex(cpu_vec);  // uploads data
SL_Float   fbuf = pool->Get_Float(cpu_vec);

// 4. Start (finalizes pipelines — must call before kernels)
ProgramController::Start(program);

// 5. Execute kernel
complex::slc_complex_add(res, a, b);
complex::slc_complex_add_real(res, a, b_float);

// 6. Read back
std::vector<Complex> result = pool->Extract_Complex(res);

// 7. Cleanup
ProgramController::DisposeProgram(program);
```

Headers: `SLC_Program.h`, `SLC_ComputePool.h`, `SLC_Structures.h`, `SLC_ComputePool_private.h`, `complex.h` — all aggregated in `slcompute_base.h`, all under the `SLCompute` namespace.

## Test Macros (Test.h)

`do_test_1` through `do_test_4` are defined in `Test.h` and form the core verification pattern. Each:
1. Calls the SLCompute GPU kernel with parameter buffers from `m_<type>[1..N]`
2. Extracts the result via `m_pool->_extract_(_res_)`
3. Loops over `test_size` elements calling the equivalent `gsl_<func>` on CPU-side data
4. Optionally converts the GSL result vector (e.g. `to_sl_complex_vec`) for comparison
5. Calls the equality checker and logs `slc_<func>: PASSED/FAILED`

**Convention:** index 0 of `m_complex`/`m_float` is always the result buffer; indices 1–4 are parameter buffers.

**Wrapping macros in `Complex_Tests.cpp`** bind the boilerplate (result buffer, extract method, conversion, comparator, print function) so call sites are concise:

```cpp
test_res_complex_2(complex_add, complex, complex)       // complex + complex → complex
test_res_complex_2(complex_add_real, complex, float)    // complex + float → complex
test_res_float_1(complex_abs, complex)                  // complex → float (no conversion needed)
```

**Known macro bugs in `Test.h`:**
- `do_test_3` (line 69): misplaced `)` in the GSL call — closes `gsl_##_func_` after the second argument; third argument is not passed correctly
- `do_test_4` (line 93): same parenthesis issue plus an extra stray `,` before the fourth argument

These macros will not compile if used with 3- or 4-parameter GSL functions.

## Deeper Analysis

- `SLCOMPUTE_ANALYSIS.md` — full SLCompute architecture (Vulkan engine, buffer system, GPGSL layer)
- `SLCOMPUTE_BUGS.md` — SLCompute bug catalog with fixes (BUG-1 through BUG-6)
