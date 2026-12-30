#ifndef PYTYLIKI_ROBOTICS_SWARM_H
#define PYTYLIKI_ROBOTICS_SWARM_H

#include "robotics.h"

#ifdef __cplusplus
extern "C" {
#endif

#define PL_ROBOTICS_SWARM_ABI_VERSION 1u
#define PL_ROBOTICS_SWARM_MAX_AGENTS 128u
#define PL_ROBOTICS_SWARM_MAX_STEP_SECONDS 0.25

typedef struct {
    uint32_t id;
    double x;
    double y;
    double velocity_x;
    double velocity_y;
} pl_robotics_swarm_agent;

typedef struct {
    double width;
    double height;
    double separation_radius;
    double alignment_radius;
    double cohesion_radius;
    double max_speed;
    double max_force;
    double separation_weight;
    double alignment_weight;
    double cohesion_weight;
    double attractor_x;
    double attractor_y;
    double attractor_weight;
    double wind_x;
    double wind_y;
    double wind_weight;
} pl_robotics_swarm_config;

typedef struct {
    pl_robotics_swarm_config config;
    size_t agent_count;
    uint64_t step_count;
    pl_robotics_swarm_agent agents[PL_ROBOTICS_SWARM_MAX_AGENTS];
} pl_robotics_swarm_state;

typedef struct {
    size_t agent_count;
    size_t isolated_agents;
    double average_speed;
    double average_neighbor_count;
} pl_robotics_swarm_metrics;

/* Pure in-process 2D model. It performs no I/O, network, sensor or actuator work. */
pl_robotics_status pl_robotics_swarm_init(
    pl_robotics_swarm_state *state,
    const pl_robotics_swarm_config *config,
    const pl_robotics_swarm_agent *agents,
    size_t agent_count);

/* One bounded deterministic step; state is unchanged when validation fails. */
pl_robotics_status pl_robotics_swarm_step(
    pl_robotics_swarm_state *state,
    double delta_seconds,
    pl_robotics_swarm_metrics *out_metrics);

pl_robotics_status pl_robotics_swarm_measure(
    const pl_robotics_swarm_state *state,
    pl_robotics_swarm_metrics *out_metrics);

#ifdef __cplusplus
}
#endif

#endif
