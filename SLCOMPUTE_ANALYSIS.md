# SLCompute — Deep Architecture Analysis

Source: `/home/jon/.conan2/p/b/slcom0072a9b58e3ea/b/`

---

## Layer Architecture

The library is a five-tier stack. From top to bottom:

```
Tier 1  slcompute.h              — build-info probe only (not the compute API)
Tier 2  SLCompute namespace      — GPGSL domain layer (ProgramController, ComputePool, typed handles)
Tier 3  DynamicCompute::Compute  — abstract interfaces (IComputeController/Program/Buffer + pimpl wrappers)
Tier 4  DynamicCompute::Compute::VK — Vulkan backend (ComputeEngine, ComputeContext, ComputeProgram, etc.)
Tier 5  Vulkan utilities         — VMA setup, Vulkan helper functions (vulkan_utils.h/.cpp)
```

### Key files by tier

| File | Role |
|---|---|
| `slcompute.h/.cpp` | `slcompute()` build probe; `slcompute_print_vector()`. Not compute work. |
| `GPGSL_Structures.h` | `SL_Float`, `SL_Complex`, `SL_Strided_Buffer` handle types |
| `GPGSL_func_ids.h` | Program IDs (0=utilities, 1=complex) and function IDs |
| `GPGSL_Program.h/.cpp` | `ProgramController` — top-level lifecycle and dispatch |
| `GPGSL_ComputePool_private.h/.cpp` | Per-pool buffer management, typed allocation, Extract |
| `Resources/binary_resources.hpp` | **All SPIR-V is embedded here** — no `.spv`/`.glsl` files on disk |
| `Compute/ComputeInterface.h/.cpp` | Backend selector factory (Vulkan is the only active backend) |
| `Compute/IComputeController/Program/Buffer` | Pimpl wrappers over virtual private implementations |
| `Vulkan/ComputeEngine_VK.h/.cpp` | `VkInstance`, `ComputeContext`, `ComputeProgram`, `ComputeKernel`, `ComputeBuffer` |
| `Vulkan/ComputeController/Program/Buffer_VK` | Vulkan implementations of the abstract interfaces |
| `Vulkan/vulkan_utils.h/.cpp` | VMA setup, `CopyBuffer`, shader module creation, all Vk helper fns |
| `bimap.h` | Bidirectional map (`Programs enum ↔ string name`) |
| `Logger.h/.cpp` | Thread-safe printf-style logger; `LogFatal` calls `assert(false)` |

---

## Public API Lifecycle

```
ProgramController::Enable(Programs::COMPLEX)   // mark program for loading
SL_Complex_struct::Enable()                    // register float stride=1 and complex stride=2 types
ProgramController::Create(settings)            // → Initialize():
                                               //     selects Vulkan device (hard-coded index 1)
                                               //     creates IComputeController → ComputeController_VK
                                               //     loads embedded SPIR-V from binary_resources.hpp
                                               //     builds IComputeProgram for each enabled program
ProgramController::CreatePool(program, settings)  // → ComputePool_private(x_size elements)
pool->Get_Complex(data)                           // allocates VkBuffer pair (device-local + staging)
ProgramController::Start(program)              // → initialize_buffers() → Finalize()
                                               //     allocates shared control/settings/result/param VkBuffers
                                               //     triggers vkCreateComputePipelines for all kernels
complex::slc_complex_add(res, a, b)            // → ProgramController::Execute(...)
pool->Extract_Complex(res)                     // → CopyBuffer device→staging → vkMapMemory → memcpy
ProgramController::DisposeProgram(program)     // destroys all Vulkan resources
```

---

## Vulkan Engine Internals

### Instance (`ComputeEngine_VK`)

All engine state is static — `ComputeEngine` is a singleton:

