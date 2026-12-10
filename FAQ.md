# Duck OS (DAK) — FAQ

## Is the operating system called DAK or Duck?
The GitHub repository is named `DAK`; the operating system's name is **Duck**.

## Is the kernel a complete installable desktop operating system?
Not yet. The documented x86_64 boot path is experimental early boot. It validates boot metadata, initializes currently implemented early structures, emits diagnostics, and stops. It does not yet provide a complete user-space session.

## Is MORA desktop running on the Duck kernel?
The documented native Qt MORA desktop is a host application. It runs under the host operating system and is separate from the experimental kernel boot path.

## Does the browser desktop execute privileged system operations?
No. It is a host-side presentation surface and does not boot the kernel or execute privileged operations.

## Is the mobile shell a native mobile OS?
No. `mobile-dak/` contains a browser/PWA foundation. It is not a native mobile OS or Android ROM.

## What is the quickest way to preview the desktop?
Run `python -m http.server 4173 --bind 127.0.0.1` at the repository root and open `http://127.0.0.1:4173/desktop/`.

## Which tests should I run?
For browser shell changes, use `npm test`. For the native kernel and service targets, use `make -C native kernel initramfs test`. For root native contract libraries, use the CMake/CTest commands in the Getting Started guide.

## Where can I check what is actually implemented?
Use `docs/IMPLEMENTATION_STATUS.md` and the relevant architecture/target documentation. Treat the implementation status and tests as authoritative, not roadmap proposals or mockups.
