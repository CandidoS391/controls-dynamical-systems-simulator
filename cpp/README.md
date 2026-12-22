# C++ Computational Engine

The C++ directory implements the numerical and engineering models of the
Computational Systems and EM Toolkit. It provides time-domain simulation,
transfer-function algebra, feedback analysis, and Nyquist analysis and design.
The command-line driver runs configured transfer-function analyses and exports
numerical results as CSV for Python visualization.
See the [root README](../README.md) for the broader mathematical background.

## Directory structure

```text
cpp/
├── include/       # Class declarations and header-only interfaces/data types (.h)
├── src/           # Implementations and example drivers (.cc)
│   └── main.cc    # Simulation/export routines and executable entry point
├── tests/         # Standalone C++ regression checks
├── Makefile       # Builds the simulation executable
└── README.md
```

The generated executable is `cpp/simulation`. Shared output data lives in
[`../output/`](../output/), and visualization scripts live in
[`../python/plotting/`](../python/plotting/). The Makefile builds one executable;
it does not currently produce a separate library or automated test target.

## Implemented components

### State, signals, and physical models

| Component | Responsibility |
| --- | --- |
| `StateVector` | Stores a dynamic vector of doubles, with element access, addition, scalar multiplication, and stream output. |
| `DynamicalSystem` | Abstract interface for evaluating a state derivative at a specified state and time. |
| `FirstOrderDecay` | Models scalar exponential decay. |
| `HarmonicOscillator` | Models an ideal undamped oscillator using position and velocity. |
| `DampedOscillator` | Adds velocity-proportional damping to the oscillator. |
| `ForcedOscillator` | Adds an external `InputSignal` to the damped oscillator. |
| `RLCCircuit` | Models a driven series resistor–inductor–capacitor circuit using charge and current. |
| `InputSignal` | Abstract time-dependent scalar input interface. |
| `ConstantSignal`, `StepSignal`, `RampSignal`, `SineSignal` | Supply constant, delayed-step, delayed-ramp, and sinusoidal inputs. |
| `ImpulseSignal` | Supplies a finite rectangular pulse over a specified time interval, rather than an ideal Dirac impulse. |

The physical models implement these equations:

| Model | Governing equation | State |
| --- | --- | --- |
| First-order decay | $\dot{x}=-kx$ | $[x]$ |
| Harmonic oscillator | $\ddot{x}+\omega^2x=0$ | $[x,v]$ |
| Damped oscillator | $\ddot{x}+c\dot{x}+kx=0$ | $[x,v]$ |
| Forced oscillator | $\ddot{x}+c\dot{x}+kx=u(t)$ | $[x,v]$ |
| Series RLC circuit | $L\ddot{q}+R\dot{q}+q/C=V(t)$ | $[q,i]$ |

The mechanical oscillator coefficients use a unit-mass or mass-normalized
formulation. In the circuit model, $i=\dot{q}$, and the input represents voltage.
The circuit is the implemented electrical simulation; this directory does not
currently contain a general electromagnetic field solver.

### Numerical integration and response measurements

`EulerIntegration` implements explicit Euler stepping for
$\dot{\mathbf{y}}=f(\mathbf{y},t)$:

$$
\mathbf{y}_{n+1}=\mathbf{y}_n+\Delta t\,f(\mathbf{y}_n,t_n).
$$

`RK4Integration` implements classical fourth-order Runge–Kutta, combining four
derivative evaluations with weights $1,2,2,1$. Both classes return a new state for
one fixed step; the caller owns the time loop, step size, and initial conditions.
There is no adaptive step-size controller or shared abstract integrator class.

`PerformanceAnalysis` consumes time and response samples to estimate overshoot,
percent overshoot, delay time, 10–90% rise time, and settling time within a
specified percentage band. It treats the final response sample as the steady-state
value, so the supplied trajectory must be long enough for that approximation to
be meaningful.

### Transfer functions and feedback systems

`TransferFunction` represents $G(s)=N(s)/D(s)$ using real polynomial coefficients
in descending powers of $s$. For example, `{1, 6, 11, 6}` represents
$s^3+6s^2+11s+6$. Its implemented capabilities include:

- Real and complex evaluation; pole and zero calculation using analytical
  linear/quadratic roots and a Durand–Kerner iteration for higher degrees.
- Series and parallel composition, unity negative feedback, subtraction, and
  division of transfer functions.
- Properness classification, pole-based stability classification, system type
  from poles at the origin, and limits used in error-constant calculations.
- Partial-fraction expansion for strictly proper transfer functions, supporting
  simple poles and double real poles. Repeated complex poles and multiplicities
  greater than two are unsupported.

