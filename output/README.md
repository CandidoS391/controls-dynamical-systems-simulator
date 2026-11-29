# Computational Outputs

This directory connects the toolkit's C++ computations with its Python
visualizations. CSV files hold numerical results for plotting and further
analysis; PNG files present those results as time histories, phase portraits,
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
- **PNG:** Saved Matplotlib figures for inspection and sharing. Most time-domain
  figures compare Euler and RK4 results from two CSV files. A PNG is a rendered
  view, not a replacement for its underlying numerical data.

The following files are present in the inspected workspace. Names containing
`{euler,rk4}` denote two existing files. Plotting scripts are located in
[`python/plotting/`](../python/plotting/), and the listed C++ driver routines are
defined in [`cpp/src/main.cc`](../cpp/src/main.cc).

| Application | Existing datasets and contents | Existing figures | Generating / plotting components |
| --- | --- | --- | --- |
| Scalar decay | `decay_{euler,rk4}.csv`: time and scalar state | No dedicated decay figure found (To be finished) | `SimulateFirstOrderDecayEuler/RK4()`; no dedicated decay plotting script found (to be finished) |
| Harmonic oscillator | `harmonic_oscillator_{euler,rk4}.csv`: position and velocity samples | `position_vs_time.png`, `phase_portrait.png` | `SimulateHarmonicOscillatorEuler/RK4()`; `plot_harmonic_oscillator.py` |
| Damped oscillator | `damped_oscillator_{euler,rk4}.csv` | `damped_position_vs_time.png`, `damped_phase_portrait.png` | `SimulateDampedOscillatorEuler/RK4()`; `plot_damped_oscillator.py` |
| Sinusoidally forced oscillator | `forced_oscillator_{euler,rk4}.csv` | `forced_position_vs_time.png`, `forced_phase_portrait.png` | `SimulateForcedOscillatorEuler/RK4()`; `plot_forced_oscillator.py` |
| Step, constant, and ramp inputs | `step_response_{euler,rk4}.csv`, `constant_response_{euler,rk4}.csv`, `ramp_response_{euler,rk4}.csv` | Each input has `<input>_position_vs_time.png` and `<input>_phase_portrait.png` | `SimulateStep/Constant/RampResponseEuler/RK4()`; `plot_step_response.py`, `plot_constant_response.py`, `plot_ramp_response.py` |
| Finite pulse input | `pulse_response_{euler,rk4}.csv` | `pulse_position_vs_time.png`, `pulse_phase_portrait.png` | `SimulatePulseResponseEuler/RK4()`; `plot_impulse_response.py` (plots a finite pulse response) |
| Series RLC circuit | `rlc_step_response_{euler,rk4}.csv`: charge and current samples | `rlc_charge_vs_time.png`, `rlc_phase_portrait.png` | `SimulateRLCStepResponseEuler/RK4()`; `plot_rlc_step_response.py` |
| Transfer-function poles and zeros | `simple_pole_zero_data.csv`, `complex_pole_zero_data.csv`: point type and complex coordinates | Matching `simple_pole_zero_data.png`, `complex_pole_zero_data.png` | `ExportPoleZeroData()`; `plot_s_plane.py` |
| Frequency response | `frequency_response.csv`: frequency, complex response, magnitude, and phase | `polar_response.png` | `ExportFrequencyResponseData()`; `plot_polar_response.py` |
| Nyquist analysis | `nyquist_data.csv`: original contour and mapped coordinates; `nyquist_metrics.csv`: crossovers and margins | `nyquist_plot_with_labels.png`, `nyquist_plot_without_labels.png` | `ExportNyquistData()`; `plot_nyquist_analysis.py` |
| Lead compensation | `nyquist_lead_design.csv`: original and one compensated response | `nyquist_lead_design.png` | `ExportLeadNyquistDesign()`; `nyquist_lead_design_plot.py` |
| Lag compensation | `nyquist_lag_design.csv`: original and three compensated responses | `nyquist_lag_design.png` | `ExportLagNyquistDesign()`; `nyquist_lag_design_plot.py` |
| Lead-Lag compensation | `nyquist_lag_lead_design.csv`: original and three compensated responses | `nyquist_lag_lead_design.png` | `ExportLagLeadNyquistDesign()`; `nyquist_lag_lead_design_plot.py` |

