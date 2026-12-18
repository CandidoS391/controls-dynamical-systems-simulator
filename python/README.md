# Python visualization

The scripts in [plotting/](plotting/) read CSV datasets from the C++ engine,
save PNG figures, and display them with Matplotlib. Run the commands below
from the **repository root** so relative paths resolve to `output/`.

## Set up Python

Use Python 3 with Matplotlib. The lag compensation script also imports NumPy.
On macOS or Linux, create an isolated environment and install both packages.

```sh
python3 -m venv ~/.venvs/computational-systems
source ~/.venvs/computational-systems/bin/activate
python3 -m pip install matplotlib numpy
```

In a new terminal, repeat the `source` command to activate the environment.
For a terminal without a graphical display, set `export MPLBACKEND=Agg` before
running the scripts. Matplotlib saves the PNGs and may warn that it cannot
open an interactive window.

## Generate and plot Nyquist data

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

## Other plotting scripts

These scripts use separate datasets from the corresponding C++ simulation
or design routines. The two JSON analyses above generate only their own
CSVs. Check that the required files exist before running another script.

For a pole-zero map, supply a CSV with columns `type,real,imaginary`.
The script saves a PNG beside the CSV with the same base name.

```sh
python3 python/plotting/plot_s_plane.py output/simple_pole_zero_data.csv
```

Run compensation plots directly, for example

```sh
python3 python/plotting/nyquist_lag_lead_design_plot.py
```

| Script in `python/plotting/` | Input in `output/` | Figure in `output/` |
| --- | --- | --- |
| `nyquist_lead_design_plot.py` | `nyquist_lead_design.csv` | `nyquist_lead_design.png` |
| `nyquist_lag_design_plot.py` | `nyquist_lag_design.csv` | `nyquist_lag_design.png` |
| `nyquist_lag_lead_design_plot.py` | `nyquist_lag_lead_design.csv` | `nyquist_lag_lead_design.png` |

Time-domain scripts compare Euler and fourth-order Runge–Kutta results.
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
