# Bounded collective swarm model v1

## Purpose

This module turns the source notes about local swarm behavior into a small, reproducible simulation primitive for research and algorithm experiments. It is a generic 2D boids-style kinematic model, not a biological reconstruction of a fly and not a flight controller.

## Model

Each agent carries a stable 32-bit identifier, a position and a velocity. Every simulation step reads the same previous state, calculates all new velocities and positions, validates the complete candidate state, and only then publishes it. A failed validation leaves the prior state unchanged.

Three local neighborhoods can be tuned independently:

- **Separation** applies inverse-distance-squared repulsion to nearby agents.
- **Alignment** steers an agent toward the mean velocity of neighbors within its alignment radius.
- **Cohesion** steers toward the mean shortest wrapped displacement of neighbors within its cohesion radius.

An optional point attractor and a uniform wind vector can be enabled independently. The simulation domain wraps at its edges, so agents leaving one side enter through the opposite side.

## Resource and numerical bounds

- Maximum of 128 agents in a fixed-size state object.
- Positive time step no larger than 0.25 seconds.
- Dimensions no larger than 1,000,000 model units.
- Maximum speed and steering force no larger than 10,000 model units.
- Each influence weight is between 0 and 16.
- Agent identifiers must be unique; positions must be inside the domain; all numeric inputs must be finite.
- Each step is deterministic for identical ordered input state and configuration. Exact-position overlaps use stable identifier ordering to produce opposite separation directions.

The implementation uses a bounded O(n²) neighbor scan. At 128 agents this is intentionally straightforward and auditable; spatial indexing is deferred until a measured workload justifies it.

## API

The public interface is in src/robotics_swarm.h:

- pl_robotics_swarm_init validates and copies an initial state.
- pl_robotics_swarm_step advances one bounded step and returns metrics.
- pl_robotics_swarm_measure computes current population metrics without mutating the state.

The result uses the existing pl_robotics_status type. Build integration provides the pytyliki_robotics static library. Regression coverage is in tests/test_robotics_swarm.c.

## Verification

    cmake -S . -B build -DBUILD_TESTING=ON
    cmake --build build --target pytyliki-robotics-swarm-tests
    ctest --test-dir build --output-on-failure -R reaper-robotics-swarm-contract-tests

The test executable covers separation, alignment, cohesion, attractor and wind influences, toroidal wrapping, speed limits, reproducible replay, duplicate identifiers, exact-position overlap, invalid configurations, invalid time steps and capacity limits.

## Explicit non-goals

This module does not implement wingbeat aerodynamics, leading-edge vortices, haltere dynamics, optical-flow sensing, thermoregulation, chemical sensing, fluid wake interactions, real-fly physiology, UAV flight, autonomous navigation, real-world sensing, radio communication, electronic warfare, reconnaissance, or physical device control. It has no filesystem, network, sensor, actuator, MMIO or DMA effects.

Results are simulation observations only. They are not biological evidence, a verified flight model, or proof of safe operation in a physical system.
