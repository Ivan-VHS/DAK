# Workframe creation and autoscaling v1

Schema: pytyliki.workframe-autoscaling.v1  
Implementation: bounded C11 planning API; no runtime or hardware side effects.

## API

    const pl_workframe_kind *pl_workframe_catalog(size_t *count);
    const pl_workframe_kind *pl_workframe_find(const char *name);
    int pl_workframe_autocreate(const pl_workframe_spec *specs,
                                size_t spec_count, size_t budget,
                                pl_workframe_plan *plan,
                                pl_workframe_error *error);
    int pl_workframe_next_instances(size_t current,
                                    unsigned observed_load_bps,
                                    unsigned target_load_bps,
                                    size_t minimum, size_t maximum,
                                    size_t max_step, size_t *desired,
                                    pl_workframe_error *error);
    int pl_workframe_autoscale(const pl_workframe_spec *specs,
                               const unsigned *observed_loads_bps,
                               size_t spec_count, size_t budget,
                               size_t max_step, pl_workframe_plan *plan,
                               pl_workframe_error *error);

The caller supplies the output array through pl_workframe_plan; the library performs no heap allocation. Each spec identifies a template, a catalog kind, minimum and maximum replica counts, the current count and a target load in basis points.

## Autoscaling policy

- Load values are bounded to 0–10,000 basis points.
- Scale out at or above 120% of target; scale in at or below 60%; preserve the current count in the hysteresis band.
- At most max_step instances are added or removed per evaluation.
- Minimum, maximum, per-spec and total graph budgets are checked before the output plan is populated.
- A failed create/reconcile leaves plan.length == 0; callers never receive a partial graph.

## Safety boundary

The API creates and reconciles in-memory descriptions of software workframes. It does not create OS processes or threads, load libraries, change CPU affinity, access MMIO/DMA, install drivers, probe hardware, write firmware or perform network I/O. A host scheduler must be a separate explicit adapter with its own capabilities and tests.

The catalog exposes 60 stable versioned IDs and Russian labels. The repeated фреймпакет label is retained as a second addressable entry with a distinct ID.
