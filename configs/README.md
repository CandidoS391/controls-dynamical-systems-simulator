# Configuration files

This directory holds example JSON inputs for the Computational Systems and EM
Toolkit. JSON keeps model parameters separate from C++ source in a readable,
machine-parseable format. The executable can run a [physical simulation](#physical-simulations)
on its own or alongside a transfer function. Pass a configuration file to
analyze a transfer function and run any enabled frequency response, Nyquist
stability, [Nyquist design](#nyquist-design), [feedback system](#feedback-system),
[parameter sensitivity](#parameter-sensitivity), and
[time-domain performance](#time-domain-performance) analyses in one invocation.
The feedback and sensitivity examples require an executable built with those
analysis features.
See the [project README](../README.md) for the broader project scope.

## Directory structure

```text
configs/
├── README.md
└── examples/
    ├── basic_transfer_function.json
    ├── basic_feedback_system.json
    ├── damped_oscillator.json
    ├── feedback_parameter_sensitivity.json
    ├── first_order_decay.json
    ├── forced_oscillator_constant.json
    ├── forced_oscillator_impulse.json
    ├── forced_oscillator_ramp.json
    ├── forced_oscillator_sine.json
    ├── forced_oscillator_step.json
    ├── forced_oscillator_step_performance.json
    ├── frequency_response.json
    ├── harmonic_oscillator.json
    ├── nyquist_analysis.json
    ├── nyquist_gain_factor_design.json
    ├── nyquist_lead_design.json
    ├── nyquist_lag_design.json
    ├── nyquist_lead_lag_design.json
    ├── parameter_sensitivity.json
    ├── rlc_circuit_step.json
    ├── rlc_circuit_step_performance.json
    ├── time_domain_performance.json
    └── time_domain_performance_csv.json
```

## Physical simulations

Run either example from the repository root. Both write separate Euler and
RK4 CSVs under `output/`, replacing existing files at those paths.

```bash
make -C cpp
mkdir -p output
./cpp/simulation configs/examples/forced_oscillator_sine.json
./cpp/simulation configs/examples/rlc_circuit_step.json
```

Use `simulation` alone for a standalone run. Add a top-level `analysis` object
to [measure a simulated state](#time-domain-performance). A top-level `system`
can define an independent transfer function in the same file. Its coefficients
do not set the physical model or its input.

For example, this complete configuration requests one integrator.

```json
{
  "simulation": {
    "name": "Free vibration",
    "model_type": "harmonic_oscillator",
    "parameters": { "angular_frequency": 1.0 },
    "initial_state": [1.0, 0.0],
    "start_time": 0.0,
    "end_time": 10.0,
    "time_step": 0.01,
    "integration_methods": [
      { "method": "rk4", "output_file": "output/free_vibration_rk4.csv" }
    ]
  }
}
```

Give each run a nonempty `name`. All numeric fields must be finite.
`initial_state` specifies the state **at** `start_time` in the order below.
Keep time and physical units consistent. The oscillator coefficients assume
unit mass or normalization by mass. See the [governing equations](../cpp/README.md#state-signals-and-physical-models).

| `model_type` | Fields in `parameters` | `initial_state` | CSV |
| --- | --- | --- | --- |
| [`first_order_decay`](examples/first_order_decay.json) | Positive `decay_rate` | $[x_0]$ | `time,x` |
| [`harmonic_oscillator`](examples/harmonic_oscillator.json) | Positive `angular_frequency` in rad/s | $[x_0,v_0]$ | `time,x,v` |
| [`damped_oscillator`](examples/damped_oscillator.json) | Nonnegative `damping_coefficient`, positive `stiffness` | $[x_0,v_0]$ | `time,x,v` |
| [`forced_oscillator`](examples/forced_oscillator_step.json) | Nonnegative `damping_coefficient`, positive `stiffness` | $[x_0,v_0]$ | `time,x,v` |
| [`rlc_circuit`](examples/rlc_circuit_step.json) | Nonnegative `resistance`, positive `inductance` and `capacitance` | $[q_0,i_0]$ | `time,q,i` |

Set `end_time` greater than `start_time` and `time_step` strictly positive.
The engine rejects unrepresentable time grids and limits each method to
10,000,000 steps. It includes both endpoints, shortening the final step
when necessary. A step at least as long as the interval produces two rows
of samples.

List `euler`, `rk4` or both once each in `integration_methods`. Each entry
needs its own nonempty `output_file` path. Relative paths start at the
working directory. Create parent directories before running C++. Both
methods use the same initial state and sample times.

### Input signals

Supply `simulation.input_signal` for `forced_oscillator` and `rlc_circuit`
only. Set `type` and the corresponding fields directly in this object,
for example `{"type": "step", "amplitude": 1.0, "start_time": 0.5}`.
The signal supplies force per unit mass or series circuit voltage. Signal
times use the simulation clock, so a step starting before the initial
time is already active at the first sample. Amplitude and slope may be signed
or zero.

| `input_signal.type` | Other required fields | Behavior |
| --- | --- | --- |
| [`constant`](examples/forced_oscillator_constant.json) | `amplitude` | Constant throughout the simulation |
| [`step`](examples/forced_oscillator_step.json) | `amplitude`, `start_time` | Zero before the start, then the specified amplitude |
| [`ramp`](examples/forced_oscillator_ramp.json) | `slope`, `start_time` | Zero before the start, then $m(t-t_0)$ |
| [`sine`](examples/forced_oscillator_sine.json) | `amplitude`, positive `angular_frequency` | $A\sin(\omega t)$ with angular frequency in rad/s |
| [`impulse`](examples/forced_oscillator_impulse.json) | `amplitude`, `start_time`, `end_time` | Amplitude $A$ on the closed interval from start to end, zero elsewhere. End must exceed start. |

**Sampling limits.** The pulse has finite height and width. Its continuous
area is amplitude times duration and it does not implement a Dirac delta.
Euler samples the input at the start of each step. RK4 also samples the
midpoint and endpoint. Neither method splits a step at a switch. A jump
can reduce accuracy even on a grid boundary, and a narrow pulse can fall
between all samples. Use several steps across the pulse and compare results
after halving the step size. See the [convergence check](../cpp/README.md#numerical-convergence).

## Transfer function format

For transfer function analysis, supply a top-level `system` object with these fields.

| Field | JSON type | Meaning |
| --- | --- | --- |
| `name` | String | Nonempty descriptive label for the system. |
| `numerator` | Array of numbers | Coefficients of the numerator polynomial $N(s)$. |
| `denominator` | Array of numbers | Coefficients of the denominator polynomial $D(s)$. |

Following the C++ `TransferFunction` convention, coefficients are listed in
descending powers of $s$. An array of length $n+1$ starts with the coefficient
of $s^n$ and ends with the constant term. Include zero coefficients for missing
intermediate powers. Both arrays must be nonempty and contain finite numbers.
The first denominator coefficient must be nonzero. A zero numerator is valid
and can be represented as `[0]`.

## Basic transfer function example

The [basic example](examples/basic_transfer_function.json) contains only the
required `system` object.

```json
{
  "system": {
    "name": "Basic Transfer Function",
    "numerator": [1.0],
    "denominator": [1.0, 3.0, 2.0]
  }
}
```

$$
G(s) = \frac{1}{s^2 + 3s + 2} = \frac{1}{(s+1)(s+2)}.
$$

The executable prints the system name, poles ($-1$ and $-2$), finite zeros
(none), stability (stable), system type (0), and DC gain (0.5). This example
produces console output only.

## Feedback system

Place `feedback_system` inside `analysis`. The top-level `system` supplies the
forward path $G(s)$. The [basic feedback example](examples/basic_feedback_system.json)
uses $G(s)=2/(s+2)$, a unity feedback path $H(s)=1$, and a desired transfer
function $T_d(s)=1$.

| Field | JSON type | Meaning |
| --- | --- | --- |
| `enabled` | Boolean | Defaults to `true` when the block is present. |
| `feedback_path` | Object | Required when enabled. Defines $H(s)$. |
| `desired_transfer_function` | Object | Required when enabled. Defines $T_d(s)$. |
| `parameter_sensitivity` | Object | Optional [shared-parameter analysis](#combined-feedback-parameter-sensitivity) for the forward and feedback paths. |

Both nested transfer functions require `numerator` and `denominator` arrays
and follow the [same coefficient rules](#transfer-function-format) as the
top-level system. Each nested object can include a nonempty `name`. When
omitted, the loader uses the field name as its label. Omit the whole block
to leave feedback unconfigured, or set `"enabled": false` to skip path
validation. Feedback settings can appear alongside the other analysis blocks.

From the repository root, build and load the example.

```sh
make -C cpp
./cpp/simulation configs/examples/basic_feedback_system.json
```

The CLI prints the forward plant summary, the loop and closed-loop transfer
functions, the transfer error, and the closed-loop poles, zeros, stability,
and DC gain when finite. It also reports the step, ramp, and parabolic constants
derived from $E=T_d-T$ and the normalized forward-path and feedback-path
sensitivities. The feedback analysis writes its results to the console.

### Combined feedback parameter sensitivity

Add `parameter_sensitivity` inside `analysis.feedback_system`. Set one
`k_parameter` for the entire block and include `forward_path`, `feedback_path`,
or both. Here each supplied path is a model with `a_1` through `a_4` using the
[polynomial format](#parameter-sensitivity) below. A path omitted from this
block is held fixed and contributes zero when the closed-loop response is
nonzero. Set `"enabled": false` to skip this block while keeping the other
feedback results.

At the nominal value of $k$, the forward model must match the top-level
`system`, and the feedback model must match the enclosing feedback path
`analysis.feedback_system.feedback_path`. The loader compares the transfer
functions algebraically, so equivalent common factors and coefficient scaling
are accepted within numerical tolerance.

The [combined example](examples/feedback_parameter_sensitivity.json) uses
$G(s,k)=k/(s+1)$ and $H(s,k)=k$ at $k=1$. From the repository root, run

```sh
make -C cpp
./cpp/simulation configs/examples/feedback_parameter_sensitivity.json
```

The forward and feedback contributions are $(s+1)/(s+2)$ and $-1/(s+2)$, giving
a combined sensitivity of $s/(s+2)$. The CLI reports undefined normalized
results where applicable, including for an identically zero closed-loop
response or an identically zero nominal feedback path that is parameterized.

## Parameter sensitivity

Use `analysis.sensitivity` for an independent transfer function

$$
T(s,k)=\frac{A_1(s)+kA_2(s)}{A_3(s)+kA_4(s)}.
$$

| Field | Meaning |
| --- | --- |
| `enabled` | Optional Boolean. Defaults to `true` when the block is present. |
| `k_parameter` | Required finite real number giving the nominal value of $k$. |
| `a_1`, `a_2`, `a_3`, `a_4` | Required nonempty arrays of finite coefficients in descending powers of $s$. Use `[0]` for a zero polynomial. |

The combined denominator $A_3+kA_4$ must be nonzero at the nominal parameter.
The configuration must include a top-level `system` or `simulation`. The
parameterized model is independent of both. The executable prints the nominal $T(s,k)$ and its normalized sensitivity
$(k/T)\,\partial T/\partial k$. A zero nominal transfer function makes this
sensitivity undefined. Omit the block or set `"enabled": false` to skip it.

The [parameter sensitivity example](examples/parameter_sensitivity.json) uses
$T(s,k)=1/(s+k)$ at $k=2$. From the repository root, run

```sh
make -C cpp
./cpp/simulation configs/examples/parameter_sensitivity.json
```

The expected sensitivity is $-2/(s+2)$. This analysis writes to the console.

## Time-domain performance

Use `analysis.performance` to measure a sampled response. Choose exactly
one source from inline samples, an existing CSV, or a state from the current
simulation. A top-level `simulation` can run without a transfer function.

| Field | Meaning |
| --- | --- |
| `enabled` | Optional Boolean. Defaults to `true` when the block is present. |
| `time_values`, `response_values` | Inline input. Supply two nonempty arrays of finite numbers with equal length and strictly increasing times. |
| `input_file` | CSV input path, relative to the process working directory if it is not absolute. |
| `time_column`, `response_column` | Required for CSV input. Select two columns by case-sensitive header name. |
| `simulation_method`, `response_column` | Select `euler` or `rk4` from the configured integration methods and a state from the same simulation. Omit `input_file` and `time_column`. |
| `settling_tolerance_percent` | Required finite positive percentage. Use `5` for a ±5% band. |
| `response_output_file` | Optional CSV destination for the samples as `time,response` in the original input units. |
| `metrics_output_file` | Optional CSV destination for the six measurements, settling tolerance, and event coordinates. Unavailable values are written as `NaN`. |

For simulation input, select `x` for first-order decay, `x` or `v` for
oscillators, and `q` or `i` for RLC circuits. The engine retains the
selected samples in memory and analyzes them after all methods finish.
The [oscillator example](examples/forced_oscillator_step_performance.json)
measures RK4 position and the [RLC example](examples/rlc_circuit_step_performance.json)
measures Euler charge. Both export the response and metrics separately.

For example, the following top-level `analysis` block works alongside a
forced oscillator simulation that includes RK4. The export fields can be
omitted for console measurements only.

```json
{
  "analysis": {
    "performance": {
      "simulation_method": "rk4",
      "response_column": "x",
      "settling_tolerance_percent": 5,
      "response_output_file": "output/forced_oscillator_step_response.csv",
      "metrics_output_file": "output/forced_oscillator_step_metrics.csv"
    }
  }
}
```

For CSV input, the file needs a header and at least one data row. Each selected header
name must appear once. Rows must match the header width, selected values must
be finite numbers, and times must strictly increase. Quoted fields on one
line are supported. The Euler and RK4 exporters use `time` with columns such
as `x` for position or `q` for charge.

Omit the block or set `"enabled": false` to skip these measurements. Build
and run either the [inline example](examples/time_domain_performance.json)
or the [CSV example](examples/time_domain_performance_csv.json) from the
repository root. If `output/time_domain_response.csv` is absent, create it
from the inline example's response export. The sample CSV is ignored by Git.

```sh
make -C cpp
mkdir -p output
./cpp/simulation configs/examples/time_domain_performance.json
test -f output/time_domain_response.csv || cp output/performance_response.csv output/time_domain_response.csv
./cpp/simulation configs/examples/time_domain_performance_csv.json
```

Both examples report a steady-state estimate of 10, overshoot of 2 (20%),
delay time of 3, rise time of 3, and settling time of 7. Times use the
input time units. The final response sample serves as the steady-state
estimate. This does not establish convergence for periodic, divergent, short,
or sparsely sampled responses.
See the [C++ measurement overview](../cpp/README.md#numerical-integration-and-response-measurements)
for the underlying analysis.

The inline example exports both CSVs for the
[Python plot](../python/README.md#plot-time-domain-performance). All three
sources accept the same export fields. The destination directories must exist.
Use distinct paths for performance exports, simulation outputs and CSV input.

## Frequency response format

To export a linearly spaced sweep of $G(j\omega)$, place `analysis` alongside
`system` and nest the sweep settings under `frequency_response`. The
[frequency response example](examples/frequency_response.json) evaluates
$G(s)=1/(s+1)$ at 500 frequencies from 0 to 20 rad/s, including both endpoints.

```json
{
  "system": {
    "name": "First Order Frequency Response",
    "numerator": [1.0],
    "denominator": [1.0, 1.0]
  },
  "analysis": {
    "frequency_response": {
      "enabled": true,
      "min_frequency": 0.0,
      "max_frequency": 20.0,
      "num_samples": 500,
      "output_file": "output/frequency_response.csv"
    }
  }
}
```

Omit `analysis.frequency_response` or set its `enabled` field to `false` to
skip export. A disabled block can contain just `"enabled": false`.

| Field | JSON type | Meaning |
| --- | --- | --- |
| `enabled` | Boolean | Optional. Defaults to `true` when the object is present. |
| `min_frequency` | Number | Required when enabled. Finite lower bound in rad/s, at least zero. |
| `max_frequency` | Number | Required when enabled. Finite upper bound in rad/s, greater than the lower bound. |
| `num_samples` | Integer | Required when enabled. At least two samples and within the range of `std::size_t`. |
| `output_file` | String | Optional, nonempty CSV path. Defaults to `output/frequency_response.csv`. |

The CSV columns are `frequency` (rad/s), `real`, `imaginary`, `magnitude`
(linear scale), and `phase` (radians).

## Nyquist stability analysis

The [Nyquist example](examples/nyquist_analysis.json) uses the open-loop
transfer function

$$
G(s) = \frac{10}{s^3 + 6s^2 + 11s + 6}.
$$

```json
{
  "system": {
    "name": "Nyquist Stability Analysis",
    "numerator": [10.0],
    "denominator": [1.0, 6.0, 11.0, 6.0]
  },
  "analysis": {
    "nyquist": {
      "enabled": true,
      "max_frequency": 100.0,
      "num_samples": 10000,
      "indentation_radius": 0.0,
      "output_file": "output/nyquist_data.csv",
      "metrics_file": "output/nyquist_metrics.csv"
    }
  }
}
```

| Field | JSON type | Requirement or default |
| --- | --- | --- |
| `enabled` | Boolean | Defaults to `true` when the block is present. Omit the block or set this to `false` to skip the analysis. |
| `max_frequency` | Number | Required when enabled. The loader accepts finite positive values. Use a value above $10^{-6}$ rad/s for the crossover searches. |
| `num_samples` | Integer | Required when enabled. At least 3 samples per contour segment and per crossover sweep. |
| `indentation_radius` | Number | Defaults to `0.0`. A positive value detours around the origin. The radius must be finite, nonnegative, and smaller than `max_frequency`. |
| `output_file` | String | Contour CSV. Defaults to `output/nyquist_data.csv`. |
| `metrics_file` | String | Relative stability CSV. Defaults to `output/nyquist_metrics.csv`. |

The two paths must be nonempty and distinct. To run both analyses, place
`nyquist` and `frequency_response` side by side inside the same `analysis`
object and use a separate file for each of the three exports.

The console reports open-loop and closed-loop right-half-plane pole counts,
net encirclements of $(-1,0)$, closed-loop stability, and relative stability
metrics. The example has zero encirclements and a stable closed loop.

- The contour CSV pairs each point in the $s$-plane with its mapped value
  using `s_real`, `s_imaginary`, `mapped_real`, and `mapped_imaginary`.
  Adjacent segments share endpoints, so the example writes 29,998 data rows.
- The metrics CSV records both crossover frequencies (rad/s), their mapped
  coordinates, the gain margin (linear ratio), and the phase margin (degrees).
  A missing phase crossover gives `NaN` for its coordinates, frequency, and
  gain margin. A missing gain crossover similarly affects the phase margin.
  The other crossover and the contour remain available.

## Nyquist design

Use `analysis.nyquist_design` to specify one compensation method and a shared
frequency sweep for one or more named networks. All four examples use the
same plant as the [Nyquist stability analysis](#nyquist-stability-analysis).

The executable evaluates each configured compensator and writes the original
and compensated responses to `output_file`. The separate `analysis.nyquist`
block controls stability analysis and its two exports.

The [lead example](examples/nyquist_lead_design.json) specifies the
compensator $C(s)=(s+1)/(s+5)$.

```json
{
  "system": {
    "name": "Nyquist lead design",
    "numerator": [10.0],
    "denominator": [1.0, 6.0, 11.0, 6.0]
  },
  "analysis": {
    "nyquist_design": {
      "enabled": true,
      "compensation_type": "lead",
      "min_frequency": 0,
      "max_frequency": 100,
      "num_samples": 10000,
      "frequency_spacing": "linear",
      "output_file": "output/nyquist_lead_design.csv",
      "compensators": [
        {"name": "Lead", "gain": 1, "zero": 1, "pole": 5}
      ]
    }
  }
}
```

### Shared settings

The optional Boolean `enabled` defaults to `true` when the block is present.
Omit the block or use `{"enabled": false}` to skip it. An enabled block
requires every field below. All numerical parameters must be finite.

| Field | Requirements |
| --- | --- |
| `compensation_type` | One of `gain_factor`, `lead`, `lag`, or `lead_lag`. |
| `frequency_spacing` | Either `linear` or `logarithmic`. |
| `min_frequency` | Lower bound in rad/s. Must be nonnegative for linear sweeps and strictly positive for logarithmic sweeps. |
| `max_frequency` | Upper bound in rad/s, strictly greater than `min_frequency`. |
| `num_samples` | Integer of at least 3 for gain-factor compensation or 2 for the other methods. |
| `output_file` | Nonblank string specifying the intended CSV path. |
| `compensators` | Nonempty array of objects. Each requires a nonblank string `name` and the parameters for the selected method. |

### Compensation networks

The loader preserves array order. Gains, zeros, and poles must be positive.
For a stage $K(s+z)/(s+p)$, enter `gain` as $K$, `zero` as $z$, and `pole`
as $p$. The corresponding roots are at $-z$ and $-p$.

| Method and example | Required parameters per network |
| --- | --- |
| [Gain-factor](examples/nyquist_gain_factor_design.json) | A fixed `gain` or the five bisection parameters below. |
| [Lead](examples/nyquist_lead_design.json) | `gain`, `zero`, `pole`, with `pole > zero`. |
| [Lag](examples/nyquist_lag_design.json) | `gain`, `zero`, `pole`, with `zero > pole`. |
| [Lead-lag](examples/nyquist_lead_lag_design.json) | One overall `gain`, with `lead_pole > lead_zero` and `lag_zero > lag_pole`. |

The gain-factor example includes a fixed gain and a target resonant peak
as separate networks. For a search, omit `gain` and specify a positive
`desired_peak`, bounds satisfying `0 < min_gain < max_gain`, a positive
`tolerance`, and an integer `max_iterations` of at least 1. Validation checks
the parameter ranges. Whether the bounds bracket the desired peak depends
on the plant and requires evaluating its response.

To generate the lead design CSV from the repository root, run

```sh
make -C cpp
mkdir -p output
./cpp/simulation configs/examples/nyquist_lead_design.json
```

## Running and plotting the examples

Build and run from the repository root so that the example's relative output
path points into the repository's `output/` directory.

```sh
make -C cpp
mkdir -p output
./cpp/simulation configs/examples/basic_transfer_function.json
./cpp/simulation configs/examples/frequency_response.json
python3 python/plotting/plot_polar_response.py
./cpp/simulation configs/examples/nyquist_analysis.json
python3 python/plotting/plot_nyquist_analysis.py
```

Relative output paths resolve from the executable's working directory.
The parent directory must exist. Export overwrites an existing CSV at the
same path. With `make -C cpp run`, the working directory is `cpp/`, so the
default paths resolve under `cpp/output/`.

The Nyquist script reads the contour and metrics CSVs from the same run.
For custom paths, pass `output_file` as `--contour-csv` and `metrics_file`
as `--metrics-csv`. See the [Python plotting guide](../python/README.md)
for environment setup and PNG output options.

The [polar plotting script](../python/plotting/plot_polar_response.py) requires
Matplotlib. It reads `output/frequency_response.csv` and saves
`output/polar_response.png`. If you choose a custom CSV path, copy the CSV
to the script's input path before plotting.

Each point represents $G(j\omega)$ in the complex plane. Its distance from
the origin gives the magnitude and its angle from the positive real axis
gives the phase. For the first-order example,

$$
|G(j\omega)| = \frac{1}{\sqrt{1+\omega^2}}, \qquad
\arg G(j\omega) = -\arctan(\omega).
$$

## C++ integration

`ConfigLoader::LoadSimulationConfig()` validates the JSON and returns a
`SimulationConfig` with a transfer function, a physical simulation, or both, and optional
`FrequencyResponseConfig`, `NyquistConfig`, `NyquistDesignConfig`,
`FeedbackSystemConfig`, `SensitivityConfig`, and `PerformanceConfig` settings.
The driver constructs the plant when `system` is present, runs the physical
model when `simulation` is present, and evaluates the enabled analyses.

The loader uses the header-only `nlohmann/json` library. The Makefile locates
the headers through Homebrew's `nlohmann-json` formula. See the
[C++ compilation instructions](../cpp/README.md#compilation-and-execution).
