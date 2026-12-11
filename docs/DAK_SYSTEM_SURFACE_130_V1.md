# DAK System Surface 130 v1

**Owner:** DAK  
**Policy language:** Reaper  
**Native kernel boundary:** freestanding C11 state core  
**Status:** kernel state primitives and policy catalogue added; compositor, drivers and most providers remain pending.

## Purpose

This document registers the 130 conventional operating-system surfaces under one stable numeric catalogue. It does not equate a menu, policy rule or state record with a finished OS feature.

The implementation has three deliberately separate layers:

1. **Reaper policy** — `dak/kernel/system_surface_130.rpr` maps each stable ID to a domain, action capability and backend maturity. The policy test is imported by `policy/tests/contract_tests.rpr`, so the same suite can run through the Reaper tree-walk and VM lanes.
2. **Kernel state core** — `kernel/core/desktop_core.{h,c}` provides fixed-capacity, allocation-free state for workspaces, windows, modal focus, session lock, notifications and ordered events. Mutations validate the caller's kernel-derived principal and rights.
3. **Provider and presentation layer** — the compositor, input router, VFS, authentication provider, device manager, package/update services and other user-facing providers must be connected separately. A state primitive is not a pixel, driver or device effect.

The Stage 1 boot path now includes the state core and initializes an empty boot-local desktop-state store. It does **not** start a user process, render windows, launch the MORA shell or turn the machine into a completed interactive desktop.

## Stable feature catalogue

### 1. Desktop and navigation (1–20)

1. Desktop
2. Start menu / application menu
3. Taskbar / dock
4. Top bar / menu bar
5. Clock and calendar
6. System tray
7. Notification centre
8. Quick controls
9. Global search
10. Task view
11. Virtual desktops
12. Application and file shortcuts
13. Trash
14. Context menu
15. Status bar
16. Keyboard layout indicator
17. Battery / power indicator
18. Show desktop
19. Widget panel
20. Lock screen

### 2. Windows and window management (21–35)

21. Application window
22. Window title bar
23. Minimize window
24. Maximize / fullscreen
25. Close window
26. Window resize borders
27. Vertical and horizontal scrollbars
28. Window tabs
29. Window menu bar
30. Window toolbar
31. Modal / system dialog
32. Tooltip
33. Dropdown menu
34. Tiled / cascaded windows
35. Window switcher (Alt+Tab)

### 3. Filesystem and files (36–55)

36. File manager
37. Directory
38. Subdirectory
39. File object
40. File extension
41. Hidden files and directories
42. User folders (Documents, Downloads, Pictures, Videos, Music)
43. Filesystem root
44. Path address bar
45. Directory tree / navigation sidebar
46. Favorites / quick access
47. Network shares
48. Mounted disks and partitions
49. File and folder properties
50. Filesystem permissions
51. Clipboard
52. Clipboard history
53. Open-file dialog
54. Save-as dialog
55. File associations

### 4. Settings, personalization and accounts (56–75)

56. Settings application / control panel
57. System settings
58. Personalization / appearance
59. Desktop wallpaper
60. Light and dark themes
61. Accent color
62. Display scale and resolution
63. Night light / blue-light filter
64. Audio device settings
65. Volume mixer
66. Network and internet settings
67. Power and sleep settings
68. User account
69. Local and cloud accounts
70. Administrator / root account
71. Guest and additional profiles
72. Sign-in methods (password, PIN, biometrics)
73. Language packs and locale
74. Accessibility services
75. Privacy and app permissions

### 5. Security, updates and recovery (76–90)

76. OS update centre
77. Antivirus / threat protection
78. Firewall
79. Administrator elevation prompt
80. Disk encryption
81. System restore points
82. Backup and restore
83. Recovery environment
84. Safe mode
85. Boot menu / bootloader
86. Password manager / keychain
87. Security and sign-in logs
88. System-file integrity
89. OS reset
90. Certificate manager

### 6. Processes, performance and administration (91–110)

91. Task manager / system monitor
92. Running processes
93. Services / daemons
94. Task scheduler / cron
95. Startup applications
96. CPU, memory, disk and network monitor
97. System event viewer
98. Device manager
99. Device drivers
100. Disk and partition manager
101. Command-line terminal
102. Command shell
103. Environment variables
104. System configuration database
105. Local security policies
106. Software installer and uninstaller
107. Package manager / app store
108. Disk and temporary-file cleanup
109. Memory and hardware diagnostics
110. System error reporting

