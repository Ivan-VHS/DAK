#!/bin/sh
# Recovery console service. A real console appears only when the kernel's
# device model and console driver provide /dev/console.
if [ -c /dev/console ]; then
    exec /bin/sh </dev/console >/dev/console 2>&1
fi
exec /bin/sh