`FeedbackSystem` composes forward-path $G(s)$, feedback-path $H(s)$, and desired
transfer functions. It calculates the loop transfer function $GH$, the negative
feedback response

$$
T(s)=\frac{G(s)}{1+G(s)H(s)},
$$

and the difference between desired and actual responses. It also implements
step, ramp, and parabolic error-constant calculations and forward/feedback
sensitivity transfer functions. `ErrorConstantType` identifies the input category.

`SensitivityAnalysis` constructs the nominal transfer function and normalized
parameter sensitivity for the specific parameterization
$T(s,k)=(A_1+kA_2)/(A_3+kA_4)$, where the $A_i$ are polynomials in $s$.
`FeedbackSystem` combines these parameter sensitivities with path sensitivities.

`RouthTable` constructs a Routh–Hurwitz table from characteristic polynomial
coefficients. It handles zero rows through an auxiliary-polynomial derivative
and near-zero pivots through a small positive replacement. `StabilityStatus`
provides stable, marginally stable, and unstable classifications for this class
and `TransferFunction`.

`SignalFlowGraph` represents named nodes and transfer-function branches. It uses
depth-first searches to find forward paths and loops, then combines their gains
using a Mason-style calculation. `Branch`, `Path`, and `Loop` are supporting data
structures. The determinant calculation includes individual loops and pairs of
non-touching loops, but not products of three or more non-touching loops. Loop
deduplication compares node sets, so distinct loops through the same nodes are
not distinguished.

### Frequency-domain analysis and design

- `FrequencyResponse` evaluates $G(j\omega)$ over supplied nonnegative angular
  frequencies, storing complex responses, linear magnitudes, and phases in
  radians. It also generates linearly spaced frequency sweeps.
- `NyquistAnalysis` generates a finite right-half-plane contour, optionally
  indented around the origin, and maps it through a transfer function. It counts
  clockwise encirclements of $-1$, counts open-loop right-half-plane poles, and
  applies $Z=N+P$. Separate frequency sweeps estimate gain/phase crossovers by
  interpolation and calculate linear gain margin and phase margin in degrees.
- `NyquistDesign` samples the unity-feedback resonant peak
  $\lvert KG(j\omega)/(1+KG(j\omega))\rvert$ and searches for a requested peak
  using gain bisection. It also evaluates lead, lag, and combined lead-lag
  compensated plant responses. A first-order compensator is
  $K(s+z)/(s+p)$: lead requires $p>z>0$, while lag requires $z>p>0$.
  The combined method multiplies both factors with a single gain.

These numerical estimates depend on the sampled frequency range and tolerances.
`NyquistAnalysis` reports the first detected crossover of each kind and throws
`CrossoverNotFound` for a missing crossover. The executable handles each missing
crossover independently and still exports the contour and available metrics.
The resonant-peak gain search assumes an increasing peak over the selected gain
bracket. The higher-degree root iterator returns its final estimates even if its
iteration limit is reached.

## Component relationships

For a time-domain simulation, the driver creates an initial `StateVector`, a
concrete `DynamicalSystem`, and an integrator. Each integration step calls the
model's virtual `Derivative()` method and returns the next state. Forced models
evaluate `InputSignal::Value(time)` during derivative calculations. They hold
non-owning references to signals, which must outlive the models. The driver
advances time and writes samples; `PerformanceAnalysis` can consume sampled
response vectors separately.

The control-analysis path centers on `TransferFunction`: feedback systems and
signal-flow graphs compose transfer functions, sensitivity analysis produces
them, and frequency/Nyquist classes evaluate them. `RouthTable` instead takes
polynomial coefficients directly. There is no automatic conversion between the
physical `DynamicalSystem` models and transfer functions.

`ConfigLoader` uses `nlohmann/json` to parse and validate the transfer-function
coefficients and optional analysis blocks. It returns a `SimulationConfig`
with a `TransferFunctionConfig` and optional `FrequencyResponseConfig`,
`NyquistConfig`, `NyquistDesignConfig`, `FeedbackSystemConfig`, and
`SensitivityConfig` settings, plus `PerformanceConfig` for sampled response
samples. The driver constructs the plant from the
validated `system` coefficients. It builds independent parameter models
for general sensitivity or path models for the optional
`FeedbackParameterSensitivityConfig`. The numerical classes work with C++
values, independent of JSON. See the [configuration guide](../configs/README.md)
for field requirements.

## Compilation and Execution

The build requires Make, a C++17 compiler (default `g++`), and the
`nlohmann/json` headers. The Makefile uses `brew --prefix nlohmann-json`
to locate the headers.

