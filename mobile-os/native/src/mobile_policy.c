#include <dak/mobile_policy.h>

#include <limits.h>
#include <string.h>

#define DAK_CONTEXT_ALL_SOURCES ((uint32_t)( \
    DAK_CONTEXT_SOURCE_BLUETOOTH_BEACON | \
    DAK_CONTEXT_SOURCE_WIFI_PROFILE | \
    DAK_CONTEXT_SOURCE_CALENDAR | \
    DAK_CONTEXT_SOURCE_STATIONARY_MOTION | \
    DAK_CONTEXT_SOURCE_BEDTIME_SCHEDULE))
#define DAK_SANDBOX_ALL_CAPABILITIES ((uint32_t)( \
    DAK_SANDBOX_CAP_FILES_READ | DAK_SANDBOX_CAP_NETWORK | \
    DAK_SANDBOX_CAP_CAMERA | DAK_SANDBOX_CAP_MICROPHONE | \
    DAK_SANDBOX_CAP_CONTACTS | DAK_SANDBOX_CAP_SMS))

static uint32_t dak_context_candidate(const dak_mobile_context_input_v1 *input)
{
    const uint32_t environment = input->active_sources &
        (DAK_CONTEXT_SOURCE_BLUETOOTH_BEACON | DAK_CONTEXT_SOURCE_WIFI_PROFILE);
    const uint32_t schedule = input->active_sources &
        (DAK_CONTEXT_SOURCE_CALENDAR | DAK_CONTEXT_SOURCE_BEDTIME_SCHEDULE);
    const uint32_t motion = input->active_sources & DAK_CONTEXT_SOURCE_STATIONARY_MOTION;
    uint32_t classes = 0u;

    if (environment != 0u) {
        ++classes;
    }
    if (schedule != 0u) {
        ++classes;
    }
    if (motion != 0u) {
        ++classes;
    }
    return classes >= 2u ? 1u : 0u;
}

dak_mobile_status dak_mobile_context_update(
    dak_mobile_context_state_v1 *state,
    const dak_mobile_context_input_v1 *input,
    uint32_t *quiet_enabled_out)
{
    uint32_t candidate;
    uint64_t hold_ms;

    if (state == NULL || input == NULL || quiet_enabled_out == NULL) {
        return DAK_MOBILE_INVALID_ARGUMENT;
    }
    if (state->initialized > 1u || state->quiet_enabled > 1u ||
        state->candidate_quiet > 1u) {
        return DAK_MOBILE_OUT_OF_RANGE;
    }
    if ((input->observed_sources & ~DAK_CONTEXT_ALL_SOURCES) != 0u ||
        (input->active_sources & ~input->observed_sources) != 0u ||
        input->monotonic_ms == 0u ||
        input->enter_hold_ms < DAK_MOBILE_CONTEXT_MIN_HOLD_MS ||
        input->enter_hold_ms > DAK_MOBILE_CONTEXT_MAX_HOLD_MS ||
        input->exit_hold_ms < DAK_MOBILE_CONTEXT_MIN_HOLD_MS ||
        input->exit_hold_ms > DAK_MOBILE_CONTEXT_MAX_HOLD_MS) {
        return DAK_MOBILE_OUT_OF_RANGE;
    }
    if (state->initialized != 0u && input->monotonic_ms < state->last_observed_ms) {
        return DAK_MOBILE_STATE_CONFLICT;
    }

    candidate = dak_context_candidate(input);
    if (state->initialized == 0u) {
        state->initialized = 1u;
        state->candidate_quiet = candidate;
        state->candidate_since_ms = input->monotonic_ms;
        state->last_observed_ms = input->monotonic_ms;
        *quiet_enabled_out = state->quiet_enabled;
        return DAK_MOBILE_OK;
    }

    if (candidate != state->candidate_quiet) {
        state->candidate_quiet = candidate;
        state->candidate_since_ms = input->monotonic_ms;
    }
    state->last_observed_ms = input->monotonic_ms;

    if (candidate == state->quiet_enabled) {
        state->candidate_since_ms = input->monotonic_ms;
        *quiet_enabled_out = state->quiet_enabled;
        return DAK_MOBILE_OK;
    }

    hold_ms = candidate != 0u ? input->enter_hold_ms : input->exit_hold_ms;
    if (input->monotonic_ms - state->candidate_since_ms >= hold_ms) {
        state->quiet_enabled = candidate;
        state->candidate_since_ms = input->monotonic_ms;
    }
    *quiet_enabled_out = state->quiet_enabled;
    return DAK_MOBILE_OK;
}

