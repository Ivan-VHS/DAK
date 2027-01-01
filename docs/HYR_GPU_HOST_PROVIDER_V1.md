# DAK GPU host provider boundary for HopeYouRise

DAK owns the operating-system-facing graphics surface and user-space device provider. HopeYouRise owns the backend-neutral render graph and asks the host to create/resize/destroy a provider, acquire a frame surface, submit a compiled plan and present. The host is the only owner of native window/surface handles, device objects, swapchain lifecycle and platform driver interaction.

The provider contract reports backend API, queue availability, resource formats, optional capabilities and device-loss/recreation status. It must run in an unprivileged user-space process; the game engine does not load kernel drivers, access privileged GPU registers or keep OS handles beyond the provider lifecycle.

A capability is admitted only when the active provider advertises it and the OPlague target qualification receipt supports the exact adapter/driver/compiler tuple. On device loss, the host reports the state and invalidates the surface generation; the engine must discard stale frame plans and rebuild transient resources after recovery.

This contract does not claim that a Vulkan, DX12, Metal or WebGPU provider has been implemented or tested. The existing DAK GPU HAL remains the platform integration owner.
