"""Plot physical simulation CSVs from the C++ CLI working directory."""

import argparse
import csv
import json
import math
from pathlib import Path

import matplotlib
import matplotlib.pyplot as plt


SCHEMAS = {
    "first_order_decay": ("time", "x"),
    "harmonic_oscillator": ("time", "x", "v"),
    "damped_oscillator": ("time", "x", "v"),
    "forced_oscillator": ("time", "x", "v"),
    "rlc_circuit": ("time", "q", "i"),
}
STATE_NAMES = {"x": "Position", "v": "Velocity", "q": "Charge", "i": "Current"}
SIGNALS = {
    "constant": "Constant",
    "step": "Step",
    "ramp": "Ramp",
    "sine": "Sinusoidal",
    "impulse": "Rectangular pulse",
}
STYLES = {
    "euler": ("Euler", "#2171a5", "-"),
    "rk4": ("RK4", "#ce5818", "--"),
}


def required_string(data, key):
    value = data.get(key) if isinstance(data, dict) else None
    if not isinstance(value, str) or not value.strip():
        raise ValueError(f"Expected a nonempty string for {key}")
    return value


def load_config(path):
    with path.open(encoding="utf-8") as source:
        document = json.load(source)
    simulation = (document.get("simulation")
                  if isinstance(document, dict) else None)
    if not isinstance(simulation, dict):
        raise ValueError("Expected a top-level simulation object")
    name = required_string(simulation, "name")
    model = required_string(simulation, "model_type")
    if model not in SCHEMAS:
        raise ValueError(f"Unsupported model_type: {model}")
    signal = None
    if model in ("forced_oscillator", "rlc_circuit"):
        signal = required_string(simulation.get("input_signal"), "type")
        if signal not in SIGNALS:
            raise ValueError(f"Unsupported input_signal type: {signal}")

    methods = simulation.get("integration_methods")
    if not isinstance(methods, list) or not methods:
        raise ValueError("Expected a nonempty integration_methods array")
    paths = {}
    for entry in methods:
        method = required_string(entry, "method")
        if method not in STYLES or method in paths:
            raise ValueError(f"Unsupported or repeated method: {method}")
        path = Path(required_string(entry, "output_file"))
        if any(path.samefile(other) for other in paths.values()):
            raise ValueError("Integration methods must use distinct CSV files")
        paths[method] = path
    return name, model, signal, paths


def load_samples(path, schema):
    columns = {key: [] for key in schema}
    with path.open(encoding="utf-8-sig", newline="") as source:
        reader = csv.reader(source, strict=True)
        try:
            if next(reader, None) != list(schema):
                raise ValueError(f"expected CSV header {','.join(schema)}")
            for row in reader:
                if len(row) != len(schema):
                    raise ValueError(f"expected {len(schema)} columns")
                values = [float(field) for field in row]
                if not all(map(math.isfinite, values)):
                    raise ValueError("nonfinite sample")
                if columns["time"] and values[0] <= columns["time"][-1]:
                    raise ValueError("time must increase strictly")
                for key, value in zip(schema, values):
                    columns[key].append(value)
        except (ValueError, csv.Error) as error:
            message = f"{path}, line {reader.line_num}: {error}"
            raise ValueError(message) from error
    if len(columns["time"]) < 2:
        raise ValueError(f"{path}: expected at least two samples")
    return columns


def plot_simulation(name, model, signal, samples):
    """Use the exported states directly for both trajectories and portraits."""
    states = SCHEMAS[model][1:]
    labels = {key: STATE_NAMES[key] for key in states}
    if model == "first_order_decay":
        labels["x"] = "State"

    def draw(ax, horizontal, vertical):
        for method, (label, color, style) in STYLES.items():
            if method not in samples:
                continue
            data = samples[method]
            x, y = data[horizontal], data[vertical]
            # A stationary phase trajectory otherwise has no visible length.
            point = (horizontal != "time" and min(x) == max(x)
                     and min(y) == max(y))
            ax.plot(x, y, label=label, color=color, linewidth=1.7,
                    linestyle=style if len(samples) > 1 else "-",
                    marker="o" if point else None, markevery=[0])
        ax.grid(True, alpha=0.25)
        ax.margins(x=0.015 if horizontal == "time" else 0.07, y=0.09)
        ax.spines[["right", "top"]].set_visible(False)

    def finish(fig, ax, title):
        if signal:
            title += f"  ·  {SIGNALS[signal]} input"
        fig.suptitle(name, fontsize=15, weight="semibold", parse_math=False)
        ax.set_title(title, loc="left", fontsize=11, color="#435468", pad=12)
        ax.legend(loc="lower right", bbox_to_anchor=(1, 1), ncol=len(samples),
                  frameon=False)

    history, axes = plt.subplots(len(states), 1, sharex=True, squeeze=False,
                                 figsize=(10, 4.8 if len(states) == 1 else 7),
                                 constrained_layout=True)
    for (ax,), key in zip(axes, states):
        draw(ax, "time", key)
        ax.set_ylabel(f"{labels[key]} ${key}(t)$")
    axes[-1, 0].set_xlabel("Time $t$")
    finish(history, axes[0, 0], "Time response")

    portrait = None
    if len(states) == 2:
        first, second = states
        portrait, ax = plt.subplots(figsize=(8, 7), constrained_layout=True)
        draw(ax, first, second)
        ax.set_xlabel(f"{labels[first]} ${first}$")
        ax.set_ylabel(f"{labels[second]} ${second}$")
        finish(portrait, ax, "Phase portrait")
    return history, portrait


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--config", type=Path, required=True,
                        help="Simulation JSON used to generate the CSVs")
    parser.add_argument("--time-output", type=Path,
                        help="Time PNG (default: output/<config>_time.png)")
    parser.add_argument("--phase-output", type=Path,
                        help="Phase PNG (default: output/<config>_phase.png)")
    parser.add_argument("--no-show", action="store_true",
                        help="Save PNGs without opening windows")
    args = parser.parse_args()
    if args.no_show:
        matplotlib.use("Agg")

    figures = ()
    try:
        name, model, signal, paths = load_config(args.config)
        schema = SCHEMAS[model]
        samples = {key: load_samples(path, schema)
                   for key, path in paths.items()}
        if (len(samples) == 2 and
                samples["euler"]["time"] != samples["rk4"]["time"]):
            raise ValueError("Euler and RK4 CSV time grids differ")

        stem = args.config.stem
        outputs = [args.time_output or Path(f"output/{stem}_time.png")]
        if len(schema) == 3:
            outputs.append(args.phase_output or
                           Path(f"output/{stem}_phase.png"))
        elif args.phase_output:
            raise ValueError("First-order decay has no phase portrait")

        reserved = [args.config, *paths.values()]
        for path in outputs:
            if path.suffix.lower() != ".png":
                raise ValueError(f"Expected a PNG output path: {path}")
            if any(path.resolve() == other.resolve() or
                   (path.exists() and other.exists() and path.samefile(other))
                   for other in reserved):
                raise ValueError(f"Conflicting output path: {path}")
            reserved.append(path)

        figures = plot_simulation(name, model, signal, samples)
        for fig, path in zip(figures, outputs):
            path.parent.mkdir(parents=True, exist_ok=True)
            fig.savefig(path, dpi=300, format="png")
            print(f"Saved {path}")
        if not args.no_show:
            plt.show()
    except (OSError, ValueError) as error:
        parser.exit(1, f"{parser.prog}: {error}\n")
    finally:
        for fig in figures:
            if fig is not None:
                plt.close(fig)


if __name__ == "__main__":
    main()
