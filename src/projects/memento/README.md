# MEMENTO integration

**Source:** https://github.com/Ivan-VHS/MEMENTO  
**Primary application:** MEMENTO Desktop  
**Mora manifest:** `mora-app.json`  
**Launcher:** `tools/mora_launcher.py`

MEMENTO owns task, memo, alert, timeline, thread, local persistence and recovery semantics through RIFT/Capsule. The desktop Mora launcher may discover the manifest and direct the user to the MEMENTO repository. The launcher starts only an already-built CMake target; it does not build or download dependencies at launch.

**DAK ANTHEM Android integration:** MEMENTO Pocket links the upstream C11 RIFT record model and Capsule v1 persistence. It supports local task, memo and alert records, priority, relative deadlines, archive/restore and crystallization in the Android app-private directory. The adapter is pinned to MEMENTO revision `ce6f4eac4855f04ec2aea53fbaa806858837c113fbb79c1d02c549b0987c630c`. Cloud sync, push delivery, cross-device conflicts and advanced thread/lens views are not included.

**Desktop launch status in Mora:** repository link only until the host-side allow-listed launcher bridge is implemented and tested.
