#include "dak/aur/update.h"

#ifdef NDEBUG
#undef NDEBUG
#endif

#include <assert.h>
#include <stdio.h>
#include <string.h>

typedef struct test_context {
    unsigned writes;
    unsigned verifies;
    unsigned persists;
    unsigned arms;
    unsigned restores;
    unsigned marks;
    unsigned fail_persist_from_call;
    bool signature_ok;
    bool write_ok;
    bool slot_ok;
    bool persist_ok;
    bool arm_ok;
    bool restore_ok;
} test_context;

static bool verify_manifest(const dak_aur_manifest *manifest, void *opaque)
{
    test_context *context = (test_context *)opaque;
    (void)manifest;
    return context->signature_ok;
}

static bool write_slot(dak_aur_slot slot, const dak_aur_manifest *manifest,
                       void *opaque) {
    test_context *ctx = (test_context *)opaque;
    assert(slot == DAK_AUR_SLOT_B);
    assert(manifest->payload_size > 0u);
    ++context->writes;
    return context->write_ok;
}

static bool verify_slot(dak_aur_slot slot, const dak_aur_manifest *manifest,
                        void *opaque) {
    test_context *ctx = (test_context *)opaque;
    assert(slot == DAK_AUR_SLOT_B);
    (void)manifest;
    ++context->verifies;
    return context->slot_ok;
}

static bool persist(const dak_aur_record *record, void *opaque) {
    test_context *ctx = (test_context *)opaque;
    assert(record->transaction_id != 0u);
    ++ctx->persists;
    return ctx->persist_ok &&
           (ctx->fail_persist_from_call == 0u ||
            ctx->persists < ctx->fail_persist_from_call);
}

static bool arm(dak_aur_slot slot, void *opaque) {
    test_context *ctx = (test_context *)opaque;
    assert(slot == DAK_AUR_SLOT_B);
    ++context->arms;
    return context->arm_ok;
}

static bool restore(dak_aur_slot slot, void *opaque) {
    test_context *ctx = (test_context *)opaque;
    assert(slot == DAK_AUR_SLOT_A);
    ++ctx->restores;
    return ctx->restore_ok;
}

static bool mark_good(dak_aur_slot slot, void *opaque) {
    test_context *ctx = (test_context *)opaque;
    assert(slot == DAK_AUR_SLOT_B);
    ++context->marks;
    return true;
}

static dak_aur_manifest manifest(void) {
    dak_aur_manifest m;
    memset(&m, 0, sizeof(m));
    strcpy(m.package_id, "dak.system.image");
    strcpy(m.architecture, "x86_64");
    strcpy(m.signer, "release-key-01");
    m.version.part[0] = 1u;
    m.version.part[1] = 4u;
    m.version.part[2] = 0u;
    m.sequence = 14u;
    m.payload_size = 1024u;
    memset(m.sha256, 'a', DAK_AUR_DIGEST_HEX_LENGTH);
    m.sha256[DAK_AUR_DIGEST_HEX_LENGTH] = '\0';
    m.format_version = 1u;
    m.security_epoch = 2u;
    return m;
}

static test_context make_context(void)
{
    test_context context;
    memset(&context, 0, sizeof(context));
    context.signature_ok = true;
    context.write_ok = true;
    context.slot_ok = true;
    context.persist_ok = true;
    context.arm_ok = true;
    context.restore_ok = true;
    return context;
}

static dak_aur_manifest make_manifest(void)
{
    dak_aur_manifest manifest;
    memset(&manifest, 0, sizeof(manifest));
    memcpy(manifest.package_id, "dak.system.image", sizeof("dak.system.image"));
    memcpy(manifest.architecture, "x86_64", sizeof("x86_64"));
    memcpy(manifest.signer, "release-key-01", sizeof("release-key-01"));
    manifest.version.part[0] = 1u;
    manifest.version.part[1] = 4u;
    manifest.version.part[2] = 0u;
    manifest.sequence = 14u;
    manifest.payload_size = 1024u;
    memset(manifest.sha256, 'a', DAK_AUR_DIGEST_HEX_LENGTH);
    manifest.sha256[DAK_AUR_DIGEST_HEX_LENGTH] = '\0';
    manifest.format_version = 1u;
    manifest.security_epoch = 2u;
    return manifest;
}

