# SLCompute — Known Bugs

Source version: Debug build (`slcom57891d6caaa5a`, `SLC_*` API).  
All file paths are relative to `/home/jon/.conan2/p/b/slcom57891d6caaa5a/b/`.

---

## BUG-1 — VMA staging buffer not marked mappable (crash in Debug)

**File:** `src/Compute/Vulkan/ComputeEngine_VK.cpp:1113–1129`  
**Severity:** Fatal in Debug builds. Silent in Release (assertion compiled out).

### What happens

The staging buffer is allocated with `VmaAllocationCreateFlags = 0`:

```cpp
Utilities::CreateBuffer(
    *mPhysicalDevice, *mLogicalDevice,
    mSize,
    VK_BUFFER_USAGE_TRANSFER_DST_BIT | mStage_transfer_flag,
    VK_SHARING_MODE_CONCURRENT,
    false,
    (VkBufferCreateFlags)0,
    (VmaAllocationCreateFlags)0,          // ← missing HOST_ACCESS flag
    VMA_MEMORY_USAGE_AUTO_PREFER_HOST,
    VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
    mAllQueueFamilies,
    stagingBuffer, stagingBufferMemory, stagingBufferAllocation
);
```

VMA 3.x (this codebase uses **v3.2.1**) requires that any allocation passed to `vmaMapMemory` must be created with one of:

- `VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT` — for CPU→GPU upload (memcpy)
- `VMA_ALLOCATION_CREATE_HOST_ACCESS_RANDOM_BIT` — for arbitrary CPU read/write

Without either flag, `FLAG_MAPPING_ALLOWED` is never set on the `VmaAllocation_T` object at construction. When `vmaMapMemory` is later called (via `FlushToBuffer` in `SetData`, or directly in `GetData`), it hits this assertion in `vk_mem_alloc.h:11058`:

```cpp
void VmaAllocation_T::BlockAllocMap() {
    VMA_ASSERT(IsMappingAllowed() &&
        "Mapping is not allowed on this allocation! "
        "Please use one of the new VMA_ALLOCATION_CREATE_HOST_ACCESS_* flags...");
    ...
}
```

`VMA_ASSERT` expands to `assert()` in Debug and to nothing when `NDEBUG` is defined (Release). This is why Debug crashes and Release does not — the underlying memory is HOST_VISIBLE in both cases, so the actual Vulkan mapping would succeed; VMA's own guard is what aborts.

### Call path

```
Test_Buffer_Engine / SetData
  → ComputeBuffer::SetData(src, 0, size)
    → Utilities::FlushToBuffer(..., stagingBufferAllocation, ...)
        → vmaMapMemory(...)
            → VmaAllocation_T::BlockAllocMap()
                → VMA_ASSERT(IsMappingAllowed())   ← SIGABRT
```

### Fix

Add `VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT` to the staging buffer's `vma_flags`. Because the staging buffer is also read back during `GetData`, `VMA_ALLOCATION_CREATE_HOST_ACCESS_RANDOM_BIT` is the more correct choice:

```cpp
VMA_ALLOCATION_CREATE_HOST_ACCESS_RANDOM_BIT,  // was: (VmaAllocationCreateFlags)0
VMA_MEMORY_USAGE_AUTO_PREFER_HOST,
```

---

## BUG-2 — Hard-coded device index 1

**File:** `src/SLC_Program.cpp:306`  
**Severity:** Fatal crash on single-GPU systems. Wrong device on systems with more than two GPUs.

### What happens

After enumerating physical devices, the second device in the list is selected unconditionally:

```cpp
std::vector<Vulkan_Device_Info> devices = ComputeInterface::GetSupportedDevices_Vulkan();
// ...
Vulkan_Device_Info device = devices[1];   // ← hard-coded index
```

If the system has only one GPU, `devices[1]` is an out-of-bounds access on a `std::vector`, resulting in undefined behaviour (typically a crash or returning garbage data). If a future system has three or more GPUs, the index may also select the wrong device.

The `GetSupportedDevices_Vulkan` function creates a temporary `VkInstance` solely to enumerate devices, so the returned list order depends on the Vulkan driver's enumeration order, which is not guaranteed to be stable across driver updates.

The runtime log before the crash confirms two devices are present and shows which is at index 1:

```
DEBUG::ProgramController: Get Compute Devices: 2
DEBUG::ProgramController:     Found: Intel(R) Graphics (ARL)       ← index 0
DEBUG::ProgramController:     Found: NVIDIA GeForce RTX 5080 Laptop GPU  ← index 1
DEBUG::ProgramController: Selected compute device: NVIDIA GeForce RTX 5080 Laptop GPU
```

This only works by coincidence on this machine.

### Fix

Replace the hard-coded index with a selection policy. The most direct option is to prefer a discrete GPU over an integrated GPU:

```cpp
Vulkan_Device_Info device = devices[0]; // default fallback
for (const auto& d : devices) {
    if (d.DeviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU) {
        device = d;
        break;
    }
}
```

Alternatively, expose a `ProgramSettings::device_index` or `device_name` field so the caller can select the device explicitly.

---

## BUG-3 — Infinite loop in `findMemoryType`

**File:** `src/Compute/Vulkan/vulkan_utils.cpp:717`  
**Severity:** Infinite loop / process hang if no suitable memory type is found before all types are exhausted.

### What happens

The loop condition uses the constant `memProperties.memoryTypeCount` instead of comparing `i` against it:

```cpp
uint32_t Utilities::findMemoryType(VkPhysicalDevice& physicalDevice, uint32_t typeFilter, VkMemoryPropertyFlags properties)
{
    VkPhysicalDeviceMemoryProperties memProperties;
    vkGetPhysicalDeviceMemoryProperties(physicalDevice, &memProperties);

    for (uint32_t i = 0; memProperties.memoryTypeCount; i++) {   // ← bug: should be i < memProperties.memoryTypeCount
        if (typeFilter & (1 << i) &&
            (memProperties.memoryTypes[i].propertyFlags & properties) == properties) {
            return i;
        }
    }

    throw std::runtime_error("Failed to find suitable memory type!");
}
```

`memProperties.memoryTypeCount` is a non-zero constant (typically 11–16 on NVIDIA hardware). Using it directly as the loop condition means it always evaluates to `true`, so the loop never terminates through the condition — it only exits via the `return i` inside. The `throw` at the end is unreachable.

In practice, a compatible memory type is always found before `i` goes out of bounds, so this does not currently crash. However, if `typeFilter` and `properties` are ever used to request an impossible combination (no matching memory type exists), the loop increments `i` past `memoryTypeCount`, reads out-of-bounds memory from `memProperties.memoryTypes[]`, and loops indefinitely.

Note: `findMemoryType` is not used in the main buffer allocation path (which uses VMA). It is called by `CreateImage` (`vulkan_utils.cpp:700`), so it only triggers for image allocations.

### Fix

```cpp
for (uint32_t i = 0; i < memProperties.memoryTypeCount; i++) {
```

---

## BUG-4 — External buffer path leaves `mBuffer` uninitialized

**File:** `src/Compute/Vulkan/ComputeEngine_VK.cpp:1058–1131`  
**Severity:** Use of uninitialized `VkBuffer` handle. Any subsequent `CopyBuffer`, `SetData`, or `GetData` call on an external buffer will pass garbage to Vulkan.

### What happens

`ComputeBuffer`'s constructor branches on the `external` parameter. The non-external path (the normal case) allocates `mBuffer` with VMA. The external path is entirely commented-out dead code:

```cpp
if (external) {
    // All of this is commented out:
    // m_gl_vk_buffer.bufVk = alloc->createBuffer(...)
    // mBuffer = m_gl_vk_buffer.bufVk.buffer
    // initExternalCopy()
}
else {
    Utilities::CreateBuffer(..., mBuffer, mBufferMemory, mBufferAllocation);
}

// Staging buffer is always created unconditionally below — even for external.
Utilities::CreateBuffer(..., stagingBuffer, stagingBufferMemory, stagingBufferAllocation);
```

When `external = true`, the `if` block executes but does nothing (all code inside is in `/* */` comments), so `mBuffer` retains its default-initialized value — a null or garbage `VkBuffer` handle. The staging buffer is created normally. Any call that uses `mBuffer` (such as `CopyBuffer` from staging to device) passes this invalid handle to Vulkan, which is undefined behaviour and will typically produce a validation error or a GPU fault.

The `initExternalCopy()` method itself is guarded by `#ifdef EXTERNAL_BUFFERS` which is never defined, making external buffer support entirely non-functional.

### Current exposure

`ComputeContext::CreateBuffer` passes `external = false` in all calls from the current GPGSL/SLC layer, so this path is not currently reachable through normal use. It becomes a live bug the moment any caller passes `external = true`.

