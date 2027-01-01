#include "observation_frame.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void require(int condition, const char *message) {
    if (!condition) {
        (void)fprintf(stderr, "FAILED: %s\n", message);
        exit(EXIT_FAILURE);
    }
}

static pl_observation_frame valid_frame(void) {
    pl_observation_frame frame;
    (void)memset(&frame, 0, sizeof frame);
    frame.schema_version = PL_OBSERVATION_FRAME_V1;
    (void)strcpy(frame.frame_id, "frame-0001");
    (void)strcpy(frame.captured_at_utc, "2026-12-05T00:00:00Z");
    (void)strcpy(frame.adapter_id, "adapter.simulator.v1");
    (void)strcpy(frame.device_id, "sensor.reference.1");
    frame.source_mode = PL_OBS_SOURCE_READ_ONLY;
    frame.clock.domain = PL_OBS_CLOCK_UTC;
    frame.clock.sync_state = PL_OBS_SYNC_SYNCHRONIZED;
    frame.clock.observed_at_ns = 1000000000u;
    frame.clock.uncertainty_ns = 1000u;
    frame.clock.has_estimated_drift = 1u;
    frame.clock.estimated_drift_ppm = 0.0;
    frame.measurement_count = 1u;
    (void)strcpy(frame.measurements[0].channel_id, "temperature.main");
    (void)strcpy(frame.measurements[0].quantity_id, "thermodynamic.temperature");
    (void)strcpy(frame.measurements[0].unit_ucum, "Cel");
    frame.measurements[0].value = 20.0;
    frame.measurements[0].has_value = 1u;
    frame.measurements[0].quality = PL_OBS_VALUE_VALID;
    frame.measurements[0].uncertainty_kind = PL_OBS_UNCERTAINTY_STANDARD;
    frame.measurements[0].uncertainty = 0.1;
    frame.payload_bytes = 128u;
    frame.deadline_ms = 100u;
    (void)strcpy(frame.payload_sha256,
                 "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa");
    return frame;
}

int main(void) {
    pl_observation_frame frame = valid_frame();
    require(pl_observation_frame_v1_validate(&frame) == PL_OBSERVATION_OK,
            "valid read-only observation must pass");

    frame.source_mode = 0;
    require(pl_observation_frame_v1_validate(&frame) == PL_OBSERVATION_INVALID,
            "unknown or writable source mode must be rejected");

    frame = valid_frame();
    frame.clock.sync_state = PL_OBS_SYNC_UNKNOWN;
    frame.clock.uncertainty_ns = 0u;
    require(pl_observation_frame_v1_validate(&frame) == PL_OBSERVATION_INVALID,
            "unknown clock without timing uncertainty must be rejected");

    frame = valid_frame();
    frame.measurements[0].quality = PL_OBS_VALUE_UNAVAILABLE;
    frame.measurements[0].has_value = 0u;
    frame.measurements[0].uncertainty_kind = PL_OBS_UNCERTAINTY_UNKNOWN;
    require(pl_observation_frame_v1_validate(&frame) == PL_OBSERVATION_OK,
            "unavailable measurements must remain explicit and must not be coerced to zero");

    frame = valid_frame();
    frame.measurements[0].quality = PL_OBS_VALUE_UNAVAILABLE;
    frame.measurements[0].has_value = 1u;
    require(pl_observation_frame_v1_validate(&frame) == PL_OBSERVATION_INVALID,
            "unavailable measurements must not carry an invented numeric value");

    frame = valid_frame();
    frame.measurements[0].value = NAN;
    require(pl_observation_frame_v1_validate(&frame) == PL_OBSERVATION_INVALID,
            "non-finite measurement must be rejected");

    frame = valid_frame();
    frame.payload_bytes = PL_OBSERVATION_MAX_FRAME_BYTES + 1u;
    require(pl_observation_frame_v1_validate(&frame) == PL_OBSERVATION_LIMIT,
            "oversized frame must be rejected");

    frame = valid_frame();
    frame.measurements[1] = frame.measurements[0];
    frame.measurement_count = 2u;
    require(pl_observation_frame_v1_validate(&frame) == PL_OBSERVATION_CONFLICT,
            "duplicate channel ids must be rejected");

    frame = valid_frame();
    frame.measurements[0].uncertainty_kind = PL_OBS_UNCERTAINTY_INTERVAL;
    frame.measurements[0].lower_bound = 3.0;
    frame.measurements[0].upper_bound = 2.0;
    require(pl_observation_frame_v1_validate(&frame) == PL_OBSERVATION_INVALID,
            "inverted uncertainty interval must be rejected");

    (void)puts("Pytyliki observation frame tests passed.");
    return EXIT_SUCCESS;
}