Presence does not establish that a saved figure was generated from the current
CSV or current source revision. The files do not embed a source revision or a
complete record of generation settings. CSV availability also differs between
this local workspace and a fresh clone because CSV files are ignored by Git.

## Data generation

C++ driver routines construct physical models or transfer functions, compute
trajectories or frequency-domain responses, and write headers and samples through
`std::ofstream`. Time-domain routines advance a state with Euler or RK4; control
exporters write pole/zero coordinates, sampled responses, or analysis metrics.
Parameters, initial conditions, step sizes, and frequency sweeps are specified
in the driver source. There is no runtime scenario selector or automatic
generate-all-outputs command.

The current `main()` invokes only `ExportLagLeadNyquistDesign()`. This produces
10,000 positive-frequency samples from 0.0001 to 100 rad/s for the plant
$10/(s^3+6s^2+11s+6)$ and three lead-lag compensators. The other routines in the
table are implemented but are not executed by the default program.

Exporters and plotting scripts overwrite their named output files when rerun.
C++ exporters expect the destination directory to exist and do not create it.
Most exporters use `../output/...` and should run from `cpp/`. The decay and
harmonic-oscillator exporters instead use `output/...`, which resolves to this
directory when the executable is launched from the repository root.

## Visualization and regeneration

Python scripts read the exported CSVs with Python's CSV utilities and use
Matplotlib to save figures and display them. Some scripts additionally use NumPy,
including the Lag design visualization. Run scripts from the repository root
so their `output/...` paths resolve correctly. Time-domain comparison scripts
require both Euler and RK4 datasets; the Nyquist analysis script requires both
the contour and metrics CSVs.

To regenerate the default Lead-Lag dataset and its figure, run the following
from the repository root with Make, a C++17 compiler, Python 3, and Matplotlib
available:

```sh
cd cpp
make
./simulation
cd ..
python3 python/plotting/nyquist_lag_lead_design_plot.py
```

The figure is saved as `output/nyquist_lag_lead_design.png` at 300 DPI. This
initial visualization plots only the exported positive-frequency responses,
direction arrows, unit circle, and critical point; it does not calculate margins
or classify stability. It differs from the broader Nyquist analysis figures.

Other existing figures can be regenerated directly when their CSV inputs are
available. For example, from the repository root:

```sh
python3 python/plotting/plot_rlc_step_response.py
python3 python/plotting/plot_s_plane.py output/simple_pole_zero_data.csv
python3 python/plotting/nyquist_lag_design_plot.py
```

To regenerate other datasets, select the corresponding existing driver routine
in `main()`, rebuild, and run from the appropriate working directory described
above. For decay and harmonic examples, build in `cpp/` and launch
`./cpp/simulation` from the repository root after selecting the routine. To
recreate comparison figures, generate both integration variants. These are
manual driver selections, not command-line options. No source changes or output
regeneration are performed by this documentation.

For reproducible comparisons, retain the source revision, model parameters,
sampling settings, compiler, and Python dependency versions alongside the results
in your experiment records. Regeneration uses current source settings and is
not guaranteed to reproduce historical PNGs exactly.

## Version control

The existing [`.gitignore`](../.gitignore) contains:

```gitignore
output/*.csv
!output/*.png
```

CSV datasets directly inside this directory are ignored and are not currently
tracked. PNG files are eligible for tracking, and the existing figures are
tracked. The PNG exception does not automatically stage or commit newly generated
images. Users of a fresh clone must generate the ignored CSVs before rerunning
plots that depend on them.

`output/README.md` is not ignored and can be tracked without changing the Git
configuration. The ignore rules do not remove files that are already tracked.