From the repository root, build the executable and pass it exactly one JSON
transfer function configuration file.

```sh
make -C cpp
./cpp/simulation configs/examples/basic_transfer_function.json
```

Alternatively, build and run in one command from the repository root.
The `run` target executes inside `cpp/`, so relative configuration and export
paths start there. Run the analysis examples from the repository root because
their CSV paths start with `output/`.

```sh
make -C cpp run CONFIG=../configs/examples/basic_transfer_function.json
```

The executable prints the system name, poles, zeros, stability, system type,
and DC gain. It exits with code `0` on success, `1` if loading or analysis
fails, or `2` if the argument list is invalid. The basic example prints only the
system summary. A configuration can enable frequency response, Nyquist stability,
Nyquist design, feedback analysis, independent parameter sensitivity, and
time-domain performance in the same run.

Use `make -C cpp CXX=clang++` to select Clang. After editing headers, run
`make -C cpp clean` followed by `make -C cpp` because the Makefile does not
track header dependencies.

### Run feedback system analysis

The top-level `system` supplies the forward path $G(s)$. In
`analysis.feedback_system`, set `feedback_path` for $H(s)$ and
`desired_transfer_function` for $T_d(s)$. Both objects use the same
`numerator` and `denominator` coefficient arrays as the forward path, with an
optional `name`. The loader checks that each array contains finite numbers
and that the first denominator coefficient is nonzero. A zero numerator
such as `[0]` is valid. The block defaults to enabled when present. Omit it
or set `"enabled": false` to skip feedback analysis.

Build and run the [basic feedback example](../configs/examples/basic_feedback_system.json)
from the repository root.

```sh
make -C cpp
./cpp/simulation configs/examples/basic_feedback_system.json
```

The executable prints the forward plant summary, then the numerator and
denominator for the open-loop response $L=GH$, the closed-loop response
$T=G/(1+L)$, and the transfer error $E=T_d-T$. For the unity-feedback example,
$T(s)=2/(s+4)$, so the CLI reports a closed-loop pole at $-4$, no finite zeros,
stable classification, and DC gain $0.5$.

The same run prints the step, ramp, and parabolic error constants
$K_s$, $K_r$, and $K_{pa}$. These are the reciprocals of the limits of
$E(s)/s^m$ as $s\to0$ for $m=0,1,2$, respectively. The basic example
yields $2,0,0$. Conventional static error constants use the open-loop
transfer function. Interpreting either kind as a steady-state tracking
quantity requires the conditions of the final value theorem.

The CLI also prints the normalized path sensitivity transfer functions
$S_G=1/(1+L)$ and $S_H=-L/(1+L)$. For the basic example they are
$(s+2)/(s+4)$ and $-2/(s+4)$. If a zero path or zero closed-loop response
makes the normalization undefined, the CLI labels the affected expressions
as formal limits.

Poles, zeros, and stability are reported in characteristic form. The printed
coefficients may contain an extra common factor from transfer-function division.
If the DC limit is nonfinite, the CLI reports the gain as undefined. A singular
closed-loop denominator causes the run to fail with exit code `1`. Feedback
analysis prints to the console. CSV files are produced by the other enabled
analyses.

### Run independent parameter sensitivity

Use `analysis.sensitivity` with a finite real `k_parameter` and four
coefficient arrays `a_1` through `a_4` to define
$T(s,k)=(A_1(s)+kA_2(s))/(A_3(s)+kA_4(s))$. This model is specified
independently of the required top-level `system`. From the repository
root after building, run

```sh
./cpp/simulation configs/examples/parameter_sensitivity.json
```

This example gives the nominal model $T(s,2)=1/(s+2)$ and normalized
sensitivity $S_k=(k/T)\,\partial T/\partial k=-2/(s+2)$. A zero nominal
denominator is rejected. A zero nominal numerator leaves the normalized
sensitivity undefined. The results are printed to the console.

### Run combined feedback parameter sensitivity

Add `analysis.feedback_system.parameter_sensitivity` with one
`k_parameter` and a `forward_path` model, a `feedback_path` model, or both.
Each model uses the same four polynomial arrays as the independent analysis.
Omitting a model holds that path fixed. At the specified $k$, the loader
compares each supplied model to its configured path by polynomial
cross-multiplication and rejects mismatches.

```sh
./cpp/simulation configs/examples/feedback_parameter_sensitivity.json
```

