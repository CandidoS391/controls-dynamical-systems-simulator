# Python visualization

The scripts in [plotting/](plotting/) read CSV datasets from the C++ engine,
save PNG figures, and display them with Matplotlib. Run the commands below
from the **repository root** so relative paths resolve to `output/`.

## Set up Python

Use Python 3.10 or later with Matplotlib. On macOS or Linux, create an isolated
environment and install Matplotlib.

```sh
python3 -m venv ~/.venvs/computational-systems
source ~/.venvs/computational-systems/bin/activate
python3 -m pip install matplotlib
```

In a new terminal, repeat the `source` command to activate the environment.
For a terminal without a graphical display, set `export MPLBACKEND=Agg` before
running the scripts. Matplotlib saves the PNGs and may warn that it cannot
open an interactive window.

## Generate and plot Nyquist stability data

Git ignores `output/*.csv`, so a fresh checkout needs numerical data first.
If the CSVs already exist, run just the plotting command. Otherwise, follow
the [C++ build requirements](../cpp/README.md#compilation-and-execution)
and run the complete example.

```sh
make -C cpp
mkdir -p output
./cpp/simulation configs/examples/nyquist_analysis.json
python3 python/plotting/plot_nyquist_analysis.py
```

The [Nyquist script](plotting/plot_nyquist_analysis.py) reads two CSVs from
the same simulation. The labeled view shows contour direction, frequency
labels, the critical point, and available stability margins. The overview
shows the full M-circle and N-circle geometry. Close the figure windows
to return to the terminal.

| Command-line option | Default path | Purpose |
| --- | --- | --- |
| `--contour-csv` | `output/nyquist_data.csv` | Original and mapped contour coordinates |
| `--metrics-csv` | `output/nyquist_metrics.csv` | Crossover points and margins |
| `--labeled-output` | `output/nyquist_plot_with_labels.png` | Annotated contour |
| `--unlabeled-output` | `output/nyquist_plot_without_labels.png` | Full contour and circle grid |

All four options are independent. To keep the default figures and save a
second pair under different names, run

```sh
python3 python/plotting/plot_nyquist_analysis.py \
  --contour-csv output/nyquist_data.csv \
  --metrics-csv output/nyquist_metrics.csv \
  --labeled-output output/labeled.png \
  --unlabeled-output output/overview.png
```

Create any custom destination directories first. Saving to an existing path
replaces the figure. Use `--help` to list the options.

When the metrics CSV contains `NaN`, the script skips the unavailable
geometry and labels. A phase crossover determines the gain margin, while a
gain crossover determines the phase margin. Either can appear on its own.
The script skips circle families with no usable range of values.

## Plot a frequency response

With the executable built, generate the first-order example and plot its
complex response as frequency increases.

```sh
./cpp/simulation configs/examples/frequency_response.json
python3 python/plotting/plot_polar_response.py
```

The [polar script](plotting/plot_polar_response.py) reads
`output/frequency_response.csv` and writes `output/polar_response.png`.
Keep this input path when configuring the sweep. The basic transfer function
example prints a console summary only. See the [configuration guide](../configs/README.md)
for parameters and instructions for running both analyses together.

## Plot Nyquist compensation designs

Each enabled `analysis.nyquist_design` configuration generates one CSV.
The shared plotter groups the rows by `network_index` and uses the configured
names in the legend. Duplicate names are labeled with their network indices.
The lead, lag, and lead-lag scripts also accept their older wide-format CSVs.

| Method | JSON example in `configs/examples/` | Script in `python/plotting/` | Default CSV and PNG stem in `output/` |
| --- | --- | --- | --- |
| Gain-factor | `nyquist_gain_factor_design.json` | `nyquist_gain_factor_design_plot.py` | `nyquist_gain_factor_design` |
| Lead | `nyquist_lead_design.json` | `nyquist_lead_design_plot.py` | `nyquist_lead_design` |
| Lag | `nyquist_lag_design.json` | `nyquist_lag_design_plot.py` | `nyquist_lag_design` |
| Lead-lag | `nyquist_lead_lag_design.json` | `nyquist_lag_lead_design_plot.py` | `nyquist_lag_lead_design` |

With the engine built, generate the lead CSV and save a figure without opening
a window. From the repository root, run

```sh
mkdir -p output
./cpp/simulation configs/examples/nyquist_lead_design.json
python3 python/plotting/nyquist_lead_design_plot.py \
  --config configs/examples/nyquist_lead_design.json --no-show
```

The optional lead-only `--config` takes the matching JSON. The script uses the
configured zero $z$ and pole $p$ to choose landmarks, including the sample
nearest the maximum phase-lead frequency $\sqrt{zp}$ when it is covered by the
sweep. Without the JSON, the landmark labels show sample frequencies.

All four scripts accept `--input` for the CSV, `--output` for the 300 DPI PNG,
and `--no-show` to skip the plot window. Set `--input` to the CSV path specified
by the configuration's `output_file` when using a custom export path. For
example, to preserve the default lag figure, run

```sh
./cpp/simulation configs/examples/nyquist_lag_design.json
python3 python/plotting/nyquist_lag_design_plot.py \
  --input output/nyquist_lag_design.csv \
  --output output/lag_comparison.png --no-show
```

The lag figure pairs the full contour with a zoom of the critical point and
phase-margin geometry. The gain-factor plot distinguishes a unity-gain locus
that coincides with the original response. The lead plot also draws the mirrored
branch. Phase-margin annotations use unit-magnitude crossings bracketed by the
samples. They are estimates from the exported sweep. Use Nyquist stability
analysis for a closed-loop stability classification.

## Plot physical simulations

Use [`plot_physical_simulation.py`](plotting/plot_physical_simulation.py)
with the same JSON file and working directory as the C++ run. The plotter
reads the simulation name, model, signal type where applicable, and each
method's `output_file`. Rerun C++ after changing parameters so the CSVs
match the configuration.

```sh
make -C cpp
mkdir -p output
./cpp/simulation configs/examples/forced_oscillator_sine.json
python3 python/plotting/plot_physical_simulation.py \
  --config configs/examples/forced_oscillator_sine.json --no-show
```

The example produces a [time history](../output/forced_oscillator_sine_time.png)
and a [phase portrait](../output/forced_oscillator_sine_phase.png). Each
state has a separate panel on a shared time axis. If both methods are
configured, each panel overlays Euler (solid blue) and RK4 (dashed orange).
A single configured method appears as a solid line.

| Option | Behavior |
| --- | --- |
| `--config PATH` | Required JSON file with a top-level `simulation` object. |
| `--time-output PATH` | Time-domain PNG. Defaults to `output/<stem>_time.png`. |
| `--phase-output PATH` | Phase portrait PNG for two-state models. Defaults to `output/<stem>_phase.png`. Omit for scalar decay. |
| `--no-show` | Save figures without opening interactive windows. |

`<stem>` is the JSON filename without its extension. The script creates
missing PNG directories and saves at 300 DPI. Choose distinct `.png` paths
to keep separate runs. For example, to override both defaults for a circuit,
run

```sh
./cpp/simulation configs/examples/rlc_circuit_step.json
python3 python/plotting/plot_physical_simulation.py \
  --config configs/examples/rlc_circuit_step.json \
  --time-output output/rlc_states.png \
  --phase-output output/rlc_current_vs_charge.png --no-show
```

| Model | Required header | Time panels | Phase portrait |
| --- | --- | --- | --- |
| First-order decay | `time,x` | Scalar state | None |
| Harmonic, damped or forced oscillator | `time,x,v` | Position and velocity | Velocity versus position |
| Series RLC | `time,q,i` | Charge and current | Current versus charge |

Each CSV needs at least two rows of finite samples and strictly increasing
times. For an overlay the two files must have identical time grids. The
[input signal](../configs/README.md#input-signals) identifies the excitation
in the title. All state values come directly from the exported data.

## Plot time-domain performance

From the repository root, build the engine and run the inline example to
export its response samples and performance measurements.

```sh
make -C cpp
mkdir -p output
./cpp/simulation configs/examples/time_domain_performance.json
python3 python/plotting/plot_performance_analysis.py --no-show
```

The plot overlays the final-sample estimate, sampled thresholds and events,
and settling band. The figure summarizes the available measurements and
labels unavailable ones. All geometry uses measurements exported by C++.
The final sample estimates steady state for the supplied record. Even a
periodic, divergent or incomplete record can finish inside the displayed
band. A plotted settling time gives no guarantee beyond the last sample.

The defaults are `output/performance_response.csv`, `output/performance_metrics.csv`,
and `output/performance_analysis.png`. Use `--response-csv`, `--metrics-csv`,
and `--output` to change them. Both CSVs must come from the same run.
Create any custom destination directories first.

The same plotter accepts exports from inline, CSV and
[simulation-based performance analysis](../configs/README.md#time-domain-performance).
For example, the following run measures the RK4 position from a step input.
Pass the performance block's `response_output_file` and `metrics_output_file`
to the plotter. The raw integrator files serve the physical plotter above.

```sh
./cpp/simulation configs/examples/forced_oscillator_step_performance.json
python3 python/plotting/plot_performance_analysis.py \
  --response-csv output/forced_oscillator_step_response.csv \
  --metrics-csv output/forced_oscillator_step_metrics.csv \
  --output output/forced_oscillator_step_performance.png --no-show
```

For the [RLC charge example](../configs/examples/rlc_circuit_step_performance.json),
replace `forced_oscillator_step` with `rlc_circuit_step` in all four paths.

## Other plotting scripts

These scripts use CSVs from their corresponding C++ simulation or export
routines. For a pole-zero map, supply a CSV with columns `type,real,imaginary`.
The script saves a PNG beside the CSV with the same base name.

```sh
python3 python/plotting/plot_s_plane.py output/simple_pole_zero_data.csv
```

The original model-specific scripts below compare Euler and fourth-order Runge–Kutta results.
Each requires two files in `output/`, named `<prefix>_euler.csv` and
`<prefix>_rk4.csv`. Each saves a time history and a phase portrait.

| Script in `python/plotting/` | CSV prefix |
| --- | --- |
| `plot_harmonic_oscillator.py` | `harmonic_oscillator` |
| `plot_damped_oscillator.py` | `damped_oscillator` |
| `plot_forced_oscillator.py` | `forced_oscillator` |
| `plot_constant_response.py` | `constant_response` |
| `plot_step_response.py` | `step_response` |
| `plot_ramp_response.py` | `ramp_response` |
| `plot_impulse_response.py` | `pulse_response` |
| `plot_rlc_step_response.py` | `rlc_step_response` |

For example, with both harmonic oscillator CSVs present, run

```sh
python3 python/plotting/plot_harmonic_oscillator.py
```