### Fix

Either remove the `external` parameter and all associated dead code until the feature is ready to be implemented, or add an assertion that aborts early:

```cpp
if (external) {
    SL_ASSERT(false, "External buffer support is not implemented.");
}
```

---

## BUG-5 — Semaphore leak in `ExecuteBatch`

**File:** `src/Compute/Vulkan/ComputeEngine_VK.cpp:838–841`  
**Severity:** Resource leak leading to undefined behaviour (empty-queue `front()`) after 100 `ExecuteBatch` calls.

### What happens

`ExecuteBatch` builds a semaphore chain for sequential dispatch. For each invocation it pops `num` semaphores from `mAvailable_Semaphore` (pre-filled with 100 `VkSemaphore` objects at kernel build time):

```cpp
std::vector<VkSemaphore> semaphores;
for (int i = 0; i < num; i++) {
    semaphores.push_back(mAvailable_Semaphore.front());
    mAvailable_Semaphore.pop();                           // ← never returned
}
```

The popped semaphores are submitted to the queue and waited on, but they are never pushed back into `mAvailable_Semaphore` after the batch completes. Each `ExecuteBatch` call with `num = N` permanently drains N semaphores from the pool.

After 100 total semaphores have been consumed (e.g., 100 calls with `num = 1`, or one call with `num = 100`), `mAvailable_Semaphore` is empty. The next call to `mAvailable_Semaphore.front()` on an empty `std::queue` is undefined behaviour — typically a crash or memory corruption.

Additionally, the function contains a dead second `return 0` statement at line 904 (after the first `return 0` at line 902), which is unreachable but harmless.

### Fix

Return semaphores to the queue after the fence wait confirms the batch has completed:

```cpp
vkWaitForFences(*mDevice, 1, &mFinished_fence, VK_TRUE, UINT64_MAX);
vkResetFences(*mDevice, 1, &mFinished_fence);

for (VkSemaphore s : semaphores) {
    mAvailable_Semaphore.push(s);
}
```

---

## BUG-6 — `ComputeBuffer_VK` heap allocation leaked in `Destroy_Buffer`

**File:** `src/Compute/IComputeBuffer.cpp:63–67`, `src/SLC_ComputePool_private.cpp:168–180`  
**Severity:** Memory leak. One `ComputeBuffer_VK` object (and its `ComputeBuffer` member) leaks per destroyed buffer. GPU memory is freed correctly; only the C++ heap allocation leaks.

### What happens

`IComputeBuffer` is a pimpl wrapper. It holds a raw `IComputeBuffer_private* p_inst` which points to the concrete `ComputeBuffer_VK` heap allocation. `Dispose()` calls through to the private implementation and then nulls the pointer, but does not free it:

```cpp
// IComputeBuffer.cpp:63
void IComputeBuffer::Dispose()
{
    p_inst->Dispose();    // frees VkBuffer/VmaAllocation correctly
    p_inst = nullptr;     // ← p_inst itself (the ComputeBuffer_VK*) is never deleted
}
```

`IComputeBuffer` has no custom destructor that would `delete p_inst`. When `Destroy_Buffer` then calls `delete comp_buffer`, it destroys the `IComputeBuffer` wrapper, but the `ComputeBuffer_VK` object that `p_inst` was pointing to remains on the heap with no owner.

```cpp
// SLC_ComputePool_private.cpp:168
void ComputePool_private::Destroy_Buffer(BufferInstance buffer) {
    m_pool_buffers[buffer].comp_buffer->Dispose();  // p_inst->Dispose(), then p_inst = nullptr
    if (m_type == PoolType::Dynamic) {
        delete m_pool_buffers[buffer].comp_buffer;  // deletes IComputeBuffer wrapper only
    }                                               // ComputeBuffer_VK* already nulled, leaked
    delete m_pool_buffers[buffer].info_buffer;
    m_pool_buffers.erase(buffer);
}
```

The same pattern occurs in `ComputePool_private::Dispose()` (lines 361–376), which loops over all pool buffers on shutdown.

### Fix

`IComputeBuffer::Dispose()` should delete the private implementation after calling through to it:

```cpp
void IComputeBuffer::Dispose()
{
    p_inst->Dispose();
    delete p_inst;
    p_inst = nullptr;
}
```

Alternatively, replace the raw pointer with `std::unique_ptr<IComputeBuffer_private>`, which deletes automatically when `IComputeBuffer` is destroyed.
