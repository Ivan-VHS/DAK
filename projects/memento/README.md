# MEMENTO integration

**Source:** https://github.com/Ivan-VHS/MEMENTO  
**Primary application:** MEMENTO Desktop  
**Mora manifest:** `mora-app.json`  
**Launcher:** `tools/mora_launcher.py`

MEMENTO owns task, memo, alert, timeline, thread, local persistence and recovery semantics through RIFT/Capsule. Mora may discover the manifest and direct the user to the MEMENTO repository. The launcher starts only an already-built CMake target; it does not build or download dependencies at launch.

**Launch status in Mora:** repository link only until the host-side allow-listed launcher bridge is implemented and tested.
