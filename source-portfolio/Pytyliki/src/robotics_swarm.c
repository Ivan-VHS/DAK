#include "robotics_swarm.h"

#include <math.h>
#include <string.h>

#define PL_SWARM_MAX_DIMENSION 1000000.0
#define PL_SWARM_MAX_SPEED 10000.0
#define PL_SWARM_MAX_FORCE 10000.0
#define PL_SWARM_MAX_WEIGHT 16.0
#define PL_SWARM_EPSILON 1.0e-12

static int finite_value(double value) {
    return isfinite(value) != 0;
}

static double vector_length(double x, double y) {
    return hypot(x, y);
}

static void limit_vector(double *x, double *y, double maximum) {
    const double length = vector_length(*x, *y);
    if (length > maximum && length > PL_SWARM_EPSILON) {
        const double scale = maximum / length;
        *x *= scale;
        *y *= scale;
    }
}

static double wrap_delta(double delta, double extent) {
    const double half = extent * 0.5;
    if (delta > half) return delta - extent;
    if (delta < -half) return delta + extent;
    return delta;
}

static double wrap_position(double position, double extent) {
    double wrapped = fmod(position, extent);
    if (wrapped < 0.0) wrapped += extent;
    if (wrapped >= extent) wrapped = 0.0;
    return wrapped;
}

static int weight_valid(double weight) {
    return finite_value(weight) && weight >= 0.0 && weight <= PL_SWARM_MAX_WEIGHT;
}

static int config_valid(const pl_robotics_swarm_config *config) {
    if (!config) return 0;
    if (!finite_value(config->width) || !finite_value(config->height) ||
        config->width <= 0.0 || config->height <= 0.0 ||
        config->width > PL_SWARM_MAX_DIMENSION ||
        config->height > PL_SWARM_MAX_DIMENSION) return 0;
    if (!finite_value(config->separation_radius) ||
        !finite_value(config->alignment_radius) ||
        !finite_value(config->cohesion_radius) ||
        config->separation_radius < 0.0 ||
        config->alignment_radius < 0.0 ||
        config->cohesion_radius < 0.0 ||
        config->separation_radius > PL_SWARM_MAX_DIMENSION ||
        config->alignment_radius > PL_SWARM_MAX_DIMENSION ||
        config->cohesion_radius > PL_SWARM_MAX_DIMENSION) return 0;
    if (!finite_value(config->max_speed) || config->max_speed <= 0.0 ||
        config->max_speed > PL_SWARM_MAX_SPEED ||
        !finite_value(config->max_force) || config->max_force < 0.0 ||
        config->max_force > PL_SWARM_MAX_FORCE) return 0;
    if (!weight_valid(config->separation_weight) ||
        !weight_valid(config->alignment_weight) ||
        !weight_valid(config->cohesion_weight) ||
        !weight_valid(config->attractor_weight) ||
        !weight_valid(config->wind_weight)) return 0;
    if (!finite_value(config->attractor_x) || !finite_value(config->attractor_y) ||
        config->attractor_x < 0.0 || config->attractor_x >= config->width ||
        config->attractor_y < 0.0 || config->attractor_y >= config->height) return 0;
    if (!finite_value(config->wind_x) || !finite_value(config->wind_y) ||
        fabs(config->wind_x) > PL_SWARM_MAX_FORCE ||
        fabs(config->wind_y) > PL_SWARM_MAX_FORCE) return 0;
    return 1;
}

static int agent_valid(const pl_robotics_swarm_agent *agent,
                       const pl_robotics_swarm_config *config) {
    if (!agent || !config) return 0;
    if (!finite_value(agent->x) || !finite_value(agent->y) ||
        !finite_value(agent->velocity_x) || !finite_value(agent->velocity_y)) return 0;
    if (agent->x < 0.0 || agent->x >= config->width ||
        agent->y < 0.0 || agent->y >= config->height) return 0;
    return vector_length(agent->velocity_x, agent->velocity_y) <=
        config->max_speed + PL_SWARM_EPSILON;
}

static pl_robotics_status state_validate(const pl_robotics_swarm_state *state) {
    size_t i;
    size_t j;
    if (!state || state->agent_count > PL_ROBOTICS_SWARM_MAX_AGENTS ||
        !config_valid(&state->config)) return PL_ROBOTICS_INVALID_ARGUMENT;
    for (i = 0u; i < state->agent_count; ++i) {
        if (!agent_valid(&state->agents[i], &state->config))
            return PL_ROBOTICS_RANGE;
        for (j = i + 1u; j < state->agent_count; ++j) {
            if (state->agents[i].id == state->agents[j].id)
                return PL_ROBOTICS_CONFLICT;
        }
    }
    return PL_ROBOTICS_OK;
}