dak_mobile_status dak_mobile_outbox_enqueue(
    dak_mobile_outbox_item_v1 *item,
    uint64_t item_id,
    uint64_t now_ms,
    uint64_t undo_window_ms)
{
    if (item == NULL || item_id == 0u || now_ms == 0u) {
        return DAK_MOBILE_INVALID_ARGUMENT;
    }
    if (undo_window_ms < DAK_MOBILE_OUTBOX_MIN_UNDO_MS ||
        undo_window_ms > DAK_MOBILE_OUTBOX_MAX_UNDO_MS ||
        UINT64_MAX - now_ms < undo_window_ms) {
        return DAK_MOBILE_OUT_OF_RANGE;
    }
    if (item->state > (uint32_t)DAK_OUTBOX_CANCELLED) {
        return DAK_MOBILE_OUT_OF_RANGE;
    }
    if (item->state == (uint32_t)DAK_OUTBOX_QUEUED ||
        item->state == (uint32_t)DAK_OUTBOX_READY ||
        item->state == (uint32_t)DAK_OUTBOX_IN_FLIGHT) {
        return DAK_MOBILE_STATE_CONFLICT;
    }
    item->item_id = item_id;
    item->created_at_ms = now_ms;
    item->send_after_ms = now_ms + undo_window_ms;
    item->state = (uint32_t)DAK_OUTBOX_QUEUED;
    item->reserved = 0u;
    return DAK_MOBILE_OK;
}

dak_mobile_status dak_mobile_outbox_poll(dak_mobile_outbox_item_v1 *item, uint64_t now_ms)
{
    if (item == NULL || now_ms == 0u) {
        return DAK_MOBILE_INVALID_ARGUMENT;
    }
    if (item->state != (uint32_t)DAK_OUTBOX_QUEUED) {
        return DAK_MOBILE_STATE_CONFLICT;
    }
    if (now_ms < item->created_at_ms) {
        return DAK_MOBILE_STATE_CONFLICT;
    }
    if (now_ms >= item->send_after_ms) {
        item->state = (uint32_t)DAK_OUTBOX_READY;
    }
    return DAK_MOBILE_OK;
}

dak_mobile_status dak_mobile_outbox_cancel(dak_mobile_outbox_item_v1 *item)
{
    if (item == NULL) {
        return DAK_MOBILE_INVALID_ARGUMENT;
    }
    if (item->state != (uint32_t)DAK_OUTBOX_QUEUED &&
        item->state != (uint32_t)DAK_OUTBOX_READY) {
        return DAK_MOBILE_STATE_CONFLICT;
    }
    item->state = (uint32_t)DAK_OUTBOX_CANCELLED;
    return DAK_MOBILE_OK;
}

dak_mobile_status dak_mobile_outbox_claim(dak_mobile_outbox_item_v1 *item)
{
    if (item == NULL) {
        return DAK_MOBILE_INVALID_ARGUMENT;
    }
    if (item->state != (uint32_t)DAK_OUTBOX_READY) {
        return DAK_MOBILE_STATE_CONFLICT;
    }
    item->state = (uint32_t)DAK_OUTBOX_IN_FLIGHT;
    return DAK_MOBILE_OK;
}

dak_mobile_status dak_mobile_outbox_complete(dak_mobile_outbox_item_v1 *item, uint32_t success)
{
    if (item == NULL || success > 1u) {
        return DAK_MOBILE_INVALID_ARGUMENT;
    }
    if (item->state != (uint32_t)DAK_OUTBOX_IN_FLIGHT) {
        return DAK_MOBILE_STATE_CONFLICT;
    }
    item->state = success != 0u ? (uint32_t)DAK_OUTBOX_SENT : (uint32_t)DAK_OUTBOX_READY;
    return DAK_MOBILE_OK;
}

