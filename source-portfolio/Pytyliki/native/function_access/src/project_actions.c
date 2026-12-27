#include "ivh/function_access.h"
#include "processor.h"
#include "cpu_suite.h"
#include "processor_studio.h"
#include "neuro_suite.h"

#include <inttypes.h>
#include <stdio.h>
#include <string.h>

int fa_project_action_available(const char *id)
{
    return id != NULL &&
        (strcmp(id, "cpu-profile") == 0 ||
         strcmp(id, "cpu-suite-pro-78") == 0 ||
         strcmp(id, "processor-benchmark") == 0 ||
         strcmp(id, "processor-studio-catalog") == 0 ||
         strcmp(id, "processor-studio-run") == 0 ||
         strcmp(id, "neuro-suite-catalog") == 0 ||
         strcmp(id, "neuro-suite-contract-check") == 0 ||
         strcmp(id, "neuro-suite-demo-infer") == 0);
}

fa_action_result fa_project_action(const char *id, const char *request,
                                   char *output, size_t output_capacity)
{
    (void)request;
    if (id == NULL || output == NULL || output_capacity == 0u) {
        return FA_ACTION_INVALID_ARGUMENT;
    }

    if (strcmp(id, "cpu-profile") == 0) {
        pl_processor_snapshot profile;
        if (pl_processor_scan(&profile) != 0) {
            (void)snprintf(output, output_capacity,
                "CPU capability scan failed or is unavailable on this host.");
            return FA_ACTION_FAILED;
        }
        (void)snprintf(output, output_capacity,
            "CPU: %s / %s\nVendor: %s\nLogical CPUs: %u\n"
            "Physical memory: %" PRIu64 " MiB\nAvailable memory: %" PRIu64 " MiB\n"
            "SSE2=%u SSE4.2=%u AVX=%u AVX2=%u AVX512F=%u AES=%u FMA=%u\n"
            "Read-only capability scan; no firmware, clock or device state changed.",
            profile.architecture, profile.base.model, profile.base.vendor,
            profile.base.logical_cpus, profile.physical_memory_mib,
            profile.available_memory_mib, profile.sse2, profile.sse42,
            profile.avx, profile.avx2, profile.avx512f, profile.aes, profile.fma);
        return FA_ACTION_OK;
    }

    if (strcmp(id, "cpu-suite-pro-78") == 0) {
        const pl_cpu_suite_module *modules = NULL;
        const size_t count = pl_cpu_suite_catalog(&modules);
        size_t index;
        size_t used;
        if (modules == NULL || count != PL_CPU_SUITE_MODULE_COUNT) {
            (void)snprintf(output, output_capacity,
                "CPU Suite registry validation failed: expected %u descriptors, got %zu.",
                (unsigned)PL_CPU_SUITE_MODULE_COUNT, count);
            return FA_ACTION_FAILED;
        }
        (void)snprintf(output, output_capacity,
            "CPU Suite Pro: %zu registered descriptors.\n", count);
        for (index = 0u; index < count && index < 78u; ++index) {
            used = strlen(output);
            if (used >= output_capacity) {
                return FA_ACTION_BUFFER_TOO_SMALL;
            }
            (void)snprintf(output + used, output_capacity - used,
                "%02u  %-36s  %s\n", (unsigned)modules[index].id,
                modules[index].name,
                pl_cpu_suite_domain_name(modules[index].domain));
        }
        (void)snprintf(output + strlen(output),
            output_capacity - strlen(output),
            "Descriptors are catalogue entries; live hardware providers remain platform-specific.");
        return FA_ACTION_OK;
    }

    if (strcmp(id, "processor-benchmark") == 0) {
        pl_suite_result result;
        if (pl_processor_benchmark_suite(UINT64_C(1000000), 1u, 1u, &result) != 0) {
            (void)snprintf(output, output_capacity, "Bounded processor benchmark failed.");
            return FA_ACTION_FAILED;
        }
        (void)snprintf(output, output_capacity,
            "Integer: %.2f ms\nMemory: %.2f ms\nMatrix: %.2f ms\n"
            "Checksum: %" PRIu64 "\nIntegrity: %s\n"
            "Local comparative measurement; not a processor certification.",
            result.integer_ms, result.memory_ms, result.matrix_ms,
            result.checksum, result.integrity_ok ? "PASS" : "CHECK");
        return FA_ACTION_OK;
    }


    if (strcmp(id, "processor-studio-catalog") == 0) {
        size_t count = 0u;
        const pl_processor_studio_domain_descriptor *domains =
            pl_processor_studio_catalog(&count);
        size_t index;
        size_t used;
        if (domains == NULL || count != PL_PROCESSOR_STUDIO_DOMAIN_COUNT) {
            (void)snprintf(output, output_capacity,
                "Processor Studio catalogue invalid: expected %u domains, got %zu.",
                (unsigned)PL_PROCESSOR_STUDIO_DOMAIN_COUNT, count);
            return FA_ACTION_FAILED;
        }
        (void)snprintf(output, output_capacity,
            "Processor Studio: %zu native logical domains.\n", count);
        for (index = 0u; index < count; ++index) {
            used = strlen(output);
            if (used >= output_capacity) return FA_ACTION_BUFFER_TOO_SMALL;
            (void)snprintf(output + used, output_capacity - used,
                "%02u  %-24s  %-22s  %s\n",
                (unsigned)domains[index].id,
                domains[index].environment,
                domains[index].engineering_focus,
                domains[index].layer_name);
        }
        (void)snprintf(output + strlen(output), output_capacity - strlen(output),
            "Logical bounded model only: no physical memory, MMIO, DMA or worker threads are used.");
        return FA_ACTION_OK;
    }

    if (strcmp(id, "processor-studio-run") == 0) {
        pl_processor_studio studio;
        pl_processor_studio_config config;
        pl_processor_studio_error error;
        pl_processor_studio_report report;
        pl_processor_studio_status status;
        const uint32_t rights = PL_PROCESSOR_STUDIO_RIGHT_ALL;
        const uint32_t mask = PL_PROCESSOR_STUDIO_DOMAIN_MASK;
        size_t assignment_count = 0u;
        uint32_t committed_domains = 0u;
        uint32_t mask_scan;

        pl_processor_studio_default_config(&config);
        status = pl_processor_studio_init(&studio, &config, &error);
        if (status != PL_PROCESSOR_STUDIO_OK) goto studio_failed;
        status = pl_processor_studio_begin(&studio, studio.generation, rights, &error);
        if (status != PL_PROCESSOR_STUDIO_OK) goto studio_failed;
        status = pl_processor_studio_plan(&studio, mask, rights, &assignment_count, &error);
        if (status != PL_PROCESSOR_STUDIO_OK) {
            (void)pl_processor_studio_rollback(&studio, rights, NULL);
            goto studio_failed;
        }
        status = pl_processor_studio_execute(&studio, mask, rights, &error);
        if (status != PL_PROCESSOR_STUDIO_OK) {
            (void)pl_processor_studio_rollback(&studio, rights, NULL);
            goto studio_failed;
        }
        status = pl_processor_studio_commit(&studio, studio.generation, rights, &error);
        if (status != PL_PROCESSOR_STUDIO_OK) goto studio_failed;
        status = pl_processor_studio_get_report(&studio, rights, &report, &error);
        if (status != PL_PROCESSOR_STUDIO_OK) goto studio_failed;
        for (mask_scan = report.committed_domain_mask;
             mask_scan != 0u; mask_scan >>= 1u) {
            committed_domains += mask_scan & 1u;
        }
        (void)snprintf(output, output_capacity,
            "Processor Studio transaction: committed.\n"
            "Domains committed: %u / %u\nAssignments: %zu\nGeneration: %u\n"
            "Domain fold: 0x%016" PRIx64 "\nMatrix fold: 0x%016" PRIx64 "\n"
            "Sweep digest: 0x%016" PRIx64 "\nTournament value: 0x%016" PRIx64 "\n"
            "Physical memory accessed: %s\nMMIO accessed: %s\nDMA submitted: %s\n"
            "Threads spawned: %s\n",
            (unsigned)committed_domains,
            (unsigned)PL_PROCESSOR_STUDIO_DOMAIN_COUNT, assignment_count,
            report.generation, report.domain_fold, report.matrix_fold,
            report.sweep_digest, report.tournament_value,
            report.physical_memory_accessed ? "yes" : "no",
            report.mmio_accessed ? "yes" : "no",
            report.dma_submitted ? "yes" : "no",
            report.threads_spawned ? "yes" : "no");
        return FA_ACTION_OK;

studio_failed:
        (void)snprintf(output, output_capacity,
            "Processor Studio operation failed: %s (%s)",
            pl_processor_studio_status_name(status),
            error.message[0] != '\0' ? error.message : "no additional detail");
        return FA_ACTION_FAILED;
    }

    if (strcmp(id, "neuro-suite-catalog") == 0 ||
        strcmp(id, "neuro-suite-contract-check") == 0) {
        size_t count = pl_neuro_framework_count();
        size_t index;
        size_t used;
        if (count != 6u) {
            (void)snprintf(output, output_capacity,
                "Neuro Suite framework registry mismatch: expected 6, got %zu.", count);
            return FA_ACTION_FAILED;
        }
        (void)snprintf(output, output_capacity, "Neuro Suite frameworks: %zu\n", count);
        for (index = 1u; index < (size_t)PL_NEURO_FRAMEWORK_COUNT; ++index) {
            pl_neuro_framework_descriptor const *framework =
                pl_neuro_framework_get((pl_neuro_framework_id)index);
            pl_neuro_contract contract;
            if (framework == NULL) return FA_ACTION_FAILED;
            if (strcmp(id, "neuro-suite-contract-check") == 0 &&
                (pl_neuro_contract_default(framework->id, 0u, &contract) != 0 ||
                 pl_neuro_contract_validate(&contract) != 0)) {
                (void)snprintf(output, output_capacity,
                    "Neuro Suite contract rejected: %s", framework->name);
                return FA_ACTION_FAILED;
            }
            used = strlen(output);
            if (used >= output_capacity) return FA_ACTION_BUFFER_TOO_SMALL;
            (void)snprintf(output + used, output_capacity - used,
                "%s  |  %s  |  %s\n",
                framework->name, framework->neural_model,
                framework->contract_name);
        }
        if (strcmp(id, "neuro-suite-contract-check") == 0) {
            pl_neuro_privacy_policy policy = {PL_NEURO_ABI_VERSION, 0u, 0u, 0u, 0u, 0u};
            if (pl_neuro_ghostery_validate_privacy(&policy) != 0) {
                (void)snprintf(output + strlen(output),
                    output_capacity - strlen(output), "Privacy baseline rejected.");
                return FA_ACTION_FAILED;
            }
            used = strlen(output);
            if (used >= output_capacity) return FA_ACTION_BUFFER_TOO_SMALL;
            (void)snprintf(output + used, output_capacity - used,
                "All six default framework contracts validated.\n"
                "Ghostery privacy baseline: external transfer, telemetry, persistence, remote updates and dynamic code are all disabled.\n"
                "SELITOL remains a peer-manifest/quorum validator; no network I/O is performed.");
        }
        return FA_ACTION_OK;
    }

    if (strcmp(id, "neuro-suite-demo-infer") == 0) {
        pl_neuro_contract contract;
        pl_neuro_layer layer;
        pl_neuro_model model;
        pl_neuro_model_report model_report;
        double weights[2] = {0.5, 0.25};
        double biases[1] = {0.0};
        double input[2] = {2.0, 1.0};
        double result[1] = {0.0};
        double workspace[4] = {0.0, 0.0, 0.0, 0.0};
        layer.input_count = 2u;
        layer.output_count = 1u;
        layer.weights = weights;
        layer.biases = biases;
        layer.activation = PL_NEURO_ACTIVATION_LINEAR;
        model.abi_version = PL_NEURO_ABI_VERSION;
        model.framework = PL_NEURO_FRAMEWORK_SOKK;
        model.input_count = 2u;
        model.layer_count = 1u;
        model.layers = &layer;
        model.generation = 1u;
        if (pl_neuro_contract_default(PL_NEURO_FRAMEWORK_SOKK, 0u, &contract) != 0 ||
            pl_neuro_model_validate(&model, &contract, &model_report) != 0 ||
            pl_neuro_sokk_infer(&model, &contract, input, 2u, result, 1u,
                                workspace, 4u) != 0) {
            (void)snprintf(output, output_capacity, "Bounded Sokk inference demo failed validation or execution.");
            return FA_ACTION_FAILED;
        }
        (void)snprintf(output, output_capacity,
            "Native C deterministic Sokk inference completed.\n"
            "Model parameters: %zu\nInput: [%.2f, %.2f]\nOutput: [%.6f]\n"
            "This is an offline reference model, not a deployed NPU/GPU service.",
            model_report.parameter_count, input[0], input[1], result[0]);
        return FA_ACTION_OK;
    }

    return FA_ACTION_NOT_AVAILABLE;
}