- API version: `VK_API_VERSION_1_3`, app/engine name: `"SLCompute_VK"`
- `FORCE_VALIDATION_LAYERS = true` (compile-time constant) — validation is **always on**, including Release builds
- Validation layer: `VK_LAYER_KHRONOS_validation`
- Instance extensions: `VK_KHR_EXTERNAL_MEMORY_CAPABILITIES`, `VK_KHR_EXTERNAL_SEMAPHORE_CAPABILITIES`, `VK_EXT_DEBUG_UTILS`
- Debug messenger captures VERBOSE+WARNING+ERROR across GENERAL, VALIDATION, PERFORMANCE message types
- Static fields: `mExtensions`, `mInstance`, `mDebugMessenger`, `mInitialized`, `mContexts`

### Device Selection (`Initialize()`)

`GetSupportedDevices_Vulkan` creates a temporary `VkInstance`, enumerates physical devices, and returns `Vulkan_Device_Info` structs. Device suitability requires only that compute + transfer queue families are present (no extension requirements). Then `devices[1]` is **hard-coded** as the selected device — an out-of-bounds crash on single-GPU systems.

### Device (`ComputeContext`)

- Physical device matched by `deviceProperties.deviceID == device.Device_ID`
- Queue family selection: prefers separate compute-only + transfer-only families; falls back to a combined family
- Graphics support: disabled (`IncludeGraphics = false` compile-time constant)
- Device extensions requested: `VK_KHR_EXTERNAL_MEMORY`, `VK_KHR_EXTERNAL_SEMAPHORE`, platform fd/Win32 variants
- `VkPhysicalDeviceFeatures{}` — empty struct, no optional features enabled
- One `VkFence` (`mWaitFence`) created at device init and **reused for all synchronization** across all kernels and transfers
- One compute command pool + one compute command buffer (`mComputeCmdBuffer`)
- One transfer command pool + one transfer command buffer (`mTransferCmdBuffer`)

### Memory Management (VMA)

Allocator: **Vulkan Memory Allocator** (`vk_mem_alloc.h`). `VMA_IMPLEMENTATION` is in `vulkan_utils.cpp`. The `vma_allocator` is a file-scoped global; `Create_VMA_Allocator` is called once per device.

Every logical `ComputeBuffer` has **two persistent VkBuffer allocations**:

| Buffer | Usage flags | VMA memory preference |
|---|---|---|
| `mBuffer` (device-local) | `STORAGE_BUFFER \| transfer_flag` | `AUTO_PREFER_DEVICE`, `DEVICE_LOCAL` |
| `stagingBuffer` (host-visible) | `TRANSFER_DST \| stage_transfer_flag` | `AUTO_PREFER_HOST`, `HOST_VISIBLE \| HOST_COHERENT` |

The staging buffer is **not transient** — it is allocated at construction and lives for the buffer's lifetime. This doubles memory usage but avoids per-operation allocation cost.

Transfer direction flags (`READ`/`Write`/`Read_Write`) determine which of the two Vk buffers gets DST vs SRC usage flags.

#### SetData path
`FlushToBuffer` → `vmaMapMemory` / `memcpy` / `vmaUnmapMemory` on staging → `CopyBuffer` via transfer command buffer + fence wait.

#### GetData / Extract path
`CopyBuffer` from device buffer to staging (transfer queue + fence) → `vmaMapMemory` on staging → `memcpy` to output → `vmaUnmapMemory`. Fully synchronous.

### Shader / Pipeline Management

**All SPIR-V is embedded in `binary_resources.hpp`** as compile-time `std::vector<uint8_t>` literals. The two programs are `"complex"` and `"utilities"`. No `.glsl`, `.comp`, or `.spv` files exist on disk.

`Shader_Binaries::Init()` lazily populates a static `unordered_map<string, vector<uint8_t>>` with the program binaries.

**Pipeline build sequence:**
1. `CreateProgram(name, data)` → `IComputeProgram::Build()` → `ComputeProgram_VK::BuildProgramFromBinary()`
2. `vkCreateShaderModule` from the embedded SPIR-V bytes → stored as `mProgramModule`
3. `Start()` → `Finalize()` → `FinishBuild()` → `ComputeProgram::Buildkernels()` → `ComputeKernel::BuildKernel()`:
   - `createDescriptorSetLayout`: one layout per kernel; all bound buffers → `STORAGE_BUFFER` at sequential binding indices 0…N-1
   - `createComputePipeline`: `vkCreateComputePipelines` with `VK_NULL_HANDLE` pipeline cache (no caching)
   - `createDescriptorSets`: `VkDescriptorPool` with maxSets=2, one `VkDescriptorSet` allocated per kernel
   - `vkDestroyShaderModule` immediately after pipeline creation; **`mProgramModule` is not nullified** — double-free if `Buildkernels()` is ever called twice