dak_mobile_status dak_mobile_power_evaluate(
    const dak_mobile_power_request_v1 *request,
    dak_mobile_power_grant_v1 *grant)
{
    uint32_t reasons = 0u;
    uint32_t allowed = 1u;

    if (request == NULL || grant == NULL) {
        return DAK_MOBILE_INVALID_ARGUMENT;
    }
    memset(grant, 0, sizeof(*grant));
    if (request->job_class < (uint32_t)DAK_JOB_CRITICAL_NOTIFICATION ||
        request->job_class > (uint32_t)DAK_JOB_INDEXING ||
        request->battery_permille > 1000u ||
        request->thermal_state > (uint32_t)DAK_THERMAL_CRITICAL ||
        request->metered_network > 1u || request->data_saver > 1u ||
        request->requested_runtime_ms == 0u || request->requested_bytes == 0u) {
        return DAK_MOBILE_OUT_OF_RANGE;
    }
    if (request->remaining_runtime_ms == 0u) {
        reasons |= DAK_POWER_REASON_TIME_BUDGET;
        allowed = 0u;
    }
    if (request->remaining_bytes == 0u) {
        reasons |= DAK_POWER_REASON_BYTE_BUDGET;
        allowed = 0u;
    }

    if (request->job_class == (uint32_t)DAK_JOB_SYNC) {
        if (request->battery_permille <= 150u) {
            reasons |= DAK_POWER_REASON_LOW_BATTERY;
            allowed = 0u;
        }
        if (request->thermal_state >= (uint32_t)DAK_THERMAL_SERIOUS) {
            reasons |= DAK_POWER_REASON_THERMAL;
            allowed = 0u;
        }
        if (request->metered_network != 0u) {
            reasons |= DAK_POWER_REASON_METERED;
            allowed = 0u;
        }
        if (request->data_saver != 0u) {
            reasons |= DAK_POWER_REASON_DATA_SAVER;
            allowed = 0u;
        }
    } else if (request->job_class == (uint32_t)DAK_JOB_INDEXING) {
        if (request->battery_permille <= 300u) {
            reasons |= DAK_POWER_REASON_LOW_BATTERY;
            allowed = 0u;
        }
        if (request->thermal_state >= (uint32_t)DAK_THERMAL_MODERATE) {
            reasons |= DAK_POWER_REASON_THERMAL;
            allowed = 0u;
        }
        if (request->metered_network != 0u || request->data_saver != 0u) {
            reasons |= request->metered_network != 0u ? DAK_POWER_REASON_METERED : 0u;
            reasons |= request->data_saver != 0u ? DAK_POWER_REASON_DATA_SAVER : 0u;
            allowed = 0u;
        }
    }

    grant->granted = allowed;
    grant->reason_mask = reasons;
    if (allowed != 0u) {
        grant->runtime_ms = request->requested_runtime_ms < request->remaining_runtime_ms
            ? request->requested_runtime_ms : request->remaining_runtime_ms;
        grant->bytes = request->requested_bytes < request->remaining_bytes
            ? request->requested_bytes : request->remaining_bytes;
    }
    return DAK_MOBILE_OK;
}

dak_mobile_status dak_mobile_collection_add(
    dak_mobile_file_link_v1 *links,
    size_t capacity,
    size_t *count,
    uint64_t file_id,
    uint64_t collection_id,
    uint32_t original_present)
{
    size_t index;

    if (links == NULL || count == NULL || file_id == 0u || collection_id == 0u ||
        original_present > 1u) {
        return DAK_MOBILE_INVALID_ARGUMENT;
    }
    if (capacity > (size_t)DAK_MOBILE_MAX_COLLECTION_LINKS || *count > capacity) {
        return DAK_MOBILE_OUT_OF_RANGE;
    }
    if (original_present == 0u) {
        return DAK_MOBILE_NOT_READY;
    }
    for (index = 0u; index < *count; ++index) {
        if (links[index].file_id == file_id && links[index].collection_id == collection_id) {
            return DAK_MOBILE_STATE_CONFLICT;
        }
    }
    if (*count == capacity) {
        return DAK_MOBILE_CAPACITY;
    }
    links[*count].file_id = file_id;
    links[*count].collection_id = collection_id;
    links[*count].flags = 0u;
    links[*count].reserved = 0u;
    ++(*count);
    return DAK_MOBILE_OK;
}

