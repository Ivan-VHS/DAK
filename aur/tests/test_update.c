#include "dak/aur/update.h"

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
    bool signature_ok;
    bool write_ok;
    bool slot_ok;
    bool persist_ok;
    bool arm_ok;
} test_context;

static bool verify_manifest(const dak_aur_manifest *manifest, void *opaque) {
    test_context *ctx = (test_context *)opaque;
    (void)manifest;
    return ctx->signature_ok;
}
static bool write_slot(dak_aur_slot slot, const dak_aur_manifest *manifest,
                       void *opaque) {
    test_context *ctx = (test_context *)opaque;
    assert(slot == DAK_AUR_SLOT_B);
    assert(manifest->payload_size > 0u);
    ++ctx->writes;
    return ctx->write_ok;
}
static bool verify_slot(dak_aur_slot slot, const dak_aur_manifest *manifest,
                        void *opaque) {
    test_context *ctx = (test_context *)opaque;
    assert(slot == DAK_AUR_SLOT_B);
    (void)manifest;
    ++ctx->verifies;
    return ctx->slot_ok;
}
static bool persist(const dak_aur_record *record, void *opaque) {
    test_context *ctx = (test_context *)opaque;
    assert(record->transaction_id != 0u);
    ++ctx->persists;
    return ctx->persist_ok;
}
static bool arm(dak_aur_slot slot, void *opaque) {
    test_context *ctx = (test_context *)opaque;
    assert(slot == DAK_AUR_SLOT_B);
    ++ctx->arms;
    return ctx->arm_ok;
}
static bool restore(dak_aur_slot slot, void *opaque) {
    test_context *ctx = (test_context *)opaque;
    assert(slot == DAK_AUR_SLOT_A);
    ++ctx->restores;
    return true;
}
static bool mark_good(dak_aur_slot slot, void *opaque) {
    test_context *ctx = (test_context *)opaque;
    assert(slot == DAK_AUR_SLOT_B);
    ++ctx->marks;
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
    m.sha256[DAK_AUR_DIGEST_HEX_LENGTH] = '\\0';
    m.format_version = 1u;
    m.security_epoch = 2u;
    return m;
}

static dak_aur_policy policy(void) {
    dak_aur_policy p;
    memset(&p, 0, sizeof(p));
    p.architecture = "x86_64";
    p.installed_version.part[0] = 1u;
    p.installed_version.part[1] = 3u;
    p.installed_version.part[2] = 0u;
    p.installed_sequence = 13u;
    p.minimum_security_epoch = 2u;
    p.maximum_payload_size = 4096u;
    p.available_inactive_bytes = 4096u;
    p.active_slot = DAK_AUR_SLOT_A;
    return p;
}

static dak_aur_ops ops(test_context *ctx) {
    dak_aur_ops o = {verify_manifest, write_slot, verify_slot, persist,
                     arm, restore, mark_good, ctx};
    return o;
}

int main(void) {
    test_context ctx = {0u, 0u, 0u, 0u, 0u, 0u,
                        true, true, true, true, true};
    dak_aur_manifest m = manifest();
    dak_aur_policy p = policy();
    dak_aur_ops o = ops(&ctx);
    dak_aur_record r;

    assert(dak_aur_validate_manifest(&m) == DAK_AUR_OK);
    assert(dak_aur_compare_version(&m.version, &p.installed_version) == 1);
    assert(dak_aur_inactive_slot(DAK_AUR_SLOT_A) == DAK_AUR_SLOT_B);
    assert(dak_aur_admit(&m, &p, &o) == DAK_AUR_OK);

    assert(dak_aur_stage_and_arm(&m, &p, &o, 55u, &r) == DAK_AUR_OK);
    assert(r.phase == DAK_AUR_PHASE_BOOT_PENDING);
    assert(ctx.writes == 1u && ctx.verifies == 1u && ctx.arms == 1u);
    assert(ctx.persists == 2u);

    assert(dak_aur_confirm_boot(&o, &r, DAK_AUR_SLOT_B) == DAK_AUR_OK);
    assert(r.phase == DAK_AUR_PHASE_CONFIRMED && ctx.marks == 1u);

    m.sequence = p.installed_sequence;
    assert(dak_aur_admit(&m, &p, &o) == DAK_AUR_SEQUENCE_ROLLBACK);
    m = manifest();
    ctx.signature_ok = false;
    assert(dak_aur_admit(&m, &p, &o) == DAK_AUR_UNTRUSTED_SIGNATURE);
    ctx.signature_ok = true;
    m.architecture[0] = 'a';
    assert(dak_aur_admit(&m, &p, &o) == DAK_AUR_WRONG_ARCHITECTURE);

    m = manifest();
    m.sha256[0] = 'z';
    assert(dak_aur_validate_manifest(&m) == DAK_AUR_INVALID_MANIFEST);

    m = manifest();
    p.maximum_payload_size = 512u;
    assert(dak_aur_admit(&m, &p, &o) == DAK_AUR_RESOURCE_LIMIT);
    p.maximum_payload_size = 4096u;

    m = manifest();
    p.minimum_security_epoch = 3u;
    assert(dak_aur_admit(&m, &p, &o) == DAK_AUR_DOWNGRADE);
    p.minimum_security_epoch = 2u;

    m = manifest();
    ctx.arm_ok = false;
    assert(dak_aur_stage_and_arm(&m, &p, &o, 56u, &r) ==
           DAK_AUR_BOOT_CONTROL_FAILED);
    assert(ctx.restores == 1u);

    ctx.arm_ok = true;
    assert(dak_aur_stage_and_arm(&m, &p, &o, 57u, &r) == DAK_AUR_OK);
    r.attempt_limit = 1u;
    assert(dak_aur_report_boot_failure(&o, &r, DAK_AUR_SLOT_B) == DAK_AUR_OK);
    assert(r.phase == DAK_AUR_PHASE_ROLLED_BACK);

    puts("DAK AUR update contract tests passed");
    return 0;
}