4. 100 `VkSemaphore` objects pre-created per kernel for `ExecuteBatch`

**Shared buffer layout bound to every program kernel at slots 0–6:**
- Slot 0: `control_in` — `uvec4[elements]`, read-only
- Slot 1: `settings_buffer` — `fvec4(func_id, num_elements, 0, 0)`, read-only
- Slot 2: `m_result_buffer` — read-write result
- Slots 3–6: `m_param_buffers[0..3]` — four read-write parameter buffers

### Command Recording and Submission

**Single command buffer per queue type** — there is one `mComputeCmdBuffer` and one `mTransferCmdBuffer` on `ComputeContext`. All kernels and all buffer operations share these. This is **not thread-safe**.

**Transfer (`CopyBuffer`):**
- `beginSingleTimeCommands` with `ONE_TIME_SUBMIT_BIT`
- Submit to transfer queue → wait on `mWaitFence` → reset fence
- **No `vkCmdPipelineBarrier` calls anywhere in the codebase.** Ordering between compute dispatches and subsequent transfers relies solely on fence waits and `vkQueueWaitIdle`.

**Compute dispatch (`ComputeKernel::Execute`):**
- `vkCmdBindPipeline` → `vkCmdBindDescriptorSets` → `vkCmdDispatch`
- Submit to compute queue with `mWaitFence` (same fence as transfers)
- `vkQueueWaitIdle` (guarded by `WAIT_IDLE == 1`, which is 1) + `vkWaitForFences` + `vkResetFences`
- The double-wait (`vkQueueWaitIdle` + `vkWaitForFences`) is redundant but harmless

**Work group dispatch size mismatch:**
- GPGSL layer divides element count by `WORKGROUP_SIZE_X = 64`
- `ComputeKernel::mWorkGroupSize` defaults to 16 in all three dimensions
- Effective grid = `ceil(((elements / 64) + 1) / 16)` — likely underestimates workgroups needed for most element counts

**`ExecuteBatch` semaphore chain:**
- Builds a serial semaphore chain over multiple command buffer submissions
- Semaphores are popped from `mAvailable_Semaphore` (pre-created pool of 100) and **never returned** — resource leak per batch; UB after 100 batches

---

## Buffer System Internals

Full handle chain from user code to raw Vulkan:

```
SL_Float / SL_Complex   (SL_Strided_Buffer_struct*)
  → ComputePool_private::m_pool_buffers[handle].comp_buffer  (IComputeBuffer*)
    → IComputeBuffer::p_inst                                   (IComputeBuffer_private*)
      → ComputeBuffer_VK::m_buffer                             (ComputeBuffer*)
        → ComputeBuffer::mBuffer                               (VkBuffer, device-local)
        → ComputeBuffer::stagingBuffer                         (VkBuffer, host-visible)
```

### `SL_Strided_Buffer_struct`

- `handle` — auto-incremented `uint32_t` ID; registered in static `s_buffer_instances` map for reverse lookup
- `stride` — element width in floats (1 for `SL_Float`, 2 for `SL_Complex`)
- `pool` — raw `void*` to owning `ComputePool_private*`
- `source` — raw `void*` to CPU upload data (vestigial — the upload path is commented out)
- `id` field — always 0 (vestigial)
- **`s_buffer_instances` and `next_id` are static with no mutex** — concurrent buffer creation/destruction is a data race

### `ComputePool_private`

- Owns a fixed element count (`m_elements = x_size`; y/z pool dimensions ignored)
- `m_pool_buffers: unordered_map<BufferInstance, sl_buffer>` — owns all allocated buffers
- Buffer byte size: `m_elements * stride * sizeof(float)`
- **Pool type (Static/Dynamic) is accepted in settings but there is no behavioral difference** — both paths produce identical `ComputePool_private` instances

