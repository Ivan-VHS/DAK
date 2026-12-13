# DAK Mobile OS — architecture

## 1. Product and platform choice

DAK Mobile OS is the independent smartphone operating system in the DAK repository. The first hardware bring-up uses an AOSP-compatible platform, Linux GKI and the target device's Vendor/BSP and Treble HAL contracts. This is a pragmatic hardware-enablement baseline, not the product identity: DAK owns the mobile OS layer and its behavior.

Mainline Linux + Wayland may be evaluated for a later device port. It must not be mixed into the first AOSP/GKI device target without a separately documented and tested platform decision.

## 2. Layer model

| Layer | Ownership | Responsibilities |
|---|---|---|
| Boot ROM / bootloader | SoC and device vendor; DAK integration | Secure boot hand-off, DDR/PMIC initialization, slot selection |
| Verified boot | DAK release + device trust root | AVB metadata, signed partitions, rollback protection |
| Kernel | Linux GKI + target kernel modules | Scheduling, memory, process isolation, filesystems, networking, power primitives |
| Vendor BSP / HAL | Device vendor, qualified by DAK | Modem/RIL, GPU, Composer/Gralloc, camera, audio, sensors, Wi-Fi, Bluetooth, KeyMint |
| DAK native system services | DAK | Context, focus, privacy, power policy, collections, hibernation, ledger and sandbox policy |
| Framework integration | DAK over public platform APIs | Activity/process lifecycle, permissions, package manager hooks, Telecom, notifications, storage, jobs |
| System UI / shell | DAK, Mora Mobile | Launcher, lock screen, quick settings, notification shade, one-hand mode, accessibility profiles |
| Core apps | DAK | Phone, messaging, files, settings, camera integration, updater and local ledger |

The Vendor/BSP boundary should remain separately versioned and as stable as possible. DAK's System layer must not hard-code a specific vendor implementation when a stable HAL or framework contract exists.

## 3. Native service architecture

The first native policy implementation is a portable C11 library under `native/`. It has no Android headers and does not perform I/O, network requests, service discovery or hardware writes. Platform daemons/adapters will gather validated observations, call the policy API, and apply returned decisions through explicitly granted platform capabilities.

Recommended service ownership:

| Service identity | Policy domain | Platform integration |
|---|---|---|
| `dak-contextd` | context rules and hysteresis | Sensors, Bluetooth/Wi-Fi profile, calendar provider |
| `dak-outboxd` | undo window and queue state | DAK messaging/mail integrations and transport dispatcher |
| `dak-powerd` | job budgets | Battery, thermal, network stats, JobScheduler/cgroups |
| `dak-collectionsd` | stable file-to-collection links | MediaStore/SAF or DAK VFS provider |
| `dak-onehandd` | grip profile | Mora Mobile, WindowManager and SystemUI |
| `dak-privacyd` | aggregate access counters | Permission/AppOps/system-service audit |
| `dak-focusd` | call and notification decisions | Telecom and NotificationManager |
| `dak-visiond` | local inference admission | Text processing, OCR/translation model runtime |
| `dak-colord` | bounded color profile | Display compositor/ColorDisplay integration |
| `dak-sandboxd` | capability intersection | Package manager, SELinux, seccomp, namespaces and network policy |
| `dak-hibernatord` | hibernation eligibility | Process, Alarm and Job managers |
| `dak-ledgerd` | confirmed billing reminders | Notification and user-confirmed billing importer |
| `dak-simplicityd` | simplified profile | Mora Mobile launcher and accessibility settings |

IPC must be authenticated, versioned, bounded and capability checked. Unknown capabilities are denied. Every request has a size bound, a request identity and a clear error result. A policy result is not permission to bypass the platform's permission manager.

## 4. Source language routing

- DAK owns all OS-specific integration and product behavior.
- Reaper is the policy and service-orchestration language where its runtime is available and qualified.
- Pytyliki owns bounded hardware-facing/native mechanisms and low-level execution.
- C11 is the portable native policy anchor and ABI boundary in this initial slice.
- Existing AOSP Java/Kotlin framework code may be used only as compatibility/integration glue where required by the platform, not as a reason to move DAK's product ownership elsewhere.

The portable policy library intentionally accepts normalized scalar observations. Platform adapters are responsible for provenance, permissions, units, timestamp validity and capability enforcement.

## 5. State and privacy

- User-facing rules, file collection links, confirmed subscription records and audit aggregates are local by default.
- Unknown measurements remain unknown; they are never converted to zero or treated as healthy.
- Audit records store counts and categories, not clipboard contents, location coordinates, message bodies or media.
- User data is encrypted using the platform's hardware-backed key and file-based encryption facilities when available.
- Export and backup require explicit user intent and a documented data format.

## 6. Release separation

The portable policy library can be built and tested on a host. That is not evidence of a bootable OS. A mobile image requires a selected codename, kernel/BSP, device tree, partition layout, signing material, SELinux policy, AVB chain, recovery path, VINTF/HAL compatibility and physical device verification.
