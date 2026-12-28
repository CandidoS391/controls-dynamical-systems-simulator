# Computational Outputs

This directory connects the toolkit's C++ computations with its Python
visualizations. CSV files hold numerical results for plotting and further
analysis. PNG files present those results as time histories, phase portraits,
pole-zero maps, and frequency-domain figures.

See the [root README](../README.md) for mathematical background and the
[C++ README](../cpp/README.md) for computational architecture and build details.

## Formats and existing output categories

- **CSV:** Plain-text, comma-separated datasets with a header row. Complex
  quantities are split into real and imaginary columns. Time-domain files use
  `time,x,v` for oscillators, `time,q,i` for the RLC circuit, and `time,x` for
  scalar decay. Frequency columns denote angular frequency in rad/s. The general
  frequency-response file stores phase in radians; Nyquist metrics store phase
  margin in degrees and gain margin as a linear ratio.
- **PNG** figures show the exported data. Physical simulation figures can
  display one integration method or compare Euler and RK4 on the same axes.

The table lists representative dataset filenames and checked-in figures. Names
containing `{euler,rk4}` denote two datasets. Plotting scripts are located in
[`python/plotting/`](../python/plotting/), and the listed C++ routines are defined in [`cpp/src/main.cc`](../cpp/src/main.cc).

| Application | Datasets and contents | Checked-in figures | Generating / plotting components |
| --- | --- | --- | --- |
| Scalar decay | `decay_{euler,rk4}.csv` with time and scalar state | Generate `first_order_decay_time.png` locally | `ExportSimulation()` and `plot_physical_simulation.py` |
| Configured sinusoidal forcing | `forced_oscillator_{euler,rk4}.csv` | [Time history](forced_oscillator_sine_time.png), [phase portrait](forced_oscillator_sine_phase.png) | `ExportSimulation()` and `plot_physical_simulation.py` |
| Time-domain performance | `performance_response.csv`, `performance_metrics.csv` | [Inline example](performance_analysis.png) | `AnalyzeTimeDomainPerformance()` and `plot_performance_analysis.py` |
| Harmonic oscillator | `harmonic_oscillator_{euler,rk4}.csv`: position and velocity samples | `position_vs_time.png`, `phase_portrait.png` | `SimulateHarmonicOscillatorEuler/RK4()`; `plot_harmonic_oscillator.py` |
| Damped oscillator | `damped_oscillator_{euler,rk4}.csv` | `damped_position_vs_time.png`, `damped_phase_portrait.png` | `SimulateDampedOscillatorEuler/RK4()`; `plot_damped_oscillator.py` |
| Sinusoidally forced oscillator | `forced_oscillator_{euler,rk4}.csv` | `forced_position_vs_time.png`, `forced_phase_portrait.png` | `SimulateForcedOscillatorEuler/RK4()`; `plot_forced_oscillator.py` |
| Step, constant, and ramp inputs | `step_response_{euler,rk4}.csv`, `constant_response_{euler,rk4}.csv`, `ramp_response_{euler,rk4}.csv` | Each input has `<input>_position_vs_time.png` and `<input>_phase_portrait.png` | `SimulateStep/Constant/RampResponseEuler/RK4()`; `plot_step_response.py`, `plot_constant_response.py`, `plot_ramp_response.py` |
| Finite pulse input | `pulse_response_{euler,rk4}.csv` | `pulse_position_vs_time.png`, `pulse_phase_portrait.png` | `SimulatePulseResponseEuler/RK4()`; `plot_impulse_response.py` (plots a finite pulse response) |
| Series RLC circuit | `rlc_step_response_{euler,rk4}.csv`: charge and current samples | `rlc_charge_vs_time.png`, `rlc_phase_portrait.png` | `SimulateRLCStepResponseEuler/RK4()`; `plot_rlc_step_response.py` |
| Transfer-function poles and zeros | `simple_pole_zero_data.csv`, `complex_pole_zero_data.csv`: point type and complex coordinates | Matching `simple_pole_zero_data.png`, `complex_pole_zero_data.png` | `ExportPoleZeroData()`; `plot_s_plane.py` |
| Frequency response | `frequency_response.csv`: frequency, complex response, magnitude, and phase | `polar_response.png` | `ExportFrequencyResponseData()`; `plot_polar_response.py` |
| Nyquist analysis | `nyquist_data.csv`: original contour and mapped coordinates; `nyquist_metrics.csv`: crossovers and margins | `nyquist_plot_with_labels.png`, `nyquist_plot_without_labels.png` | `ExportNyquistData()`; `plot_nyquist_analysis.py` |
| Gain-factor compensation | `nyquist_gain_factor_design.csv` | [Gain-factor figure](nyquist_gain_factor_design.png) | `ExportNyquistDesign()`; `nyquist_gain_factor_design_plot.py` |
| Lead compensation | `nyquist_lead_design.csv` | [Lead figure](nyquist_lead_design.png) | `ExportNyquistDesign()`; `nyquist_lead_design_plot.py` |
| Lag compensation | `nyquist_lag_design.csv` | [Lag figure](nyquist_lag_design.png) | `ExportNyquistDesign()`; `nyquist_lag_design_plot.py` |
| Lead-lag compensation | `nyquist_lag_lead_design.csv` | [Lead-lag figure](nyquist_lag_lead_design.png) | `ExportNyquistDesign()`; `nyquist_lag_lead_design_plot.py` |

