# Duck kernel GPU resource core

This directory contains the bounded C11 resource/command contract used at the kernel-facing GPU boundary.

## Ownership

- Duck owns the resource handle, generation, access-right, range and sequence validation.
- A backend callback must belong to a trusted, statically linked driver.
- This layer does not itself perform PCI enumeration, MMIO, DMA, firmware loading, vendor command encoding or display modesetting.
- Host reference backends and tests verify the contract; they do not establish support for a physical GPU.

## Lifecycle

`dak_gpu_device_init` validates the caller-provided storage and the complete backend callback table. Buffer handles carry a generation so stale handles cannot refer to a newly allocated slot. Command submission validates resource rights and ranges before passing work to the trusted backend.

`dak_gpu_device_shutdown` first checks every in-flight fence. If any fence is still pending or the completion callback fails, no backend buffer is released and the device remains intact. The device enters a shutdown-pending state immediately: new allocations, destroys and submissions are blocked, while fence polling and retrying shutdown remain available. Once all work is complete, buffers are released one by one. If a release callback fails partway through, already released slots are cleared and the remaining slots stay valid for a later retry; the function never intentionally releases a cleared slot twice.

All calls must be serialized by the owning device/service. The callback implementation is trusted code and must not re-enter this device while an operation is in progress.

## Verification

The root CMake graph builds `dak_kernel_gpu_core` and, when `BUILD_TESTING` is enabled, runs `dak-kernel-gpu-core-lifecycle`.

```sh
cmake --preset dak-stage1
cmake --build --preset dak-stage1-host
ctest --preset dak-stage1-tests
```

Passing this suite proves the tested C11 resource lifecycle contract against the mock backend. It does not prove a working vendor driver, physical GPU, DMA isolation or native Mora desktop session.