### Cross-Pool Operations

The GPGSL `Execute()` function asserts that all parameter buffer pools and the result buffer pool share the same `ProgramInstance`:

```cpp
SL_ASSERT(p_comp_pool->ProgramInstance() == m_prog_inst,
          "All buffer pools must belong to the same program");
```

Cross-pool operations are **entirely blocked** at this assertion.

However, the pool pointer is derived from `res` (the result buffer) rather than from each `p` (parameter buffer) in the loop, so the check itself is broken — see BUG-8.

### `Test_Buffer_Engine`

A raw round-trip test: creates a temporary `ComputeBuffer` of `elem` floats, writes sequential values 1..elem via `SetData`, reads back via `GetData`, prints results, disposes. Bypasses all GPGSL layers — exercises only `ComputeBuffer_VK::SetData`/`GetData` directly.

---

## Known Bugs and Design Issues

### Critical bugs

**BUG-1: Missing compute dispatch in `Execute(p_id, f_id, res, params)`** (`GPGSL_Program.cpp`):
The main GPGSL execution path copies param data into shared parameter buffers and writes settings, but **never calls `RunKernel`**. All `slc_complex_add/sub/mul/div` calls are GPU no-ops. The `RunKernel` call exists only in a lower-level `Execute(string, x, y, z)` overload that the GPGSL path never reaches.

**BUG-2: Hard-coded device index 1** (`GPGSL_Program.cpp`):
`devices[1]` is selected unconditionally. Single-GPU systems crash with an out-of-bounds access.

**BUG-3: Infinite loop in `findMemoryType`** (`vulkan_utils.cpp`):
Loop condition is `memProperties.memoryTypeCount` (a constant non-zero value) instead of `i < memProperties.memoryTypeCount`. If no suitable type is found, the loop never terminates. The `throw` at the end is unreachable. In practice a suitable type is usually found first so the `return` breaks the loop.

**BUG-4: External buffer path leaves `mBuffer` uninitialized** (`ComputeEngine_VK.cpp`):
When `external = true`, the device-local `mBuffer` VkBuffer is never created. Any subsequent `CopyBuffer` to/from `mBuffer` uses an uninitialized handle.

**BUG-5: Semaphore leak in `ExecuteBatch`** (`ComputeEngine_VK.cpp`):
Semaphores are popped from `mAvailable_Semaphore` and never returned. After 100 batch invocations the pool is empty and `.front()` on an empty queue is UB.

**BUG-6: `IComputeBuffer_private` (ComputeBuffer_VK) is never `delete`d in `Destroy_Buffer`**:
Only the `IComputeBuffer` wrapper is deleted; the `ComputeBuffer_VK` instance pointed to by `p_inst` leaks.

**BUG-7: Pool `pool_num` double-increment in `CreatePool`** (`GPGSL_Program.cpp`):
`pool_id = pool_num++` increments, then `m_pools[pool_num++] = inst` increments again. Each pool creation wastes an ID; pool ID and map key are mismatched by 1.

**BUG-8: Wrong pool pointer in param loop** (`GPGSL_Program.cpp`):
`ComputePool_private* p_comp_pool = static_cast<ComputePool_private*>(res->Pool())` uses `res` (the result buffer) instead of `p` (the current parameter buffer). Cross-pool parameter detection always checks the result pool, never the actual parameter pool.

**BUG-9: `mProgramModule` not nullified after `vkDestroyShaderModule`** (`ComputeEngine_VK.cpp`):
`Buildkernels()` destroys the shader module but leaves `mProgramModule` pointing at the freed handle. If `Buildkernels()` is ever called a second time, the module is destroyed again (double-free / UB).

**BUG-10: Inverted queue-wait logic in `CopyTo`** (`ComputeEngine_VK.cpp`):
The cross-buffer copy waits on both transfer queues only when they are **different** queues. It should wait (or use a barrier) before initiating the copy to ensure prior work has completed — the current logic does the opposite of what is needed.