static void steer_towards(double direction_x, double direction_y,
                          const pl_robotics_swarm_agent *agent,
                          const pl_robotics_swarm_config *config,
                          double *out_x, double *out_y) {
    const double length = vector_length(direction_x, direction_y);
    if (length <= PL_SWARM_EPSILON) {
        *out_x = 0.0;
        *out_y = 0.0;
        return;
    }
    *out_x = direction_x * config->max_speed / length - agent->velocity_x;
    *out_y = direction_y * config->max_speed / length - agent->velocity_y;
    limit_vector(out_x, out_y, config->max_force);
}

static double max_radius(const pl_robotics_swarm_config *config) {
    double radius = config->separation_radius;
    if (config->alignment_radius > radius) radius = config->alignment_radius;
    if (config->cohesion_radius > radius) radius = config->cohesion_radius;
    return radius;
}

pl_robotics_status pl_robotics_swarm_init(
    pl_robotics_swarm_state *state,
    const pl_robotics_swarm_config *config,
    const pl_robotics_swarm_agent *agents,
    size_t agent_count) {
    pl_robotics_swarm_state candidate;
    size_t i;
    if (!state || !config) return PL_ROBOTICS_INVALID_ARGUMENT;
    if (agent_count > PL_ROBOTICS_SWARM_MAX_AGENTS) return PL_ROBOTICS_CAPACITY;
    if (agent_count > 0u && !agents) return PL_ROBOTICS_INVALID_ARGUMENT;
    if (!config_valid(config)) return PL_ROBOTICS_RANGE;

    memset(&candidate, 0, sizeof(candidate));
    candidate.config = *config;
    candidate.agent_count = agent_count;
    for (i = 0u; i < agent_count; ++i) {
        if (!agent_valid(&agents[i], config)) return PL_ROBOTICS_RANGE;
        candidate.agents[i] = agents[i];
    }
    if (state_validate(&candidate) != PL_ROBOTICS_OK)
        return PL_ROBOTICS_CONFLICT;
    *state = candidate;
    return PL_ROBOTICS_OK;
}

pl_robotics_status pl_robotics_swarm_measure(
    const pl_robotics_swarm_state *state,
    pl_robotics_swarm_metrics *out_metrics) {
    pl_robotics_swarm_metrics metrics;
    const double radius = state ? max_radius(&state->config) : 0.0;
    const double radius_squared = radius * radius;
    double speed_total = 0.0;
    double neighbor_total = 0.0;
    size_t i;
    size_t j;

    if (!out_metrics) return PL_ROBOTICS_INVALID_ARGUMENT;
    if (state_validate(state) != PL_ROBOTICS_OK)
        return PL_ROBOTICS_INVALID_ARGUMENT;

    memset(&metrics, 0, sizeof(metrics));
    metrics.agent_count = state->agent_count;
    for (i = 0u; i < state->agent_count; ++i) {
        size_t neighbors = 0u;
        speed_total += vector_length(state->agents[i].velocity_x,
                                     state->agents[i].velocity_y);
        for (j = 0u; j < state->agent_count; ++j) {
            double dx;
            double dy;
            double distance_squared;
            if (i == j) continue;
            dx = wrap_delta(state->agents[j].x - state->agents[i].x,
                            state->config.width);
            dy = wrap_delta(state->agents[j].y - state->agents[i].y,
                            state->config.height);
            distance_squared = dx * dx + dy * dy;
            if (distance_squared <= radius_squared && distance_squared > PL_SWARM_EPSILON)
                ++neighbors;
        }
        if (neighbors == 0u) ++metrics.isolated_agents;
        neighbor_total += (double)neighbors;
    }
    if (state->agent_count > 0u) {
        metrics.average_speed = speed_total / (double)state->agent_count;
        metrics.average_neighbor_count = neighbor_total / (double)state->agent_count;
    }
    *out_metrics = metrics;
    return PL_ROBOTICS_OK;
}

