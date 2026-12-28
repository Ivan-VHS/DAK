# Duck Engineering Calculator

The calculator is a native Qt 6 Widgets application in the DAK desktop target. It replaces the former two-operand demo while preserving the existing Mora application ID and launcher action: \`calculator\`.

The current desktop executable is a host-side Qt application. This module does not claim to be a kernel process, a privileged OS service, or an application already included in a boot image.

## Design and interaction

The interface follows the shared Mora Black / White / Yellow palette and is organized into a persistent expression display, mode navigation, a working panel, and local calculation history.

Available workspaces:

- **Standard:** arithmetic, grouping, percentage, sign, powers, memory and previous answer.
- **Scientific:** trigonometric and hyperbolic functions, inverse trigonometry, roots, logarithms, exponentials, factorials, constants and multi-argument functions.
- **Programmer:** decimal input, hexadecimal / octal / binary output, selectable 8 / 16 / 32 / 64-bit width, and AND / OR / XOR / NOT / shift operations.
- **Converter:** length, mass, area, volume, time, speed, pressure, energy, data size and temperature.
- **Electrical:** solve one missing value in Ohm's law and calculate electrical power.
- **Statistics:** count, sum, mean, median, range, minimum, maximum, population variance, sample variance and population standard deviation.

The menu exposes mode changes, angle-unit selection, copy, clear, help and keyboard shortcuts. Calculation history is local to the current window session; no network request or telemetry event is sent by the calculator.

## Expression language

The parser is a bounded C++20 recursive-descent evaluator. It does not call \`eval\`, a scripting runtime, a shell, or a dynamically compiled expression.

Supported operators:

- Unary \`+\` and \`-\`
- Addition \`+\`, subtraction \`-\`, multiplication \`*\`, division \`/\`
- Right-associative power \`^\`
- Postfix percentage \`%\` and factorial \`!\`
- Parentheses and implicit multiplication such as \`2pi\` and \`2(3+4)\`

Constants: \`pi\`, \`tau\`, \`e\`, \`phi\`, and \`ans\`.

Functions: \`sin\`, \`cos\`, \`tan\`, \`asin\`, \`acos\`, \`atan\`, \`sinh\`, \`cosh\`, \`tanh\`, \`sqrt\`, \`cbrt\`, \`ln\`, \`log\`, \`log10\`, \`log2\`, \`exp\`, \`abs\`, \`floor\`, \`ceil\`, \`round\`, \`trunc\`, \`sign\`, \`rad\`, \`deg\`, \`min\`, \`max\`, \`pow\`, \`mod\`, and \`root\`.

Trigonometric input and inverse-trigonometric output follow the selected DEG / RAD setting. Explicit \`rad(x)\` and \`deg(x)\` conversions are also available.

The parser rejects division by zero, invalid arity, unknown identifiers, invalid domains, non-finite results, factorials outside the supported range, oversized expressions and excessive nesting. Numeric work uses IEEE-754 \`double\`; the tool is not a symbolic algebra system or an arbitrary-precision decimal package.

## Verification

The parser has a standalone CTest target:

\`\`\`sh
cmake -S desktop-native -B build/desktop -DBUILD_TESTING=ON
cmake --build build/desktop --parallel
ctest --test-dir build/desktop --output-on-failure
\`\`\`

The focused tests cover precedence, right-associative powers, unary signs, implicit multiplication, functions, angle modes, constants, factorial, percentage, previous answer and invalid-input boundaries. The existing native desktop workflow additionally builds the Qt application and runs the catalog and desktop smoke tests.