For $G(s,k)=k/(s+1)$ and $H(s,k)=k$ at $k=1$, the CLI prints the forward
contribution $(s+1)/(s+2)$, the feedback contribution $-1/(s+2)$, and their
sum $s/(s+2)$. The CLI reports undefined contributions when a required
normalization involves a zero nominal response or a parameterized zero
feedback path. Omit the block or set `"enabled": false` to skip it.
See the [configuration guide](../configs/README.md#combined-feedback-parameter-sensitivity)
for the complete field layout.

### Run time-domain performance analysis

Supply `analysis.performance` with either inline `time_values` and
`response_values` or CSV `input_file`, `time_column`, and `response_column`.
Both forms require a positive `settling_tolerance_percent`. From the repository
root, build and run either example.

```sh
make -C cpp
./cpp/simulation configs/examples/time_domain_performance.json
./cpp/simulation configs/examples/time_domain_performance_csv.json
```

`PerformanceAnalysis` uses the final response sample as its steady-state
estimate. A short or drifting record can bias every measurement. Delay
time uses the first sample at or beyond 50% of the final value, and rise
time uses the interval between the 10% threshold sample and a later 90%
threshold sample. The routine uses sample times without interpolation.
Settling time starts at the first sample after the last excursion outside
the tolerance band within the supplied record. The final sample is
necessarily inside its own band, so even an unsettled response can produce
a reported settling time.

With a zero or near-zero final value (magnitude below `1e-8`), the existing
methods report overshoot, percentage overshoot, delay, rise, and settling
measurements as undefined. A record without a later 90% sample can still
produce the other measurements. See the
[configuration guide](../configs/README.md#time-domain-performance) for
the field layout.

Set `response_output_file` or `metrics_output_file` to export sample data or
measurements. The metrics export includes the peak and the actual sampled
delay, rise, and settling coordinates. The inline example writes both CSVs
for the [performance plot](../python/README.md#plot-time-domain-performance).

### Run the origin-limit regression

The standalone regression checks small nonzero coefficients, explicit trailing
zeros, and an identically zero numerator. From the repository root, use a
temporary directory for the test executable.

```sh
test_dir=$(mktemp -d)
c++ -std=c++17 -Wall -Werror -Icpp/include \
  cpp/tests/origin_limit_test.cc cpp/src/TransferFunction.cc \
  -o "$test_dir/origin_limit_test"
"$test_dir/origin_limit_test"
```

The test exits with code `0` on success and prints a diagnostic if an
expected limit differs.

## Data export and visualization

The frequency response, Nyquist stability, and Nyquist design analyses export
CSVs to the paths specified in the JSON.
Relative paths resolve from the working directory, and parent directories must
exist. Exports replace files at their destination paths. Complex values use
separate real and imaginary columns, and frequency is in rad/s.

| Analysis | Example in `configs/examples/` | CSV output |
| --- | --- | --- |
| Frequency response | `frequency_response.json` | Sampled complex response, magnitude, and phase in radians |
| Nyquist stability | `nyquist_analysis.json` | Contour coordinates and a separate metrics CSV with crossover data, linear gain margin, and phase margin in degrees. Missing crossover metrics are recorded as `NaN`. |
| Gain-factor design | `nyquist_gain_factor_design.json` | Original and gain-scaled responses for fixed or searched gains |
| Lead design | `nyquist_lead_design.json` | Original and lead-compensated responses |
| Lag design | `nyquist_lag_design.json` | Original and lag-compensated responses |
| Lead-lag design | `nyquist_lead_lag_design.json` | Original and lead-lag-compensated responses |

Each enabled Nyquist design selects one compensation method and can compare
multiple named networks on the same linear or logarithmic sweep.
`ExportNyquistDesign()` writes one row per network and frequency, with a
one-based network index, name, applied gain, angular frequency, and both complex
responses. It reports pole and zero locations for lead, lag, and lead-lag.
For gain-factor designs, the driver reports the achieved resonant peak and the
target when supplied. The peak calculation and bisection use a separate linear
sweep from zero to `max_frequency` with `num_samples`, even when the exported
sweep is logarithmic or starts above zero.

Time-domain and pole-zero exports remain available through standalone routines
in `main.cc`. The JSON entry point does not dispatch to those routines.

From the repository root, generate a lead-lag CSV and render its figure with
Python and Matplotlib.

```sh
mkdir -p output
./cpp/simulation configs/examples/nyquist_lead_lag_design.json
python3 python/plotting/nyquist_lag_lead_design_plot.py --no-show
```

See the [Python guide](../python/README.md#plot-nyquist-compensation-designs)
for plotting options and the [output guide](../output/README.md) for the CSV
schema and tracked figures.
