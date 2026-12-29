# CASCADE-H — mathematical color-harmony theory and implementation v1

**System:** Kaskad · **Canonical implementation language:** Reaper (.rpr)  
**Module:** research/color_harmony.rpr · **Conformance:** tests/color_harmony_tests.rpr  
**Model inventory:** 53 · **Geometric pillars:** 4  
**Status:** implemented Reaper reference-language module; mathematical and perceptual validation remain separately qualified.

## 1. Purpose and scope

CASCADE-H is a computational framework for constructing, measuring and comparing color palettes. It treats color harmony as a task-dependent optimization problem over perceptual color coordinates, circular hue geometry, composition graphs and explicit design constraints.

The engine is not a theorem that one palette is universally beautiful. It computes metrics and candidate rankings under declared inputs, weights, constraints, display gamut and context assumptions.

### Canonical input and output

The public sRGB entry point accepts three finite encoded channel values in [0,1]:

\[
\mathrm{RGB}_{sRGB}=(R_s,G_s,B_s).
\]

The canonical internal color representation is:

\[
\mathbf c=(L,C,h),
\]

where L is OKLab lightness, C = sqrt(a²+b²) is OKLab chroma, and h = atan2(b,a) mod 2π is hue in radians.

Angles are radians throughout the .rpr API. A UI may display degrees, but must convert at the boundary.

## 2. Four geometric pillars

### PILLAR 01 — Cyclic Chromatic Manifold (CCM)

