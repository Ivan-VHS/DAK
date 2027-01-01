#include "robotics_swarm.h"

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

static pl_robotics_swarm_config base_config(void) {
    pl_robotics_swarm_config config;
    memset(&config, 0, sizeof(config));
    config.width = 100.0;
    config.height = 100.0;
    config.separation_radius = 10.0;
    config.alignment_radius = 10.0;
    config.cohesion_radius = 10.0;
    config.max_speed = 10.0;
    config.max_force = 10.0;
    config.attractor_x = 50.0;
    config.attractor_y = 50.0;
    return config;
}

static void test_separation(void) {
    const pl_robotics_swarm_agent agents[] = {
        { 1u, 50.0, 50.0, 0.0, 0.0 },
        { 2u, 55.0, 50.0, 0.0, 0.0 }
    };
    pl_robotics_swarm_config config = base_config();
    pl_robotics_swarm_state state;
    pl_robotics_swarm_metrics metrics;
    config.alignment_radius = 0.0;
    config.cohesion_radius = 0.0;
    config.separation_weight = 1.0;

    assert(pl_robotics_swarm_init(&state, &config, agents, 2u) == PL_ROBOTICS_OK);
    assert(pl_robotics_swarm_step(&state, 0.1, &metrics) == PL_ROBOTICS_OK);
    assert(state.agents[0].velocity_x < 0.0);
    assert(state.agents[1].velocity_x > 0.0);
    assert(metrics.agent_count == 2u);
    assert(metrics.average_neighbor_count == 1.0);
}

static void test_alignment(void) {
    const pl_robotics_swarm_agent agents[] = {
        { 1u, 20.0, 20.0, 2.0, 0.0 },
        { 2u, 25.0, 20.0, 0.0, 2.0 }
    };
    pl_robotics_swarm_config config = base_config();
    pl_robotics_swarm_state state;
    pl_robotics_swarm_metrics metrics;
    config.separation_radius = 0.0;
    config.cohesion_radius = 0.0;
    config.alignment_weight = 1.0;

    assert(pl_robotics_swarm_init(&state, &config, agents, 2u) == PL_ROBOTICS_OK);
    assert(pl_robotics_swarm_step(&state, 0.1, &metrics) == PL_ROBOTICS_OK);
    assert(state.agents[0].velocity_y > 0.0);
    assert(state.agents[1].velocity_x > 0.0);
}

static void test_cohesion(void) {
    const pl_robotics_swarm_agent agents[] = {
        { 1u, 20.0, 20.0, 0.0, 0.0 },
        { 2u, 30.0, 20.0, 0.0, 0.0 }
    };
    pl_robotics_swarm_config config = base_config();
    pl_robotics_swarm_state state;
    pl_robotics_swarm_metrics metrics;
    config.separation_radius = 0.0;
    config.alignment_radius = 0.0;
    config.cohesion_radius = 20.0;
    config.cohesion_weight = 1.0;

    assert(pl_robotics_swarm_init(&state, &config, agents, 2u) == PL_ROBOTICS_OK);
    assert(pl_robotics_swarm_step(&state, 0.1, &metrics) == PL_ROBOTICS_OK);
    assert(state.agents[0].velocity_x > 0.0);
    assert(state.agents[1].velocity_x < 0.0);
}

static void test_wrap_and_speed_limit(void) {
    const pl_robotics_swarm_agent agents[] = {
        { 7u, 99.0, 50.0, 8.0, 0.0 }
    };
    pl_robotics_swarm_config config = base_config();
    pl_robotics_swarm_state state;
    pl_robotics_swarm_metrics metrics;
    config.separation_radius = 0.0;
    config.alignment_radius = 0.0;
    config.cohesion_radius = 0.0;
    config.max_speed = 8.0;
    config.max_force = 0.0;

    assert(pl_robotics_swarm_init(&state, &config, agents, 1u) == PL_ROBOTICS_OK);
    assert(pl_robotics_swarm_step(&state, 0.25, &metrics) == PL_ROBOTICS_OK);
    assert(fabs(state.agents[0].x - 1.0) < 1.0e-9);
    assert(fabs(state.agents[0].velocity_x - 8.0) < 1.0e-9);
}

static void test_deterministic_replay(void) {
    const pl_robotics_swarm_agent agents[] = {
        { 1u, 20.0, 20.0, 1.0, 0.0 },
        { 2u, 25.0, 21.0, 0.0, 1.0 },
        { 3u, 22.0, 27.0, -1.0, 0.0 },
        { 4u, 60.0, 70.0, 0.0, -1.0 }
    };
    const pl_robotics_swarm_config config = base_config();
    pl_robotics_swarm_state first;
    pl_robotics_swarm_state second;
    pl_robotics_swarm_metrics first_metrics;
    pl_robotics_swarm_metrics second_metrics;
    size_t step;

    assert(pl_robotics_swarm_init(&first, &config, agents, 4u) == PL_ROBOTICS_OK);
    assert(pl_robotics_swarm_init(&second, &config, agents, 4u) == PL_ROBOTICS_OK);
    for (step = 0u; step < 40u; ++step) {
        assert(pl_robotics_swarm_step(&first, 0.05, &first_metrics) == PL_ROBOTICS_OK);
        assert(pl_robotics_swarm_step(&second, 0.05, &second_metrics) == PL_ROBOTICS_OK);
    }
    assert(memcmp(&first, &second, sizeof(first)) == 0);
    assert(memcmp(&first_metrics, &second_metrics, sizeof(first_metrics)) == 0);
}