### 7. Devices, input/output and media (111–130)

111. Mouse pointer / cursor
112. Mouse and touchpad settings
113. On-screen keyboard
114. USB device manager
115. Print spooler and queue
116. Scanner and image acquisition
117. Webcam and access settings
118. Microphone and noise suppression
119. Multiple display configuration
120. Bluetooth manager
121. Wi-Fi and Ethernet adapters
122. Airplane mode
123. Wired and wireless audio devices
124. Screenshot capture
125. Screen recording
126. Image viewer
127. Text editor
128. Media player
129. Archive manager
130. Shutdown / restart / sleep / hibernate menu

## Native kernel state API

The first native state core supplies these bounded operations:

- initialize a session-state object with 1–16 workspaces and validated display bounds;
- create, configure, maximize/fullscreen, minimize, restore, show/hide, focus and close owned windows;
- enforce owner-generation binding, explicit window-management rights and modal-focus rules;
- switch workspaces through an explicit session-control right;
- lock a session and require a trusted kernel authentication callback to unlock it;
- post, enumerate and dismiss bounded notifications with owner checks;
- enumerate active windows for taskbar/task-view/switcher consumers;
- publish monotonic, bounded events; return `QUEUE_FULL` instead of overwriting an earlier event.

The fixed capacities are 16 workspaces, 64 windows, 32 notifications and 128 events. The core performs no heap allocation and exposes no raw user pointer or kernel object address in its records. The principal passed to the internal API must be created by the kernel from the current task and capability ledger; user-supplied rights are not authority.

The current implementation is a kernel-internal state service. Its synchronization is a bounded atomic lock intended for serialized process/syscall-context callers; it must not be called from interrupt/NMI context. Before SMP or preemptive syscall integration, the kernel must replace or wrap this lock with the scheduler's IRQ/preemption-safe synchronization primitive.

## Maturity boundary

| Surface IDs | Native work in this change | Not yet supplied |
|---|---|---|
| 3, 7, 10, 11, 20–26, 35 | Window/task enumeration, notifications, workspace state, session lock state and core window lifecycle primitives | Taskbar, notification UI, actual lock-screen UI, keyboard-driven switcher, compositor and input routing |
| 1–2, 4–6, 8–9, 12–19, 27–34 | Policy catalogue only | Shell, widgets, menus, rendering, decorations, layout engine and input controls |
| 36–55 | Policy catalogue only | VFS, filesystem drivers, mount manager, clipboard provider and file dialogs |
| 56–75 | Policy catalogue only | Settings store, identity/session provider, authentication, display/audio/network adapters and accessibility |
| 76–90 | Policy catalogue only | Signed updater, anti-malware provider, firewall, encryption, backup, recovery and trust store |
| 91–110 | Policy catalogue only | Process/scheduler/driver/service/package/diagnostic providers and terminal process execution |
| 111–130 | Policy catalogue only | Input/HID, USB, print/scan, camera/audio, display, capture, media and power drivers/services |

A catalogue entry marked `kernel-state-primitive` means that a low-level state primitive exists for the feature; it does not mean that the full user-facing feature is complete. All other entries are marked `provider-pending`.

In particular, no native filesystem, process manager, ring-3 session, hardware device manager, networking stack, package manager, cryptographic keychain, window compositor or full power manager is created by this change. Security-sensitive features must fail closed until their actual provider and capability path are connected.

## Build and test

Root CMake build:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure -R dak-desktop-core
```

Freestanding kernel build:

```sh
make -C native/kernel clean all
```

The kernel makefile compiles `kernel/core/desktop_core.c` using the freestanding x86-64 target flags. A successful compile verifies the native state core's freestanding build boundary; it is not proof of a working desktop session.

Reaper policy coverage is in `policy/tests/kernel_system_surface_130.rpr` and is included by `policy/tests/contract_tests.rpr`. The policy suite checks all 130 catalogue entries, range boundaries, capability routing, session-lock behavior, workspace admission, owner isolation and the explicit provider-maturity labels. Tree-walk and VM execution results must be read from the corresponding CI run before reporting them as passing.