\[
\mathcal M=\mathbb R\times\bigl([0,\infty)\times S^1\bigr)/\sim,\qquad
(0,h)\sim(0,h')\ \text{for all }h,h'\in S^1.
\]

For C > 0, hue belongs to S¹, so 0 and 2π are the same point. At C = 0 all hue labels are identified as one neutral point. Away from that neutral stratum the coordinate space is a 3D manifold; the neutral point is the polar-coordinate singular stratum. Hue salience tends to zero with chroma:

\[
q(C)=\frac{C^2}{C^2+C_0^2},\qquad \lim_{C\to0}q(C)=0.
\]

The manifold is a coordinate model, not a claim that device gamut is a perfect cylinder. The actual display gamut is an irregular constrained subset.

### PILLAR 02 — Anisotropic Perceptual Metric (APM)

A local diagonal metric is:

\[
G(L,C,h)=
\begin{bmatrix}
w_L&0&0\\
0&w_C&0\\
0&0&w_H C^2 q(C)
\end{bmatrix}.
\]

For strictly positive weights and C > 0, the tensor is positive definite. At C = 0, the hue component vanishes intentionally: hue is not perceptually identifiable for a neutral color under this model. Thus this is a Riemannian metric on the non-neutral stratum and a degenerate extension at the neutral stratum.

The line element is ds² = d𝒙ᵀGd𝒙. The implemented finite pair metric and polyline path metric are computational approximations, not a general exact geodesic solver.

### PILLAR 03 — Orbital Symmetry Geometry (OSG)

Cyclic rotations act by:

\[
\rho_\varphi(h)=(h+\varphi)\bmod2\pi,
\]

and reflections act by:

\[
\sigma_\alpha(h)=(2\alpha-h)\bmod2\pi.
\]

A finite group orbit is O_G(h) = {g(h) : g ∈ G}. Complementary, triadic and tetradic schemes are special cases. User-defined offsets permit asymmetric schemes that are not restricted to regular polygons.

### PILLAR 04 — Harmony Potential Geometry (HPG)

For a palette P = (c₁,…,cₙ), define a nonnegative cost as a weighted sum of explicit terms:

\[
E(P)=\sum_{r=1}^{m}\lambda_r E_r(P),\qquad \lambda_r\geq0.
\]

The terms can encode lightness/chroma targets, angular relationships, contrast constraints, balance, gamut limits, redundancy and context. Different design briefs use different terms and weights. The engine exposes energy components instead of asserting one universal aesthetic law.

## 3. The 53 computational models

The identifiers M01–M53 are stable public API identifiers. The catalogue in model_catalog() is the source-level index. The machine-readable inventory is research/color_harmony/manifest.v1.json.

### A. Coordinate and circular models — M01–M13

1. **M01 — sRGB decoding**

\[
f(x)=
\begin{cases}
x/12.92,&x\leq0.04045\\
((x+0.055)/1.055)^{2.4},&x>0.04045.
\end{cases}
\]

2. **M02 — Linear sRGB to XYZ D65**

\[
\begin{bmatrix}X\\Y\\Z\end{bmatrix}=
\begin{bmatrix}
.4124564&.3575761&.1804375\\
.2126729&.7151522&.0721750\\
.0193339&.1191920&.9503041
\end{bmatrix}
\begin{bmatrix}R\\G\\B\end{bmatrix}.
\]

3. **M03 — XYZ to OKLab**

\[
(l,m,s)=M_1(X,Y,Z)^{1/3},\qquad
(L,a,b)=M_2(l,m,s),
\]

with the D65 coefficients:

\[
\begin{aligned}
l&=\sqrt[3]{.8189330101X+.3618667424Y-.1288597137Z},\\
m&=\sqrt[3]{.0329845436X+.9293118715Y+.0361456387Z},\\
s&=\sqrt[3]{.0482003018X+.2643662691Y+.6338517070Z},\\
L&=.2104542553l+.7936177850m-.0040720468s,\\
a&=1.9779984951l-2.4285922050m+.4505937099s,\\
b&=.0259040371l+.7827717662m-.8086757660s.
\end{aligned}
\]

4. **M04 — Chroma:** C = sqrt(a²+b²).

5. **M05 — Hue:** h = atan2(b,a) mod 2π.

6. **M06 — Shortest angular difference**

\[
\Delta h=\operatorname{atan2}(\sin(h_1-h_2),\cos(h_1-h_2)).
\]

7. **M07 — Hue salience**

\[
q(C)=\frac{C^2}{C^2+C_0^2}.
\]

8. **M08 — Composition-weight normalization**

\[
\alpha_i=\frac{w_i}{\sum_jw_j},\quad w_i\geq0,\quad \sum_jw_j>0.
\]

9–10. **M09/M10 — Hue resultant components**

\[
U=\sum_i\alpha_iq_i\cos h_i,\qquad
V=\sum_i\alpha_iq_i\sin h_i.
\]

11. **M11 — Circular mean**

\[
\bar h=\operatorname{atan2}(V,U)\bmod2\pi.
\]

Undefined when the resultant vector vanishes within the engine tolerance.

12. **M12 — Hue concentration**

\[
R_h=\frac{\sqrt{U^2+V^2}}{\sum_i\alpha_iq_i}.
\]

Returns zero when all hue salience is negligible.

13. **M13 — Sampled gamut margin**

\[
m(\mathbf c)=s\min_{\mathbf g\in B}d_G(\mathbf c,\mathbf g),
\quad s=
\begin{cases}
+1&\text{declared inside}\\-1&\text{declared outside}.
\end{cases}
\]

This is distance to supplied boundary samples, not an exact point-to-polytope distance or automatic gamut classifier. The caller supplies boundary samples and the inside/outside classification.

### B. Perceptual geometry — M14–M26

14. **M14 — Lightness difference:** ΔL = L₁ − L₂.

15. **M15 — Chroma difference:** ΔC = C₁ − C₂.

16. **M16 — Pair harmonic chroma:**

\[
C_{12}=\frac{2C_1C_2}{C_1+C_2},
\]

with zero for a zero denominator.

17. **M17 — Hue chord:**

\[
d_h=2\left|\sin\frac{\Delta h}{2}\right|.
\]

18. **M18 — Pair distance:**

\[
D_{12}^2=w_L(\Delta L)^2+w_C(\Delta C)^2+w_H C_{12}^2d_h^2.
\]

19. **M19 — Anisotropic metric tensor:** diagonal G(L,C,h) defined in Pillar 02.

20. **M20 — Local line element:**

\[
ds=\sqrt{\max(0,d\mathbf x^\top Gd\mathbf x)}.
\]

21. **M21 — Polyline geodesic estimate:**

\[
\widehat d_G(\gamma)=\sum_{k=0}^{N-1}D(\gamma_k,\gamma_{k+1}).
\]

This is a discretized path-length estimate; accuracy depends on path sampling.

22. **M22 — Composition adjacency:** symmetric zero-diagonal matrix A generated from undirected index pairs.

23. **M23 — Graph-weighted mean squared distance:**

\[
D_P=\frac{\sum_{i<j}A_{ij}D_{ij}^2}{\sum_{i<j}A_{ij}},
\]

with zero when no pair is connected.

24. **M24 — Relative luminance:** Y = Y_XYZ.

25. **M25 — Luminance contrast ratio:**

\[
CR=\frac{\max(Y_1,Y_2)+0.05}{\min(Y_1,Y_2)+0.05}.
\]

26. **M26 — CVD-transformed minimum pair distance:**

\[
D_{\min}^{CVD}=\min_{T\in\mathcal T}D(T(c_1),T(c_2)).
\]

The caller supplies transformation matrices acting on linear sRGB values. This model does not claim that one fixed matrix family captures every observer or viewing condition.

### C. Color-circle geometry — M27–M38

27. **M27 — Regular n-fold scheme:**

\[
h_k=(h_0+2\pi k/n)\bmod2\pi.
\]

28. **M28 — Asymmetric offset scheme:**

\[
h_k=(h_0+\varphi_k)\bmod2\pi.
\]

29. **M29 — Complement:** {h, h+π}.

30. **M30 — Triad:** {h, h+2π/3, h+4π/3}.

31. **M31 — Tetrad:** {h, h+π/2, h+π, h+3π/2}.

32. **M32 — Reflection:** σ_α(h) = (2α−h) mod 2π.

33. **M33 — Finite group orbit:** O_G(h) = {sₖh+φₖ mod 2π}, using supplied sign/offset pairs.

34. **M34 — Symmetry error:** minimum summed squared wrapped residual over a 360-point, one-degree phase grid. It is a grid approximation to continuous phase minimization.

35. **M35 — Angular gaps:** sorted consecutive hue differences with circular wraparound.

36. **M36 — Gap variance:**

\[
V_g=\frac1n\sum_k(g_k-2\pi/n)^2.
\]

37. **M37 — Gap entropy:**

\[
H_g=-\sum_k p_k\ln p_k,\qquad p_k=g_k/(2\pi).
\]

38. **M38 — Phase alignment:** maximum mean cosine alignment over a 360-point phase grid.

### D. Harmony potentials — M39–M48

39. **M39 — Lightness energy:**

\[
E_L=\sum_i\alpha_i\lambda_i(L_i-L_i^*)^2.
\]

40. **M40 — Chroma energy:**

\[
E_C=\sum_i\alpha_i\mu_i(C_i-C_i^*)^2.
\]

41. **M41 — Hue energy:**

\[
E_H=\sum_{i<j}A_{ij}w_{ij}q_iq_j
\operatorname{wrap}(\Delta h_{ij}-\theta^*_{ij})^2.
\]

42. **M42 — Contrast shortfall:**

\[
E_K=\sum_{(i,j)}\lambda_{ij}\max(0,\kappa_{ij}-CR_{ij})^2.
\]

43. **M43 — Chromatic-balance energy:**

\[
E_B=\left\|
\sum_i\alpha_iC_i(\cos h_i,\sin h_i)-b^*
\right\|^2.
\]

44. **M44 — Gamut violation energy:**

\[
E_G=\sum_i\lambda_i\max(0,-m_i)^2.
\]

45. **M45 — Redundancy energy:**

\[
E_R=\sum_{i<j}\rho_{ij}\max(0,D_{\min}-D_{ij})^2.
\]

46. **M46 — Semantic potential:** E_S = −ln p, defined only for 0 < p ≤ 1. The probability is supplied by a context model or human-authored configuration; it is not inferred by this kernel.

47. **M47 — Weighted total:** E = Σᵣ λᵣEᵣ, with nonnegative external weights.

48. **M48 — Normalized energy index:**

\[
H=\exp(-E/E_0),\qquad E\geq0,\ E_0>0.
\]

The returned number is a normalized model index, not a validated universal psychometric beauty scale.

### E. Optimization and robustness — M49–M53

49. **M49 — Finite argmin:** exact minimum among the finite candidates and precomputed costs supplied by the caller. It is not a continuous global optimizer.

50. **M50 — Projected diagonal-metric step:**

\[
x_{t+1}=\Pi_{[l,u]}(x_t-\eta M^{-1}\nabla E(x_t)).
\]

The routine performs one step; convergence requires an external bounded iteration policy.

51. **M51 — Strict local-minimum sufficient check:** for a symmetric 3×3 Hessian, positive leading principal minors (Sylvester criterion) and a gradient within tolerance. This certifies a strict local minimum only under the usual differentiability and stationarity assumptions; the caller supplies the Hessian and gradient.

52. **M52 — Pareto non-dominance:** a candidate is rejected if another supplied objective vector is no worse in all dimensions (within tolerance) and strictly better in at least one.

53. **M53 — Mean-variance robust sample objective:**

\[
J=\bar E+\mu\frac1N\sum_{k=1}^N(E_k-\bar E)^2,\qquad\mu\geq0.
\]

The result is a finite-sample robustness statistic, not a worst-case guarantee.

## 4. Public Reaper API

The module is implemented in research/color_harmony.rpr.

| Function | Contract |
|---|---|
| color_from_srgb(rgb) | Encoded sRGB triple → [L,C,h]; returns nothing for wrong shape or out-of-range channels |
| color_to_srgb(color) | [L,C,h] → encoded sRGB; rejects out-of-gamut colors instead of clipping |
| harmony_palette_srgb(name, origin, lightness, chroma, fit_chroma) | Builds actual RGB swatches for a hue scheme; optional bounded chroma fitting |
| palette_from_srgb(rgb_colors) | Converts 1–128 sRGB triples; returns nothing if any item is invalid |
| harmony_scheme(name, origin) | complement, triad, tetrad, analogous-3, analogous-5, regular-5, regular-6 |
| palette_geometry_report(colors, weights, adjacency, metric_weights, chroma_floor) | Returns circular mean, hue concentration, gap variance, graph distance, balance energy and count |
| model_catalog() | Stable M01–M53 catalogue |
| color_harmony_contract_report() | Version, model-count and pillar-count structural report |
| pillar_01...pillar_04...() | Four stable pillar descriptors |

The low-level M01–M53 exports are available for custom workflows. Inputs are explicit; no network, filesystem writes, device interrogation or implicit preference model is performed.


### Inverse color rendering and gamut handling

The implementation also converts polar OKLab coordinates back to sRGB. For a = C cos(h), b = C sin(h), it computes:

\[
\begin{aligned}
l'&=L+.3963377774a+.2158037573b,\\
m'&=L-.1055613458a-.0638541728b,\\
s'&=L-.0894841775a-1.2914855480b,\\
(l,m,s)&=((l')^3,(m')^3,(s')^3).
\end{aligned}
\]

Then the inverse OKLab matrix gives XYZ:

\[
\begin{aligned}
X&=1.2270138511l-.5577999807m+.2812561490s,\\
Y&=-.0405801784l+1.1122568696m-.0716766787s,\\
Z&=-.0763812845l-.4214819784m+1.5861632204s.
\end{aligned}
\]

The inverse of the M02 D65 matrix gives linear sRGB:

\[
\begin{bmatrix}R\\G\\B\end{bmatrix}=
\begin{bmatrix}
3.24045484&-1.53713885&-.49853155\\
-.96926639&1.87601093&.04155608\\
.05564342&-.20402585&1.05722516
\end{bmatrix}
\begin{bmatrix}X\\Y\\Z\end{bmatrix}.
\]

The standard sRGB encoding transfer function is then applied. color_to_srgb rejects channels outside [0,1] by more than a small numerical tolerance; it only clamps floating-point overshoot within that tolerance.

harmony_palette_srgb can optionally reduce chroma independently for each hue using 28 bisection iterations while preserving lightness and hue. It returns rows [L, fitted_C, hue, R, G, B]. This is a bounded sRGB gamut-fitting heuristic, not a certified maximum-chroma solver for every possible gamut profile. The base converter never silently clips a genuinely out-of-gamut color.

## 5. Mathematical status and theorem obligations

The following are conditional mathematical statements about the formal model. They must not be interpreted as proof of aesthetic universality.

| ID | Statement | Conditions | Evidence status |
|---|---|---|---|
| CH-THM-001 | A global minimizer exists | Nonempty compact feasible set; continuous objective | Conditional theorem; proof record requires independent review |
| CH-THM-002 | Relative-angle energy is invariant under common hue rotation | Energy depends only on pairwise angle differences and hue-independent terms | Algebraic proof obligation |
| CH-THM-003 | Hue penalty vanishes as a neutral color's chroma tends to zero | C₀ > 0, finite other inputs, salience q(C) as defined | Limit follows directly from definition |
| CH-THM-004 | Positive-definite Hessian at a stationary feasible point implies strict local minimum | Twice differentiability and admissible tangent-space condition | Standard second-order sufficient condition |
| CH-THM-005 | A Pareto-optimal point exists for continuous finite objectives on a nonempty compact feasible set | Finite objective count and compact feasible domain | Conditional theorem; proof record requires independent review |


### Conditional proof sketches

**CH-THM-001 — existence.** Let F be nonempty and compact, and let E:F→R be continuous. By the Weierstrass extreme value theorem, E(F) is compact in R and therefore contains its infimum. Hence there is P* in F with E(P*) = min(P in F) E(P). The assumptions are essential: an empty feasible set has no minimizer, and continuity on a noncompact domain does not guarantee attainment.

**CH-THM-002 — common hue rotation.** Suppose each angular term is a function only of wrapped pairwise differences. Under hᵢ' = hᵢ + φ, each difference becomes (hᵢ+φ)−(hⱼ+φ)=hᵢ−hⱼ. Its wrapped value and every pairwise angular term are unchanged. Their finite sum is unchanged. The complete objective is invariant only when its non-angular terms and feasible set are also invariant under the same rotation.

**CH-THM-003 — neutral hue salience.** For C₀>0,
\[
0\leq q(C)=\frac{C^2}{C^2+C_0^2}\leq\frac{C^2}{C_0^2}.
\]
The upper bound tends to zero as C→0, so by the squeeze theorem q(C)→0. This proves the declared salience limit, not a universal model of human color perception.

**CH-THM-004 — strict local minimum.** Let x* be a stationary feasible point of a twice continuously differentiable objective. Assume the Hessian restricted to the feasible tangent space is positive definite. Then there is m>0 such that the restricted quadratic form is at least m‖v‖² for every tangent direction v. Taylor expansion gives E(x*+v)−E(x*) = ½vᵀHv + o(‖v‖²), which is positive for every sufficiently small nonzero feasible displacement. Thus x* is a strict local minimum. For equality-constrained problems, regularity and the correct restricted (Lagrangian) Hessian must be used. The implementation check expects the caller to supply the gradient and Hessian in the relevant local coordinates (or tangent basis).

**CH-THM-005 — existence of a Pareto point.** Let F be nonempty compact and let f₁,…,fₘ:F→R be continuous, with m finite. The scalar function S(x)=Σⱼfⱼ(x) is continuous, so it attains a minimum at some x*. If a point y were no worse in every objective and strictly better in at least one, then S(y)<S(x*), contradicting minimality. Therefore x* is Pareto-optimal. This proof uses strictly positive weights (unit weights shown); it proves existence, not uniqueness or a preferred trade-off.

The implementation checks some finite predicates and numerical conditions; it is not a proof assistant and does not generate machine-checked proof objects. No test result promotes a claim status.


### Conditional proof sketches

**CH-THM-001 — existence.** Let F be nonempty and compact, and let E:F→R be continuous. By the Weierstrass extreme value theorem, E(F) is compact in R and therefore contains its infimum. Hence there is P* in F with E(P*) = min(P in F) E(P). The assumptions are essential: an empty feasible set has no minimizer, and continuity on a noncompact domain does not guarantee attainment.

**CH-THM-002 — common hue rotation.** Suppose each angular term is a function only of wrapped pairwise differences. Under hᵢ' = hᵢ + φ, each difference becomes (hᵢ+φ)−(hⱼ+φ)=hᵢ−hⱼ. Its wrapped value and every pairwise angular term are unchanged. Their finite sum is unchanged. The complete objective is invariant only when its non-angular terms and feasible set are also invariant under the same rotation.

**CH-THM-003 — neutral hue salience.** For C₀>0,
\[
0\leq q(C)=\frac{C^2}{C^2+C_0^2}\leq\frac{C^2}{C_0^2}.
\]
The upper bound tends to zero as C→0, so by the squeeze theorem q(C)→0. This proves the declared salience limit, not a universal model of human color perception.

**CH-THM-004 — strict local minimum.** Let x* be a stationary feasible point of a twice continuously differentiable objective. Assume the Hessian restricted to the feasible tangent space is positive definite. Then there is m>0 such that the restricted quadratic form is at least m‖v‖² for every tangent direction v. Taylor expansion gives E(x*+v)−E(x*) = ½vᵀHv + o(‖v‖²), which is positive for every sufficiently small nonzero feasible displacement. Thus x* is a strict local minimum. For equality-constrained problems, regularity and the correct restricted (Lagrangian) Hessian must be used.

**CH-THM-005 — existence of a Pareto point.** Let F be nonempty compact and let f₁,…,fₘ:F→R be continuous, with m finite. The scalar function S(x)=Σⱼfⱼ(x) is continuous, so it attains a minimum at some x*. If a point y were no worse in every objective and strictly better in at least one, then S(y)<S(x*), contradicting minimality. Therefore x* is Pareto-optimal. This proof uses strictly positive weights (unit weights shown); it proves existence, not uniqueness or a preferred trade-off.

### Evidence classes

- Definition/model: a declared mathematical construction.
- Conditional theorem: a theorem whose hypotheses are explicit.
- Computational check: a finite execution over stated inputs.
- Approximation: a numerical estimate with a finite algorithm and precision limitations.
- Empirical validation: observer studies and display tests, not yet supplied by this module.
- Open obligation: a proof or experiment still required.

## 6. Numerical and engineering limits

1. Trigonometric, square-root, logarithm, exponential and cube-root helpers are implemented as bounded iterative/series routines in Reaper source. They are deterministic approximations, not correctly-rounded replacements for a certified numerical library.
2. Hue is unstable near zero chroma; M07 reduces its influence but does not eliminate all numerical conditioning issues.
3. OKLab is the default perceptual coordinate model. No perceptual metric is exact for all observers, displays, adaptation states and surround conditions.
4. M13 requires a sampled boundary and a supplied inside/outside label. The inverse renderer targets the sRGB gamut; its optional chroma bisection is bounded and assumes a neutral-to-boundary in-gamut interval along each fixed-L/fixed-hue ray.
5. M21 approximates a geodesic by a supplied polyline.
6. M26 requires externally supplied CVD transforms.
7. M34/M38 perform a one-degree phase-grid scan.
8. M49 searches only the explicitly supplied finite candidate set.
9. M50 performs a single projected update.
10. M51 checks a caller-supplied gradient/Hessian; it does not derive them from an objective.
11. M53 uses finite samples and does not imply worst-case robustness.
12. palette_geometry_report deliberately reports multiple geometric metrics rather than collapsing all design intent into an unqualified “perfect palette” score.

Production use should bound inputs, specify units and display profile, record metric weights and preserve the configuration alongside every result.

## 7. Reproducible verification

Conformance source: tests/color_harmony_tests.rpr.

The Reaper CI workflow checks both source and test files before execution and requires the exact marker:

KASKAD_COLOR_HARMONY_V1:PASS

The suite exercises all public models M01–M53, four pillars, RGB conversion, scheme generation, malformed/out-of-range input and the end-to-end geometry report.

A passing run establishes conformance only for the tested implementation, inputs and reference runtime revision. It does not establish perceptual validity or the truth of the conditional theorem claims.

## 8. Research continuation

1. Validate numerical helper error bounds over declared input domains.
2. Add reference vectors generated independently from a trusted color-science implementation.
3. Add gamut boundary construction for explicit sRGB, Display-P3 and Rec.2020 profiles.
4. Add versioned CVD simulation fixtures with published provenance.
5. Compare OKLab and CAM16-UCS distance behavior against observer datasets.
6. Add analytic gradients and a bounded multi-start optimizer.
7. Add proof records with fully written derivations and independent review.
8. Run controlled human preference experiments; retain disagreement and confidence intervals.
9. Add a palette editor/workbench adapter consuming this API without duplicating the math.
10. Revisit the model weights only through versioned empirical evidence, not silent defaults.
