# Kaskad — FAQ

## What is the K3 radix?
The K3 positional system uses base 1000 (`B = 1000 = 10^3`). Canonical coefficients range from 0 through 999.

## What does the `k` separator mean?
It separates positional groups. It is not a multiplication sign. Preserve zero groups required by canonical positional representation.

## Is the Python package exact?
For the documented finite operations, the Python package is the exact reference implementation and uses integer arithmetic. The finite-measure API uses rational arithmetic.

## Does finite computational evidence prove a conjecture?
No. A computation supports only the inputs and procedure actually run. A mathematical claim needs an appropriate proof or a clearly documented open status.

## Is the research website the authoritative source?
No. It is a static presentation layer. Canonical definitions, assumptions, claims, proof obligations, counterexamples, and evidence records in the repository remain authoritative.

## Why do native and Python results appear separately?
They are separate implementation surfaces. Passing native tests does not establish a mathematical theorem or automatically prove full parity with the Python package.

## How should I add a new claim?
State definitions and assumptions, identify the proof obligation, link relevant derivations or counterexamples, and label the review status. Follow the scientific documentation and attribution standards.