static void test_rejects_invalid_input_without_mutation(void) {
    const pl_robotics_swarm_agent agents[] = {
        { 1u, 20.0, 20.0, 0.0, 0.0 },
        { 1u, 25.0, 20.0, 0.0, 0.0 }
    };
    pl_robotics_swarm_config config = base_config();
    pl_robotics_swarm_state state;
    pl_robotics_swarm_state before;
    pl_robotics_swarm_metrics metrics;

    assert(pl_robotics_swarm_init(&state, &config, agents, 2u) == PL_ROBOTICS_CONFLICT);
    config.width = NAN;
    assert(pl_robotics_swarm_init(&state, &config, agents, 2u) == PL_ROBOTICS_RANGE);

    config = base_config();
    assert(pl_robotics_swarm_init(&state, &config, agents, 1u) == PL_ROBOTICS_OK);
    before = state;
    assert(pl_robotics_swarm_step(&state, 1.0, &metrics) == PL_ROBOTICS_INVALID_ARGUMENT);
    assert(memcmp(&state, &before, sizeof(state)) == 0);
}

static void test_empty_swarm(void) {
    const pl_robotics_swarm_config config = base_config();
    pl_robotics_swarm_state state;
    pl_robotics_swarm_metrics metrics;

    assert(pl_robotics_swarm_init(&state, &config, NULL, 0u) == PL_ROBOTICS_OK);
    assert(pl_robotics_swarm_measure(&state, &metrics) == PL_ROBOTICS_OK);
    assert(metrics.agent_count == 0u);
    assert(metrics.isolated_agents == 0u);
    assert(metrics.average_speed == 0.0);
    assert(metrics.average_neighbor_count == 0.0);
}

static void test_agent_limit(void) {
    const pl_robotics_swarm_config config = base_config();
    pl_robotics_swarm_state state;
    assert(pl_robotics_swarm_init(&state, &config, NULL,
                                  PL_ROBOTICS_SWARM_MAX_AGENTS + 1u) == PL_ROBOTICS_CAPACITY);
}

static void test_coincident_agents_separate_deterministically(void) {
    const pl_robotics_swarm_agent agents[] = {
        { 10u, 50.0, 50.0, 0.0, 0.0 },
        { 20u, 50.0, 50.0, 0.0, 0.0 }
    };
    pl_robotics_swarm_config config = base_config();
    pl_robotics_swarm_state state;
    pl_robotics_swarm_metrics metrics;
    config.alignment_radius = 0.0;
    config.cohesion_radius = 0.0;
    config.separation_weight = 1.0;

    assert(pl_robotics_swarm_init(&state, &config, agents, 2u) == PL_ROBOTICS_OK);
    assert(pl_robotics_swarm_step(&state, 0.1, &metrics) == PL_ROBOTICS_OK);
    assert(state.agents[0].velocity_x < 0.0);
    assert(state.agents[1].velocity_x > 0.0);
}

static void test_attractor_and_wind_influence(void) {
    const pl_robotics_swarm_agent agents[] = {
        { 1u, 20.0, 20.0, 0.0, 0.0 }
    };
    pl_robotics_swarm_config config = base_config();
    pl_robotics_swarm_state state;
    pl_robotics_swarm_metrics metrics;
    config.separation_radius = 0.0;
    config.alignment_radius = 0.0;
    config.cohesion_radius = 0.0;
    config.attractor_weight = 1.0;
    config.wind_x = 1.0;
    config.wind_weight = 0.5;

    assert(pl_robotics_swarm_init(&state, &config, agents, 1u) == PL_ROBOTICS_OK);
    assert(pl_robotics_swarm_step(&state, 0.1, &metrics) == PL_ROBOTICS_OK);
    assert(state.agents[0].velocity_x > 0.0);
    assert(state.agents[0].velocity_y > 0.0);
}

static void test_bad_configuration_and_nan_step_are_rejected(void) {
    const pl_robotics_swarm_agent agents[] = {
        { 1u, 20.0, 20.0, 0.0, 0.0 }
    };
    pl_robotics_swarm_config config = base_config();
    pl_robotics_swarm_state state;
    pl_robotics_swarm_state before;
    pl_robotics_swarm_metrics metrics;

    config.max_force = INFINITY;
    assert(pl_robotics_swarm_init(&state, &config, agents, 1u) == PL_ROBOTICS_RANGE);
    config = base_config();
    assert(pl_robotics_swarm_init(&state, &config, agents, 1u) == PL_ROBOTICS_OK);
    before = state;
    assert(pl_robotics_swarm_step(&state, NAN, &metrics) == PL_ROBOTICS_INVALID_ARGUMENT);
    assert(memcmp(&state, &before, sizeof(state)) == 0);
}

int main(void) {
    test_separation();
    test_alignment();
    test_cohesion();
    test_wrap_and_speed_limit();
    test_deterministic_replay();
    test_rejects_invalid_input_without_mutation();
    test_empty_swarm();
    test_agent_limit();
    test_coincident_agents_separate_deterministically();
    test_attractor_and_wind_influence();
    test_bad_configuration_and_nan_step_are_rejected();
    puts("PYTYLIKI_ROBOTICS_SWARM:PASS");
    return 0;
}
