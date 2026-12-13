# DAK Reverse-Flow Energy Recovery v1

**Status:** experimental, host-testable supervisory controller  
**Owner:** DAK system integration  
**Native core:** native/energy_recovery/ (C11)  
**Hardware boundary:** platform-qualified Pytyliki driver / vendor controller; not implemented by this host library

## 1. Engineering correction

A capacitor does not store twice as much energy because current reverses or because a switching edge is repeated. Its ideal stored energy is

\[
E_C = \frac{1}{2} C V_C^2.
\]

For fixed capacitance and permitted voltage, the energy ceiling is fixed. Reverse current is useful when it represents energy returned by a regenerative load (for example, an inductive drive during deceleration) and a bidirectional converter routes that energy back into the capacitor bank instead of dissipating it. The result is improved recovery and reduced waste, not energy creation or doubled capacitance.

Increasing usable energy requires a separately rated design change, such as greater effective capacitance or a higher permitted bank voltage. A voltage increase changes energy quadratically and is limited by capacitor ratings, balancing, insulation, switching devices, protection and thermal design. This repository's software does not authorize such a change.

## 2. System boundary

The intended physical energy path is:

regenerative source / motor drive → protected DC link → voltage/current sensing → bidirectional synchronous DC-DC converter (buck / boost operation) → balanced capacitor bank with cell-voltage and temperature monitoring plus independent hardware cut-off.

The converter transfers energy in both directions. During regeneration, it operates in the direction that charges the capacitor bank. During discharge, it can return stored energy to the DC link. A practical implementation normally needs appropriately rated switching devices, gate-driver interlocks and dead time, current limiting, pre-charge, fusing, isolation where required, cell balancing, over-voltage/under-voltage and thermal protection. Exact topology, component ratings, switching frequency, layout and protection thresholds are platform-specific engineering work and are intentionally not guessed here.

## 3. Software responsibilities

The C11 core is a deterministic supervisory calculation. It validates configuration and each telemetry sample; accepts regenerative power only when explicitly positive under the documented sign convention; derives a charge-current request from regenerative power and configured conversion efficiency; clamps the request by current and power limits; tapers the request as the capacitor approaches its maximum permitted voltage; limits upward current slew; disables capture when the operator has not enabled it or regenerative power is below the deadband; latches sensor, sample, temperature and over-voltage faults; requires both operator acknowledgement and a hardware-safe proof before clearing a latched fault; and reports ideal stored energy and remaining ideal energy headroom.

The library performs no device I/O, does not access registers, does not drive PWM/GPIO, does not install a driver and does not bypass the hardware controller. Its charge-current request is a bounded supervisory setpoint, not a gate-drive command. A platform driver must independently enforce cycle-by-cycle current limits, dead time, emergency shutdown and device-specific protection.

## 4. Control model

Positive regenerative power means power returned from a load/source to the DC link. The ideal bank-energy estimate is:

\[
E_{stored}=\frac{1}{2}CV_C^2,
\qquad
E_{headroom}=\frac{1}{2}C(V_{max}^2-V_C^2).
\]

Before current and voltage tapering, the requested capacitor-side power is bounded by:

\[
P_{charge}=\min(P_{regen}\eta, P_{max}),
\qquad
I_{target}=\min(I_{max}, P_{charge}/V_C).
\]

A linear taper is applied over the final configured fraction of the voltage window. The upward request change is then limited by current-ramp-limit multiplied by elapsed time. Losses are not presented as measured: the efficiency parameter is a design estimate, and the output does not claim to calculate real converter efficiency.

## 5. Fail-safe state model

| State | Condition | Supervisory output |
|---|---|---|
| DISABLED | Operator enable is false | Zero current request |
| IDLE | No qualifying regenerative input or bank at its maximum voltage | Zero current request |
| CAPTURE | Valid sensors, safe temperature/voltage, and regenerative power above deadband | Bounded positive charging-current request |
| FAULT | Invalid sample, invalid sensor flag, over-temperature or over-voltage | Zero request; fault latched |

A fault remains latched until a caller presents both explicit operator acknowledgement and a positive hardware-safe proof. The proof must come from the platform's real safety path; a UI checkbox alone is not a hardware interlock.

## 6. Integration gates

Before any live power stage is connected, the platform integration must provide and independently verify:

1. A named converter and capacitor-bank bill of materials with voltage, current, ripple-current, ESR, temperature and fault ratings.
2. Appropriately rated current/voltage/temperature measurements with plausibility checks and stale-sample detection.
3. Hardware over-current and over-voltage shutdown independent of the OS and this controller.
4. Gate-driver dead-time/interlock, pre-charge, discharge and safe-open behavior.
5. Cell balancing and per-cell protection for series-connected capacitor banks.
6. A hardware-in-the-loop test plan, thermal validation, fault-injection results and signed platform compatibility record.
7. A reviewed Pytyliki device driver that owns register access and the physical actuation path; DAK policy may only request an allowed operating mode.

Until these gates are met, the implementation is simulation/host-testable policy only. It is not a production inverter driver, certified power converter, or validated physical prototype. Do not connect it directly to mains, a traction bus or an unprotected capacitor bank.

## 7. Build and tests

The C11 library is built as dak_energy_recovery. The focused contract tests are registered as dak-energy-recovery-contracts when BUILD_TESTING is enabled. Tests cover power/current clamps, voltage taper, ramp limiting, enable/idle behavior, full-bank behavior, sensor fault latching, operator/hardware acknowledgement, over-voltage, over-temperature, stale samples and invalid configuration.

Host test success proves only the deterministic software contract. It is not evidence of electrical stability, converter efficiency or real hardware compatibility.

## 8. References

- Texas Instruments, Capacitor Backup Circuits with the BQ25856-Q1, SLUAB05 (2025): capacitor energy and usable-energy sizing, including converter/ESR losses. https://www.ti.com/lit/an/sluab05/sluab05.pdf
- Kroičs and Staņa, Bidirectional Interleaved DC–DC Converter for Supercapacitor Energy Storage Integration with Reduced Capacitance, Electronics 12(1), 126 (2023): bidirectional conversion and regenerative-energy reuse. https://doi.org/10.3390/electronics12010126
