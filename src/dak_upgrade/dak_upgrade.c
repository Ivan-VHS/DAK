#include "dak_upgrade.h"

#include <string.h>

int dak_upgrade_init(DakUpgradeCtx *ctx, uint64_t epoch)
{
    if (ctx == NULL) {
        return DAK_UPGRADE_INVALID_ARGUMENT;
    }

    (void)memset(ctx, 0, sizeof(*ctx));
    if (dak_rb_init(&ctx->rollback, epoch) != DAK_RB_OK) {
        return DAK_UPGRADE_ROLLBACK_FAILED;
    }
    dak_sched_init(&ctx->sched);
    ctx->active_epoch = epoch;
    return DAK_UPGRADE_OK;
}

int dak_upgrade_switch_epoch(DakUpgradeCtx *ctx, uint64_t new_epoch)
{
    if (ctx == NULL) {
        return DAK_UPGRADE_INVALID_ARGUMENT;
    }
    if (ctx->active_epoch == UINT64_MAX) {
        return DAK_UPGRADE_EPOCH_EXHAUSTED;
    }
    if (new_epoch != ctx->active_epoch + 1u ||
        ctx->rollback.current_epoch != ctx->active_epoch) {
        return DAK_UPGRADE_BAD_TRANSITION;
    }
    if (dak_rb_verify(&ctx->rollback) != DAK_RB_OK ||
        dak_rb_commit_epoch(&ctx->rollback, new_epoch) != DAK_RB_OK) {
        return DAK_UPGRADE_ROLLBACK_FAILED;
    }

    ctx->active_epoch = new_epoch;
    return DAK_UPGRADE_OK;
}
