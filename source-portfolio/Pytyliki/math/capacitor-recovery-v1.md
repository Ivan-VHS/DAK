# MATH-PYTYLIKI-ENERGY-RECOVERY-001 — Capacitor energy recovery

**Domain:** electrical energy accounting  
**Owner:** Pytyliki native mechanism  
**Arithmetic:** IEEE-754 double with finite-range checks  
**Units:** farads, volts, amperes, seconds, ohms and joules  
**Execution:** deterministic interval model with caller-supplied samples  
**Allocation:** none; caller owns all structures

## Assumptions

Capacitance and ESR remain constant during one interval. Current magnitude is constant over an interval; flow direction is supplied separately. Converter efficiency is constant and lies in (0, 1]. Flow modes are mutually exclusive. Reverse-current activation and release thresholds are distinct. Voltage and current limits are model bounds, not component qualification data.

## Equations

Ideal stored energy: E = 1/2 C V^2.

For charging: delta_E_cap = V0 I dt + I^2 dt^2 / (2C), and E_ESR = I^2 R dt. Required bus input is E_bus = (delta_E_cap + E_ESR) / eta.

For discharge: delta_E_removed = V0 I dt - I^2 dt^2 / (2C). Delivered load energy is E_load = (delta_E_removed - E_ESR) eta.

The discharge current is limited so the configured minimum voltage is not crossed and the terminal-energy function remains on its increasing branch.

## Conservation identities

Charging: E_bus,accepted = delta_E_cap + E_ESR + E_converter_loss.

Discharging: delta_E_removed = E_load,delivered + E_ESR + E_converter_loss.

Regression vectors exercise these identities. They validate the model under its assumptions; they do not certify physical converter performance.

## Failure behavior

Reject non-finite values, negative current magnitudes, invalid flow identifiers, non-positive intervals, invalid configurations and inconsistent states. Limit current by configured maximum current and voltage headroom. Preserve state and result on invalid input, state corruption or detected numeric overflow. A successful calculation is not evidence of hardware safety or thermal qualification.