**BUG-11: `vkMapMemory` result unchecked before `memcpy`** (`ComputeEngine_VK.cpp`):
`GetData` maps the staging buffer and immediately dereferences the mapped pointer without verifying the `VkResult`. If the map fails, `maped_data` is uninitialized and the subsequent `memcpy` is UB.

### Design gaps

- **No pipeline barriers**: `vkCmdPipelineBarrier` is absent. Cross-queue ordering between compute dispatch and transfer readback is not spec-compliant; correctness depends on the serial fence-wait pattern currently used.
- **`VK_SHARING_MODE_CONCURRENT` overuse**: All buffers use concurrent sharing across all queue families. `EXCLUSIVE` with explicit ownership transfer barriers would be more efficient.
- **`VMA_ALLOCATOR_CREATE_KHR_EXTERNAL_MEMORY_WIN32_BIT` on Linux**: Set unconditionally in `Create_VMA_Allocator` regardless of platform.
- **VMA version mismatch**: VMA configured at `VK_API_VERSION_1_2` while the instance is created at `1_3`.
- **No pipeline cache**: `vkCreateComputePipelines` called with `VK_NULL_HANDLE` cache on every `Start()`.
- **`FORCE_VALIDATION_LAYERS = true` always on**: Validation layers impose measurable overhead in Release builds.
- **`GPGSL_ComputePool.cpp` is empty**: The public `ComputePool` class has no implementation.
- **Commented-out pool initialization**: Large sections of `GPGSL_ComputePool_private.cpp` including `Flush_Float`, `Flush_Complex`, `run_utilities_function`, and the entire `load_source_data` path are commented out. Data loading from `Get_Float/Complex(data)` does not upload the CPU data to the GPU.
- **`glm_inc.h` missing `GLM_FORCE_DEFAULT_ALIGNED_GENTYPES`**: `glm::fvec4` values copied into storage buffers may not be 16-byte aligned, which is required by the Vulkan spec for `vec4` types in shader storage blocks.
- **`s_buffer_instances` and `next_id` have no mutex**: Concurrent buffer creation/destruction races on the global static maps in `SL_Strided_Buffer_struct`.
- **`pool_num` counter in `ProgramController` has no mutex**: Concurrent `CreatePool` calls will race.
- **`SL_Strided_Buffer_struct::id` and `source` fields are vestigial**: `id` is always 0; `source` stores the CPU data pointer but it is never used (the upload code is commented out).
- **Pool y/z dimensions ignored**: `ComputePool_private` accepts `sx, sy, sz` but only `sx` is used (`m_elements = sx`).
- **No error handling for Vulkan calls**: Most `vkCreate*` return values are ignored throughout the Vulkan backend.
- **Hardcoded workgroup size**: `DEFAULT_WORK_GROUP_SIZE = 16` with no query of device limits or occupancy tuning.

---

## `bimap.h` utility

`BiMap<K,V>`: bidirectional map over two `std::map` instances. O(log n) lookup in both directions. `insert` enforces bijectivity (returns false if key or value already exists). `erase_by_key` removes both sides atomically; there is no `erase_by_value`. Used as `m_program_name_map` mapping `Programs enum ↔ string name`.

---

## Logger

Singleton (`static m_logger`). Mutex-protected. Variadic printf-style methods: `Log`, `LogWarning`, `LogError`, `LogFatal`. `LogFatal` calls `assert(false)` after logging. `m_direct = true` by default — every log call immediately flushes via `printf`. `m_crash_on_error` and `m_crash_on_warning` flags available. `SL_ASSERT(cond, msg)` macro calls `LogFatal` then `assert`.

---

## Summary

SLCompute wraps Vulkan compute into a typed, pool-based domain API. The Vulkan foundation is functional (VMA allocation, SPIR-V loading, descriptor sets, compute pipelines) but has several critical correctness bugs — most notably that the GPGSL-level `Execute` path never dispatches GPU work (BUG-1), the device selection index is hard-coded to 1 (BUG-2), and there are no pipeline barriers anywhere (design gap). The existing `Test_Buffer_Engine` test bypasses the GPGSL layer entirely and only validates the raw VK buffer round-trip, which is why it appears to work despite BUG-1.
