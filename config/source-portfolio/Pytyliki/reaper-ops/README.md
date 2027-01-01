# Pytyliki Reaper operations

`host_profile.rpr` consumes a caller-supplied `hardware-profile.v1` snapshot. It validates the record, evaluates explicit cross-target/toolchain profiles, creates bounded workload plans, and compares measurement evidence.

Pytyliki remains the owner of hardware discovery and native bounded measurement. Reaper does not probe hardware, change CPU affinity, launch workloads, or claim that an unexecuted plan is a benchmark result.

Run from the repository root after installing Reaper:

```sh
python -m reaper --check reaper-ops/host_profile.rpr
python -m reaper reaper-ops/test_host_profile.rpr
```
