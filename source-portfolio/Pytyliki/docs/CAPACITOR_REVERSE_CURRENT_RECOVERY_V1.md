# Capacitor Reverse-Current Recovery v1

**Implementation:** bounded C11 energy-accounting library  
**Owner:** Pytyliki / hardware-native engineering  
**Maturity:** simulation model only; no physical inverter or switching backend

## Scope

The module models source charging, load discharge and regenerative charge. In regenerative mode, energy returned by a load is routed through a modeled bidirectional DC/DC path into the capacitor.

A current threshold enables the reverse path; a lower release threshold disables it. This hysteresis avoids rapid mode changes around a noisy zero-current reading. The model includes capacitor ESR, converter efficiency, configured current ceilings, voltage limits and rejected energy.

## The two-times case

Capacitor energy is E = 0.5 C V^2. A 1 F capacitor at 2 V stores 2 J. Reaching 4 J requires an additional 2 J to arrive at the capacitor terminals. With a 90% converter and zero modeled ESR, at least 2.22 J must be supplied by the regenerative DC bus. The model does not create energy or increase rated capacitance.

For fixed capacitance, doubling stored energy raises voltage by sqrt(2), not by two. Model limits must be selected below the actual component rating; the API cannot establish a physical rating.

## API and accounting

The public ABI is in src/capacitor_recovery.h. Caller-owned structures hold configuration, state, samples and results. The implementation performs no allocation and has no hardware, filesystem or network access.

Charging accounts for capacitor energy gain, ESR heating and converter loss. Discharging accounts for capacitor energy removed, delivered load energy, ESR heating and converter loss. Each step is transactional: malformed input, invalid state or numeric overflow leaves the caller's state and result unchanged.

## Safety boundary

This is a deterministic lumped energy model, not SPICE and not a transistor-level analog solver. It does not model switching edges, reverse-recovery charge, parasitic inductance, diode behavior, ripple, thermal transients, control-loop stability, sensor delay, EMI, insulation, fuses or component tolerances. It does not drive GPIO, PWM, MMIO, DMA or power electronics.

Physical implementation would require a reviewed schematic, component datasheets, independent overvoltage and overcurrent protection, thermal analysis, fault handling and instrumented validation. Do not connect a physical capacitor bank based on this model alone.

## Verification

Tests cover initialization, energy conservation, a regenerative case reaching twice the initial energy only with the required external input, reverse-current hysteresis, overvoltage rejection, minimum-voltage discharge, ESR and converter losses, malformed inputs, overflow and transactional errors.
