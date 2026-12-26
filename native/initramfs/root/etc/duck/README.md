# Duck Init early-userspace candidate

/sbin/init is a BusyBox/POSIX-shell PID 1 candidate. It mounts standard
pseudo-filesystems when the required applets and kernel filesystems exist,
starts trusted image-bundled service scripts, reaps completed direct children,
and applies a bounded restart budget.

Service scripts live in services.d/*.sh. They are trusted root-owned image
content; this is not a package execution interface. The recovery console is
included as a sample service and requires /dev/console to be provided.

Integration boundary: current Duck kernel code does not unpack CPIO, map
userspace ELF images, create PID 1, implement exec/wait syscalls, or provide
the process lifecycle needed to run this script. The source and CPIO packaging
are present, but this is not yet an executable Duck userspace.
