# Glassinecracks

**Glassinecracks** is the native alarm-clock application built into DAK OS / Mora. Its canonical DAK application ID is `dak.clock`. The former browser prototype has been removed from this application; the separate `dak.browser` contract remains a browser contract.

## Current implementation

- Native Qt 6 Widgets application with a light, layered glass surface.
- Live local clock, date and system timezone display.
- Multiple named alarms with a local persistent schedule.
- One-shot alarms and repeat masks for any combination of weekdays.
- Enable/disable, edit and delete operations.
- Five-minute snooze and dismiss actions.
- A generated local PCM WAV alarm tone played through Qt Multimedia.
- Optional system-tray residency when a tray provider is available.
- Scheduler rechecks wall-clock time at 500 ms intervals, so overdue alarms are noticed after the application resumes from system sleep.

## Build

Requires Qt 6.5 or newer with the Widgets and Multimedia components.

~~~sh
cmake -S apps/glassinecracks -B build/glassinecracks -DCMAKE_BUILD_TYPE=Release
cmake --build build/glassinecracks --parallel
ctest --test-dir build/glassinecracks --output-on-failure
~~~

The executable remains `build/glassinecracks/Glassinecracks.exe` on Windows or `build/glassinecracks/Glassinecracks` on Linux.

## Runtime and wake limitations

Alarm records are stored locally using QSettings under the application-data directory. When a system tray is available, closing the window hides the application to the tray; choose Quit from the tray menu to stop it.

The app must remain running for alarms to sound. It currently does **not** register RTC wake timers or a DAK background alarm provider, so it cannot wake a powered-off device or guarantee wake from suspend. After resume, the running process checks the local wall clock and fires overdue alarms. DAK's registered `dak.clock.v1` and `dak.notifications.v1` providers remain the intended system integration point; they are not claimed as connected by this prototype.