Each configuration-driven design CSV contains one row per network and frequency
sample, with these columns in order.

```text
network_index,network_name,gain,frequency,original_real,original_imaginary,compensated_real,compensated_imaginary
```

The one-based network index identifies each response even when networks share a
name. The original plant response is repeated for each network on the configured
linear or logarithmic sweep. Frequency is in rad/s, and gain is a linear factor.

## Physical simulation outputs

Each entry in `simulation.integration_methods` writes one CSV to its
`output_file`. The header fixes the order of the state components. Rows
include the initial state and the exact configured end time. The last
interval may be shorter than `time_step`. C++ writes doubles with enough
digits for round-trip conversion.

| Header | Meaning |
| --- | --- |
| `time,x` | Time and scalar value for first-order decay |
| `time,x,v` | Time, position and velocity for all three oscillators |
| `time,q,i` | Time, capacitor charge and series current for the RLC circuit |

For a combined run, `analysis.performance` selects one method and state in
memory. The optional exports are separate from the full state histories.
The [forced oscillator example](../configs/examples/forced_oscillator_step_performance.json)
uses the following files under `output/`.

| Filename | Contents |
| --- | --- |
| `forced_oscillator_step_euler.csv`, `forced_oscillator_step_rk4.csv` | Full state histories for the two integrators |
| `forced_oscillator_step_response.csv` | `time,response` with the selected RK4 position in its original units |
| `forced_oscillator_step_metrics.csv` | One row containing the final-sample estimate, overshoot, percentage overshoot, delay, rise and settling times, tolerance percentage, thresholds, event coordinates and band limits |

The [RLC example](../configs/examples/rlc_circuit_step_performance.json)
uses the prefix `rlc_circuit_step` and selects Euler charge. Unavailable
measurements or event coordinates appear as `NaN`. The `steady_state_value`
column stores the last sample, even for a response that is still changing.

## Data generation

From the repository root, pass a JSON filepath to `./cpp/simulation`. The
engine runs the configured physical simulation and enabled analyses, including
performance, frequency response, Nyquist stability and Nyquist design.
It writes each CSV to its configured path. Relative
paths resolve from the working directory. Create the destination directories
before running the engine. The basic transfer function example prints a console
summary. See the [configuration examples](../configs/examples/) for the
available analyses.

The physical simulation examples reproduce the CSV layouts used by the
original standalone routines in the table. The model-specific comparison
scripts require both methods. For pole-zero CSVs, invoke the standalone
`ExportPoleZeroData()` routine in a local driver and check its output paths.

## Visualization and regeneration

From the repository root, regenerate both state histories and the selected
performance record for the RLC example. The first plotter reads the full
histories. The second reads only the selected response and its metrics.

```sh
make -C cpp
mkdir -p output
./cpp/simulation configs/examples/rlc_circuit_step_performance.json
python3 python/plotting/plot_physical_simulation.py \
  --config configs/examples/rlc_circuit_step_performance.json --no-show
python3 python/plotting/plot_performance_analysis.py \
  --response-csv output/rlc_circuit_step_response.csv \
  --metrics-csv output/rlc_circuit_step_metrics.csv \
  --output output/rlc_circuit_step_performance.png --no-show
```

This produces `rlc_circuit_step_performance_time.png`,
`rlc_circuit_step_performance_phase.png` and `rlc_circuit_step_performance.png`.
See the [physical plotting options](../python/README.md#plot-physical-simulations)
to choose different destinations.

To regenerate the lead-lag example CSV and figure, run

```sh
make -C cpp
mkdir -p output
./cpp/simulation configs/examples/nyquist_lead_lag_design.json
python3 python/plotting/nyquist_lag_lead_design_plot.py --no-show
```

The design plotters save 300 DPI PNGs. The lag figure includes a zoom of the
critical point, unit circle, and phase-margin geometry. The separate Nyquist
stability plotter requires both its contour and metrics CSVs. The
[Python guide](../python/README.md#plot-nyquist-compensation-designs) lists the
commands, default filenames, and options for custom CSV and PNG paths.

Exporters and plotters overwrite their destination files when rerun. To reproduce
a figure, retain the source revision, JSON configuration or driver parameters,
and compiler and Python package versions. An existing PNG may have been
generated from a different revision or configuration than a local CSV.

## Version control

The existing [`.gitignore`](../.gitignore) contains:

```gitignore
output/*.csv
!output/*.png
```

CSV datasets directly inside this directory are ignored and are not currently
tracked. PNG files are eligible for tracking. The PNG exception does not
automatically stage or commit newly generated
images. Users of a fresh clone must generate the ignored CSVs before rerunning
plots that depend on them.

`output/README.md` is not ignored and can be tracked without changing the Git
configuration. The ignore rules do not remove files that are already tracked.
