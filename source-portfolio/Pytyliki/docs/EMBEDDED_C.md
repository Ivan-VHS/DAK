# Embedded C workbench

Every MCU profile is validated before memory budgeting: fixed-size identifiers must be terminated, FLASH/SRAM regions must be non-empty, non-overlapping and fit the 32-bit target address space, and the stack reserve must fit SRAM. Invalid profiles fail closed; the reference workbench remains a planning and build tool and does not flash hardware.

The Embedded C workbench now has two explicit layers:

The profile catalogue and original register bank are planning/simulation facilities. The silicon runtime adds explicit architecture backends, but physical access remains disabled unless the firmware build and board-specific HAL opt in. Reference addresses must be verified against the exact MCU datasheet. No physical register, firmware, bootloader or device is written by the workstation CLI.

- [Reaper-style silicon runtime (English)](EMBEDDED_SILICON.md)
- [Руководство по реальному кремнию (русский)](EMBEDDED_SILICON_RU.md)