dak_mobile_status dak_mobile_collection_remove(
    dak_mobile_file_link_v1 *links,
    size_t capacity,
    size_t *count,
    uint64_t file_id,
    uint64_t collection_id)
{
    size_t index;

    if (links == NULL || count == NULL || file_id == 0u || collection_id == 0u) {
        return DAK_MOBILE_INVALID_ARGUMENT;
    }
    if (capacity > (size_t)DAK_MOBILE_MAX_COLLECTION_LINKS || *count > capacity) {
        return DAK_MOBILE_OUT_OF_RANGE;
    }
    for (index = 0u; index < *count; ++index) {
        if (links[index].file_id == file_id && links[index].collection_id == collection_id) {
            size_t move_count = *count - index - 1u;
            if (move_count != 0u) {
                (void)memmove(&links[index], &links[index + 1u], move_count * sizeof(*links));
            }
            --(*count);
            memset(&links[*count], 0, sizeof(*links));
            return DAK_MOBILE_OK;
        }
    }
    return DAK_MOBILE_NOT_READY;
}

dak_mobile_status dak_mobile_collection_mark_original_deleted(
    dak_mobile_file_link_v1 *links,
    size_t capacity,
    size_t count,
    uint64_t file_id,
    size_t *marked_count)
{
    size_t index;
    size_t marked = 0u;

    if (links == NULL || marked_count == NULL || file_id == 0u) {
        return DAK_MOBILE_INVALID_ARGUMENT;
    }
    if (capacity > (size_t)DAK_MOBILE_MAX_COLLECTION_LINKS || count > capacity) {
        return DAK_MOBILE_OUT_OF_RANGE;
    }
    for (index = 0u; index < count; ++index) {
        if (links[index].file_id == file_id &&
            (links[index].flags & DAK_FILE_LINK_ORIGINAL_MISSING) == 0u) {
            links[index].flags |= DAK_FILE_LINK_ORIGINAL_MISSING;
            ++marked;
        }
    }
    *marked_count = marked;
    return DAK_MOBILE_OK;
}

dak_mobile_status dak_mobile_one_hand_evaluate(
    uint32_t grip_side,
    uint32_t grip_confidence_permille,
    dak_mobile_one_hand_profile_v1 *profile)
{
    if (profile == NULL) {
        return DAK_MOBILE_INVALID_ARGUMENT;
    }
    if (grip_side > (uint32_t)DAK_GRIP_RIGHT || grip_confidence_permille > 1000u) {
        return DAK_MOBILE_OUT_OF_RANGE;
    }
    memset(profile, 0, sizeof(*profile));
    if (grip_side != (uint32_t)DAK_GRIP_NONE && grip_confidence_permille >= 750u) {
        profile->active = 1u;
        profile->side = grip_side;
        profile->touch_scale_permille = 1250u;
    }
    return DAK_MOBILE_OK;
}

dak_mobile_status dak_mobile_audit_record(
    dak_mobile_audit_counter_v1 *counter,
    uint64_t app_id,
    uint64_t day_id,
    uint32_t kind)
{
    if (counter == NULL || app_id == 0u || day_id == 0u) {
        return DAK_MOBILE_INVALID_ARGUMENT;
    }
    if (kind >= (uint32_t)DAK_MOBILE_AUDIT_KIND_COUNT) {
        return DAK_MOBILE_OUT_OF_RANGE;
    }
    if (counter->app_id != app_id || counter->day_id != day_id) {
        memset(counter, 0, sizeof(*counter));
        counter->app_id = app_id;
        counter->day_id = day_id;
    }
    if (counter->counts[kind] != UINT64_MAX) {
        ++counter->counts[kind];
    }
    return DAK_MOBILE_OK;
}

