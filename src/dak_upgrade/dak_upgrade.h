#ifndef DAK_UPGRADE_H
#define DAK_UPGRADE_H

#include "dak_rollback.h"
#include "dak_sched.h"
#include "dak_ui_tri.h"
#include "dak_guard.h"

#include <stdint.h>

typedef struct DakUpgradeCtx {
    DakRbLog rollback;
    DakScheduler sched;
    DakGuardStats guard;
    uint64_t active_epoch;
} DakUpgradeCtx;

typedef enum DakUpgradeStatus {
    DAK_UPGRADE_OK = 0,
    DAK_UPGRADE_INVALID_ARGUMENT = -1,
    DAK_UPGRADE_EPOCH_EXHAUSTED = -2,
    DAK_UPGRADE_BAD_TRANSITION = -3,
    DAK_UPGRADE_ROLLBACK_FAILED = -4
} DakUpgradeStatus;

int dak_upgrade_init(DakUpgradeCtx *ctx, uint64_t epoch);
int dak_upgrade_switch_epoch(DakUpgradeCtx *ctx, uint64_t new_epoch);

#endif