pl_robotics_status pl_robotics_swarm_step(
    pl_robotics_swarm_state *state,
    double delta_seconds,
    pl_robotics_swarm_metrics *out_metrics) {
    pl_robotics_swarm_agent next_agents[PL_ROBOTICS_SWARM_MAX_AGENTS];
    pl_robotics_swarm_state candidate;
    const pl_robotics_swarm_config *config;
    const double separation_radius_squared = state ? state->config.separation_radius * state->config.separation_radius : 0.0;
    const double alignment_radius_squared = state ? state->config.alignment_radius * state->config.alignment_radius : 0.0;
    const double cohesion_radius_squared = state ? state->config.cohesion_radius * state->config.cohesion_radius : 0.0;
    size_t i;
    pl_robotics_status status;

    if (!state || !out_metrics || !finite_value(delta_seconds) ||
        delta_seconds <= 0.0 || delta_seconds > PL_ROBOTICS_SWARM_MAX_STEP_SECONDS)
        return PL_ROBOTICS_INVALID_ARGUMENT;
    status = state_validate(state);
    if (status != PL_ROBOTICS_OK) return status;
    if (state->step_count == UINT64_MAX) return PL_ROBOTICS_TIME_OVERFLOW;

    config = &state->config;
    for (i = 0u; i < state->agent_count; ++i) {
        const pl_robotics_swarm_agent *agent = &state->agents[i];
        double separation_x = 0.0;
        double separation_y = 0.0;
        double alignment_x = 0.0;
        double alignment_y = 0.0;
        double cohesion_x = 0.0;
        double cohesion_y = 0.0;
        size_t separation_count = 0u;
        size_t alignment_count = 0u;
        size_t cohesion_count = 0u;
        size_t j;
        double force_x = 0.0;
        double force_y = 0.0;
        double steer_x;
        double steer_y;
        double velocity_x;
        double velocity_y;
        double speed;
        double attractor_dx;
        double attractor_dy;

        for (j = 0u; j < state->agent_count; ++j) {
            const pl_robotics_swarm_agent *neighbor = &state->agents[j];
            double dx;
            double dy;
            double distance_squared;
            int coincident;
            if (i == j) continue;
            dx = wrap_delta(neighbor->x - agent->x, config->width);
            dy = wrap_delta(neighbor->y - agent->y, config->height);
            distance_squared = dx * dx + dy * dy;
            coincident = distance_squared <= PL_SWARM_EPSILON;
            if (coincident) {
                /* Stable ID ordering gives overlapping agents opposite escape directions. */
                dx = agent->id < neighbor->id ? 1.0 : -1.0;
                dy = 0.0;
                distance_squared = 1.0;
            }

            if (config->separation_radius > 0.0 &&
                distance_squared <= separation_radius_squared) {
                separation_x -= dx / distance_squared;
                separation_y -= dy / distance_squared;
                ++separation_count;
            }
            if (!coincident && config->alignment_radius > 0.0 &&
                distance_squared <= alignment_radius_squared) {
                alignment_x += neighbor->velocity_x;
                alignment_y += neighbor->velocity_y;
                ++alignment_count;
            }
            if (!coincident && config->cohesion_radius > 0.0 &&
                distance_squared <= cohesion_radius_squared) {
                cohesion_x += dx;
                cohesion_y += dy;
                ++cohesion_count;
            }
        }

        if (separation_count > 0u && config->separation_weight > 0.0) {
            steer_towards(separation_x, separation_y, agent, config,
                          &steer_x, &steer_y);
            force_x += steer_x * config->separation_weight;
            force_y += steer_y * config->separation_weight;
        }
        if (alignment_count > 0u && config->alignment_weight > 0.0) {
            steer_towards(alignment_x / (double)alignment_count,
                          alignment_y / (double)alignment_count,
                          agent, config, &steer_x, &steer_y);
            force_x += steer_x * config->alignment_weight;
            force_y += steer_y * config->alignment_weight;
        }
        if (cohesion_count > 0u && config->cohesion_weight > 0.0) {
            steer_towards(cohesion_x / (double)cohesion_count,
                          cohesion_y / (double)cohesion_count,
                          agent, config, &steer_x, &steer_y);
            force_x += steer_x * config->cohesion_weight;
            force_y += steer_y * config->cohesion_weight;
        }
        if (config->attractor_weight > 0.0) {
            attractor_dx = wrap_delta(config->attractor_x - agent->x, config->width);
            attractor_dy = wrap_delta(config->attractor_y - agent->y, config->height);
            steer_towards(attractor_dx, attractor_dy, agent, config,
                          &steer_x, &steer_y);
            force_x += steer_x * config->attractor_weight;
            force_y += steer_y * config->attractor_weight;
        }
        force_x += config->wind_x * config->wind_weight;
        force_y += config->wind_y * config->wind_weight;
        limit_vector(&force_x, &force_y, config->max_force);

        velocity_x = agent->velocity_x + force_x * delta_seconds;
        velocity_y = agent->velocity_y + force_y * delta_seconds;
        limit_vector(&velocity_x, &velocity_y, config->max_speed);
        speed = vector_length(velocity_x, velocity_y);
        if (!finite_value(velocity_x) || !finite_value(velocity_y) ||
            !finite_value(speed)) return PL_ROBOTICS_RANGE;

        next_agents[i] = *agent;
        next_agents[i].velocity_x = velocity_x;
        next_agents[i].velocity_y = velocity_y;
        next_agents[i].x = wrap_position(agent->x + velocity_x * delta_seconds,
                                         config->width);
        next_agents[i].y = wrap_position(agent->y + velocity_y * delta_seconds,
                                         config->height);
        if (!agent_valid(&next_agents[i], config)) return PL_ROBOTICS_RANGE;
    }

    candidate = *state;
    candidate.step_count += 1u;
    for (i = 0u; i < state->agent_count; ++i) candidate.agents[i] = next_agents[i];
    status = state_validate(&candidate);
    if (status != PL_ROBOTICS_OK) return status;
    *state = candidate;
    return pl_robotics_swarm_measure(state, out_metrics);
}