static test_context make_context(void) {
    test_context ctx;
    memset(&ctx, 0, sizeof(ctx));
    ctx.signature_ok = true;
    ctx.write_ok = true;
    ctx.slot_ok = true;
    ctx.persist_ok = true;
    ctx.arm_ok = true;
    return ctx;
}

int main(void) {
    test_context ctx = make_context();
    dak_aur_manifest m = manifest();
    dak_aur_policy p = policy();
    dak_aur_ops o = ops(&ctx);
    dak_aur_record r;
    dak_aur_record malformed;

static dak_aur_ops make_ops(test_context *context)
{
    dak_aur_ops ops = {
        .verify_manifest = verify_manifest,
        .write_inactive_slot = write_slot,
        .verify_inactive_slot = verify_slot,
        .persist_record = persist_record,
        .arm_boot_slot = arm_slot,
        .restore_boot_slot = restore_slot,
        .mark_slot_good = mark_slot_good,
        .context = context,
        .persist_journal_v1 = NULL
    };
    return ops;
}

static void test_admission_and_confirmation(void)
{
    test_context context = make_context();
    dak_aur_manifest manifest = make_manifest();
    dak_aur_policy policy = make_policy();
    dak_aur_ops ops = make_ops(&context);
    dak_aur_record record;
    dak_aur_record malformed;

    assert(dak_aur_validate_manifest(&manifest) == DAK_AUR_OK);
    assert(dak_aur_compare_version(&manifest.version,
                                   &policy.installed_version) == 1);
    assert(dak_aur_inactive_slot(DAK_AUR_SLOT_A) == DAK_AUR_SLOT_B);
    assert(dak_aur_admit(&manifest, &policy, &ops) == DAK_AUR_OK);

    policy.architecture = "";
    assert(dak_aur_admit(&manifest, &policy, &ops) ==
           DAK_AUR_INVALID_ARGUMENT);
    policy = make_policy();

    malformed = r;
    malformed.candidate_slot = malformed.previous_slot;
    assert(dak_aur_confirm_boot(&o, &malformed, DAK_AUR_SLOT_B) ==
           DAK_AUR_INVALID_STATE);
    malformed = r;
    malformed.transaction_id = 0u;
    assert(dak_aur_report_boot_failure(&o, &malformed, DAK_AUR_SLOT_B) ==
           DAK_AUR_INVALID_STATE);

    assert(dak_aur_confirm_boot(&o, &r, DAK_AUR_SLOT_B) == DAK_AUR_OK);
    assert(r.phase == DAK_AUR_PHASE_CONFIRMED && ctx.marks == 1u);

    malformed = record;
    malformed.candidate_slot = malformed.previous_slot;
    assert(dak_aur_confirm_boot(&ops, &malformed, DAK_AUR_SLOT_B) ==
           DAK_AUR_INVALID_STATE);
    malformed = record;
    malformed.transaction_id = 0u;
    assert(dak_aur_report_boot_failure(&ops, &malformed, DAK_AUR_SLOT_B) ==
           DAK_AUR_INVALID_STATE);

    m = manifest();
    {
        char unterminated_architecture[DAK_AUR_ARCH_MAX];
        memset(unterminated_architecture, 'x',
               sizeof(unterminated_architecture));
        p.architecture = unterminated_architecture;
        assert(dak_aur_admit(&m, &p, &o) == DAK_AUR_INVALID_ARGUMENT);
        p.architecture = "x86_64";
    }
}

static void test_arm_failure_and_recovery_retry(void) {
    test_context ctx = {0};
    ctx.signature_ok = true;
    ctx.write_ok = true;
    ctx.slot_ok = true;
    ctx.persist_ok = true;
    ctx.arm_ok = false;
    ctx.restore_ok = false;

    dak_aur_manifest m = manifest();
    dak_aur_policy p = policy();
    dak_aur_ops o = ops(&ctx);
    dak_aur_record r;

    assert(dak_aur_stage_and_arm(&m, &p, &o, 56u, &r) ==
           DAK_AUR_BOOT_CONTROL_FAILED);
    assert(r.phase == DAK_AUR_PHASE_ROLLBACK_PENDING);
    assert(ctx.restores == 1u);
    assert(r.phase == DAK_AUR_PHASE_ABORTED);

    ctx.restore_ok = true;
    assert(dak_aur_retry_rollback(&o, &r, DAK_AUR_SLOT_A) == DAK_AUR_OK);
    assert(r.phase == DAK_AUR_PHASE_ROLLED_BACK);
    assert(ctx.restores == 2u);
    assert(dak_aur_retry_rollback(&o, &r, DAK_AUR_SLOT_A) ==
           DAK_AUR_INVALID_STATE);
}

static void test_persistence_failure_restores_memory_state(void) {
    test_context ctx = {0};
    ctx.signature_ok = true;
    ctx.write_ok = true;
    ctx.slot_ok = true;
    ctx.persist_ok = true;
    ctx.arm_ok = true;
    ctx.restore_ok = true;

    dak_aur_manifest m = manifest();
    dak_aur_policy p = policy();
    dak_aur_ops o = ops(&ctx);
    dak_aur_record r;

    ctx.fail_persist_at = ctx.persists + 1u;
    assert(dak_aur_stage_and_arm(&m, &p, &o, 57u, &r) ==
           DAK_AUR_PERSIST_FAILED);
    assert(r.phase == DAK_AUR_PHASE_IDLE);

    ctx.fail_persist_at = ctx.persists + 2u;
    assert(dak_aur_stage_and_arm(&m, &p, &o, 58u, &r) ==
           DAK_AUR_PERSIST_FAILED);
    assert(r.phase == DAK_AUR_PHASE_ABORTED);

    ctx.fail_persist_at = 0u;
    assert(dak_aur_stage_and_arm(&m, &p, &o, 59u, &r) == DAK_AUR_OK);
    r.attempt_limit = 1u;
    ctx.fail_persist_at = ctx.persists + 1u;
    assert(dak_aur_report_boot_failure(&o, &r, DAK_AUR_SLOT_B) ==
           DAK_AUR_PERSIST_FAILED);
    assert(r.boot_attempts == 0u);
    assert(r.phase == DAK_AUR_PHASE_BOOT_PENDING);

    ctx.fail_persist_at = 0u;
    ctx.restore_ok = false;
    assert(dak_aur_report_boot_failure(&o, &r, DAK_AUR_SLOT_B) ==
           DAK_AUR_BOOT_CONTROL_FAILED);
    assert(r.boot_attempts == 1u);
    assert(r.phase == DAK_AUR_PHASE_ROLLBACK_PENDING);

    ctx.restore_ok = true;
    assert(dak_aur_retry_rollback(&o, &r, DAK_AUR_SLOT_A) == DAK_AUR_OK);
    assert(r.boot_attempts == 1u);
    assert(r.phase == DAK_AUR_PHASE_ROLLED_BACK);
}


static void test_abort_journal_failure_recovers_previous_slot(void) {
    test_context ctx = {0};
    ctx.signature_ok = true;
    ctx.write_ok = true;
    ctx.slot_ok = true;
    ctx.persist_ok = true;
    ctx.arm_ok = false;
    ctx.restore_ok = true;

    dak_aur_manifest m = manifest();
    dak_aur_policy p = policy();
    dak_aur_ops o = ops(&ctx);
    dak_aur_record r;

    /* PREPARED and PENDING commit; ABORTED fails after boot control restored A. */
    ctx.fail_persist_at = 3u;
    assert(dak_aur_stage_and_arm(&m, &p, &o, 61u, &r) ==
           DAK_AUR_PERSIST_FAILED);
    assert(r.phase == DAK_AUR_PHASE_BOOT_PENDING);
    assert(ctx.restores == 1u);

    ctx.fail_persist_at = 0u;
    assert(dak_aur_retry_rollback(&o, &r, DAK_AUR_SLOT_A) == DAK_AUR_OK);
    assert(r.phase == DAK_AUR_PHASE_ROLLED_BACK);
    assert(ctx.restores == 2u);
}

static void test_rollback_journal_retry(void) {
    test_context ctx = {0};
    ctx.signature_ok = true;
    ctx.write_ok = true;
    ctx.slot_ok = true;
    ctx.persist_ok = true;
    ctx.arm_ok = true;
    ctx.restore_ok = true;

    dak_aur_manifest m = manifest();
    dak_aur_policy p = policy();
    dak_aur_ops o = ops(&ctx);
    dak_aur_record r;

    assert(dak_aur_stage_and_arm(&m, &p, &o, 60u, &r) == DAK_AUR_OK);
    r.attempt_limit = 1u;
    ctx.fail_persist_at = ctx.persists + 3u;
    assert(dak_aur_report_boot_failure(&o, &r, DAK_AUR_SLOT_B) ==
           DAK_AUR_PERSIST_FAILED);
    assert(r.boot_attempts == 1u);
    assert(r.phase == DAK_AUR_PHASE_ROLLBACK_PENDING);

    ctx.fail_persist_at = 0u;
    assert(dak_aur_retry_rollback(&o, &r, DAK_AUR_SLOT_B) == DAK_AUR_OK);
    assert(r.boot_attempts == 1u);
    assert(r.phase == DAK_AUR_PHASE_ROLLED_BACK);
}

int main(void) {
    test_success_and_admission();
    test_arm_failure_and_recovery_retry();
    test_persistence_failure_restores_memory_state();
    test_abort_journal_failure_recovers_previous_slot();
    test_rollback_journal_retry();

    /* A failed PREPARED write must not publish PREPARED in caller memory. */
    {
        test_context failed = make_context();
        dak_aur_ops failed_ops = ops(&failed);
        dak_aur_record failed_record;
        failed.fail_persist_from_call = 1u;
        assert(dak_aur_stage_and_arm(&m, &p, &failed_ops, 58u,
                                     &failed_record) == DAK_AUR_PERSIST_FAILED);
        assert(failed_record.phase == DAK_AUR_PHASE_IDLE);
        assert(failed.arms == 0u);
    }

    /* If BOOT_PENDING cannot be persisted, memory stays at the durable
     * PREPARED phase even when the best-effort ABORTED write also fails. */
    {
        test_context failed = make_context();
        dak_aur_ops failed_ops = ops(&failed);
        dak_aur_record failed_record;
        failed.fail_persist_from_call = 2u;
        assert(dak_aur_stage_and_arm(&m, &p, &failed_ops, 59u,
                                     &failed_record) == DAK_AUR_PERSIST_FAILED);
        assert(failed_record.phase == DAK_AUR_PHASE_PREPARED);
        assert(failed.persists == 3u);
        assert(failed.arms == 0u);
    }

    /* A failed boot-attempt journal write must not consume an in-memory
     * retry allowance. */
    {
        test_context failed = make_context();
        dak_aur_ops failed_ops = ops(&failed);
        dak_aur_record failed_record;
        assert(dak_aur_stage_and_arm(&m, &p, &failed_ops, 60u,
                                     &failed_record) == DAK_AUR_OK);
        failed.fail_persist_from_call = failed.persists + 1u;
        assert(dak_aur_report_boot_failure(&failed_ops, &failed_record,
                                           DAK_AUR_SLOT_B) ==
               DAK_AUR_PERSIST_FAILED);
        assert(failed_record.boot_attempts == 0u);
        assert(failed_record.phase == DAK_AUR_PHASE_BOOT_PENDING);
    }

    puts("DAK AUR update contract tests passed");
    return 0;
}
