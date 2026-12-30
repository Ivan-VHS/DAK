# DuckOS Mora graphical session

This overlay turns the existing LightDM/Xorg desktop path into a reproducible, supervised session. It uses the native duckos-mora-x11 compositor/window manager and the Mora web shell served locally to Firefox ESR.

## Boot and login path

1. graphical.target pulls in duckos-graphical.target, which requires display-manager.service.
2. LightDM presents its normal greeter and selects the DuckOS Mora Xsession from rootfs/usr/share/xsessions/duckos.desktop.
3. /usr/bin/duckos-session checks the local X11 display, compositor, browser and installed Mora index.html before starting anything.
4. The supervisor imports the display-manager environment into systemd --user and starts duckos-session.target.
5. The user target starts three bounded services: the loopback-only Mora HTTP server, native X11 compositor/window manager, and browser client. The browser waits for an HTTP 200 response before entering kiosk mode.
6. The supervisor remains the LightDM session process while all three services are active. Closing the browser or losing a required service stops the target and tears down the remaining services.

No automatic login is configured. The session runs as the user authenticated by LightDM, never as root.

## Build and test

The live-build hook compiles the hosted C session supervisor and native X11 compositor from the repository source, runs the session contract regression test, installs the rootfs overlay, copies the actual Mora web application from ecosystem/mora/, and enables the graphical target.

From a Linux build host with the packages in packaging/live-build/duckos.list.chroot:

    make -C native CC=gcc session session-test x11-compositor

Check a built image's session prerequisites from an authenticated X11 session:

    /usr/bin/duckos-session --check

Inspect service state and logs as the logged-in desktop user:

    systemctl --user status duckos-session.target
    systemctl --user status duckos-mora-web.service duckos-mora-compositor.service duckos-mora-browser.service
    journalctl --user -b -u duckos-mora-web.service -u duckos-mora-compositor.service -u duckos-mora-browser.service

## Service boundaries

- The web server binds only to 127.0.0.1:8760, serves the installed static Mora directory, and has a read-only filesystem view.
- The X11 compositor runs without root privileges. Its --check mode verifies the required X Composite, X Damage, XRender and XFixes extensions before launch.
- Firefox ESR runs in the authenticated desktop user's session and owns the visible Mora application window.
- duckos-session.target groups the desktop processes; PartOf= and BindsTo= propagate stop and failure boundaries.
- duckos-graphical.target is the system boot integration point. The session-specific services are user units so they inherit the authenticated display credentials and user profile. libpam-systemd and dbus-user-session are installed to provide the logind and user-manager session bus.

## Known platform boundary

This is a host-backed X11 graphical session for the current Debian live-build image. It is not evidence that the bring-up kernel can start a userspace desktop by itself. The Limine kernel still lacks the process loader, VFS, scheduler, DRM/KMS, input stack and GPU driver needed for an entirely native kernel-owned graphical boot.

The wlroots Wayland compositor and EGL/GLES shell remain an independent bring-up path. They are not silently substituted for the working X11 session because the current kernel does not own the DRM/KMS and seat backend required for a native session. The X11 path uses the host's Xorg, Mesa/X11 libraries and display-manager session facilities.


## System cursor themes

The live-build hook generates and installs all 16 DAK Xcursor themes into
`/usr/share/icons` from the versioned cursor pack. The native X11 Mora
window manager reads the shared per-user configuration at
`~/.config/dak/cursor.conf`, applies the theme to the root/window-manager
surfaces and reloads it on SIGHUP. The browser and compositor user services
read `~/.config/dak/cursor.env`, and the Settings Center updates the systemd
user-manager environment for subsequently launched processes.

The wlroots Wayland preview also creates a pointer seat and publishes
`cursor-shape-v1`; standard roles resolve through the same cursor provider.
Explicit client cursor surfaces remain respected. The current live session
still runs through host X11, so this integration does not imply kernel-owned
HID transport or DRM/KMS support.