dak_mobile_status dak_mobile_focus_evaluate_call(
    dak_mobile_focus_state_v1 *state,
    uint32_t focus_active,
    uint32_t allow_listed,
    uint64_t opaque_caller_token,
    uint64_t now_ms,
    uint32_t *decision_out)
{
    uint32_t decision = (uint32_t)DAK_CALL_DIGEST;
    uint32_t repeat = 0u;

    if (state == NULL || decision_out == NULL || opaque_caller_token == 0u || now_ms == 0u ||
        focus_active > 1u || allow_listed > 1u) {
        return DAK_MOBILE_INVALID_ARGUMENT;
    }
    if (state->has_last_call > 1u ||
        (state->has_last_call != 0u && now_ms < state->last_call_ms)) {
        return DAK_MOBILE_STATE_CONFLICT;
    }
    if (state->has_last_call != 0u && state->last_caller_token == opaque_caller_token &&
        now_ms - state->last_call_ms <= DAK_MOBILE_FOCUS_REPEAT_WINDOW_MS) {
        repeat = 1u;
    }
    if (focus_active == 0u || allow_listed != 0u || repeat != 0u) {
        decision = (uint32_t)DAK_CALL_ALLOW;
    }
    state->last_caller_token = opaque_caller_token;
    state->last_call_ms = now_ms;
    state->has_last_call = 1u;
    *decision_out = decision;
    return DAK_MOBILE_OK;
}

dak_mobile_status dak_mobile_vision_admit(const dak_mobile_vision_request_v1 *request)
{
    if (request == NULL || request->model_ready > 1u || request->local_only > 1u) {
        return DAK_MOBILE_INVALID_ARGUMENT;
    }
    if (request->document_bytes == 0u || request->max_document_bytes == 0u ||
        request->max_document_bytes > DAK_MOBILE_VISION_MAX_DOCUMENT_BYTES ||
        request->document_bytes > request->max_document_bytes) {
        return DAK_MOBILE_OUT_OF_RANGE;
    }
    if (request->local_only == 0u) {
        return DAK_MOBILE_STATE_CONFLICT;
    }
    if (request->model_ready == 0u) {
        return DAK_MOBILE_NOT_READY;
    }
    return DAK_MOBILE_OK;
}

dak_mobile_status dak_mobile_color_evaluate(
    uint32_t ambient_lux,
    uint32_t minute_of_day,
    uint32_t user_strength_permille,
    dak_mobile_color_profile_v1 *profile)
{
    uint32_t night_permille;
    uint32_t ambient_dim_permille;
    uint32_t intensity;
    uint32_t warmth;
    uint32_t white_reduction;

    if (profile == NULL) {
        return DAK_MOBILE_INVALID_ARGUMENT;
    }
    if (ambient_lux > 120000u || minute_of_day >= 1440u || user_strength_permille > 1000u) {
        return DAK_MOBILE_OUT_OF_RANGE;
    }

    if (minute_of_day >= 1080u || minute_of_day < 360u) {
        night_permille = 1000u;
    } else if (minute_of_day < 480u) {
        night_permille = 1000u - ((minute_of_day - 360u) * 1000u / 120u);
    } else if (minute_of_day < 1020u) {
        night_permille = 0u;
    } else {
        night_permille = (minute_of_day - 1020u) * 1000u / 60u;
    }

    if (ambient_lux >= 500u) {
        ambient_dim_permille = 0u;
    } else {
        ambient_dim_permille = 1000u - (ambient_lux * 1000u / 500u);
    }
    intensity = user_strength_permille * (500u + (night_permille / 2u)) / 1000u;
    warmth = intensity * (500u + ambient_dim_permille / 2u) / 1000u;
    white_reduction = warmth * 120u / 1000u;

    profile->warmth_permille = warmth;
    profile->white_luma_permille = 1000u - white_reduction;
    profile->black_luma_permille = 10u + warmth * 20u / 1000u;
    profile->contrast_trim_permille = warmth * 160u / 1000u;
    return DAK_MOBILE_OK;
}

dak_mobile_status dak_mobile_sandbox_evaluate(
    const dak_mobile_sandbox_request_v1 *request,
    dak_mobile_sandbox_result_v1 *result)
{
    if (request == NULL || result == NULL) {
        return DAK_MOBILE_INVALID_ARGUMENT;
    }
    memset(result, 0, sizeof(*result));
    if (request->isolation_ready > 1u ||
        ((request->requested_capabilities | request->policy_capabilities |
          request->user_approved_capabilities) & ~DAK_SANDBOX_ALL_CAPABILITIES) != 0u) {
        return DAK_MOBILE_OUT_OF_RANGE;
    }
    if (request->isolation_ready == 0u) {
        return DAK_MOBILE_NOT_READY;
    }
    result->launch_allowed = 1u;
    result->granted_capabilities = request->requested_capabilities &
        request->policy_capabilities & request->user_approved_capabilities;
    return DAK_MOBILE_OK;
}

dak_mobile_status dak_mobile_hibernation_evaluate(
    const dak_mobile_hibernation_request_v1 *request,
    uint32_t *eligible_out)
{
    const uint64_t threshold = DAK_MOBILE_HIBERNATE_DAYS * UINT64_C(86400);

    if (request == NULL || eligible_out == NULL) {
        return DAK_MOBILE_INVALID_ARGUMENT;
    }
    if (request->user_exempt > 1u || request->active_call > 1u ||
        request->pending_critical_work > 1u || request->state_saved > 1u ||
        request->now_utc_seconds < request->last_foreground_utc_seconds) {
        return DAK_MOBILE_OUT_OF_RANGE;
    }
    *eligible_out = 0u;
    if (request->user_exempt != 0u || request->active_call != 0u ||
        request->pending_critical_work != 0u || request->state_saved == 0u) {
        return DAK_MOBILE_OK;
    }
    if (request->now_utc_seconds - request->last_foreground_utc_seconds >= threshold) {
        *eligible_out = 1u;
    }
    return DAK_MOBILE_OK;
}

dak_mobile_status dak_mobile_subscription_reminder_due(
    uint64_t now_utc_seconds,
    uint64_t billing_due_utc_seconds,
    uint32_t user_confirmed,
    uint32_t *due_out)
{
    if (due_out == NULL || user_confirmed > 1u) {
        return DAK_MOBILE_INVALID_ARGUMENT;
    }
    *due_out = 0u;
    if (user_confirmed == 0u || billing_due_utc_seconds <= now_utc_seconds) {
        return DAK_MOBILE_OK;
    }
    if (billing_due_utc_seconds - now_utc_seconds <= DAK_MOBILE_SUBSCRIPTION_REMINDER_SECONDS) {
        *due_out = 1u;
    }
    return DAK_MOBILE_OK;
}

dak_mobile_status dak_mobile_simplicity_evaluate(
    const dak_mobile_simplicity_request_v1 *request,
    dak_mobile_simplicity_result_v1 *result)
{
    if (request == NULL || result == NULL) {
        return DAK_MOBILE_INVALID_ARGUMENT;
    }
    memset(result, 0, sizeof(*result));
    if (request->manual_enabled > 1u || request->schedule_active > 1u ||
        request->user_comfort_trigger > 1u || request->selected_app_count > 256u) {
        return DAK_MOBILE_OUT_OF_RANGE;
    }
    result->enabled = request->manual_enabled | request->schedule_active |
        request->user_comfort_trigger;
    if (result->enabled != 0u) {
        if (request->selected_app_count < 4u) {
            return DAK_MOBILE_OUT_OF_RANGE;
        }
        result->visible_app_count = request->selected_app_count < 6u
            ? request->selected_app_count : 6u;
        result->hide_badges = 1u;
        result->large_text = 1u;
    }
    return DAK_MOBILE_OK;
}
