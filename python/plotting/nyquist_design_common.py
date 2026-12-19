"""Load and plot sampled Nyquist compensation responses."""

import argparse
from bisect import bisect_left
from collections import Counter
import csv
import json
from dataclasses import dataclass
import math
import re

import matplotlib.pyplot as plt


@dataclass
class NetworkResponse:
    index: int
    name: str
    frequencies: list[float]
    original: list[complex]
    compensated: list[complex]


@dataclass(frozen=True)
class GainCrossover:
    frequency: float
    point: complex
    phase: float | None  # Radians, unwrapped over the exported sweep.


CSV_FIELDS = {
    "network_index", "network_name", "gain", "frequency", "original_real",
    "original_imaginary", "compensated_real", "compensated_imaginary",
}
ORIGINAL_FIELDS = {"frequency", "original_real", "original_imaginary"}


def _read_sample(row, real_field, imaginary_field):
    frequency = float(row["frequency"])
    original = complex(float(row["original_real"]),
                       float(row["original_imaginary"]))
    compensated = complex(float(row[real_field]), float(row[imaginary_field]))
    if frequency < 0 or not all(map(math.isfinite, (
            frequency, original.real, original.imag,
            compensated.real, compensated.imag))):
        raise ValueError("Expected finite responses and nonnegative frequencies.")
    return frequency, original, compensated


def _legacy_columns(fields):
    """Discover response pairs in CSVs produced by the former exporters."""
    columns = []
    for real_field in fields:
        match = re.fullmatch(r"(compensated|lag_\d+|lag_lead_\d+)_real",
                             real_field)
        if match:
            prefix = match.group(1)
            imaginary_field = prefix + "_imaginary"
            if imaginary_field not in fields:
                raise ValueError(f"Missing legacy CSV field {imaginary_field}.")
            if prefix == "compensated":
                name = "Lead Compensated"
            else:
                method, _, number = prefix.rpartition("_")
                name = ("Lag" if method == "lag" else "Lead-Lag") + " " + number
            columns.append((name, real_field, imaginary_field))
    return columns


def load_design_data(filename):
    """Group samples by network index and return them in frequency order."""
    groups = {}
    with open(filename, encoding="utf-8-sig", newline="") as csv_file:
        reader = csv.DictReader(csv_file, strict=True)
        fields = reader.fieldnames or []
        long_format = CSV_FIELDS.issubset(fields)
        legacy = []
        if not long_format:
            if "network_index" not in fields and ORIGINAL_FIELDS.issubset(fields):
                legacy = _legacy_columns(fields)
            if not legacy:
                raise ValueError("Expected Nyquist design CSV columns. Missing: "
                                 + ", ".join(sorted(CSV_FIELDS.difference(fields))))

        for row in reader:
            try:
                if long_format:
                    index = int(row["network_index"])
                    name = row["network_name"]
                    gain = float(row["gain"])
                    if (index < 1 or not name or not math.isfinite(gain)
                            or gain <= 0):
                        raise ValueError("Invalid network index, name, or gain.")
                    sample = _read_sample(
                        row, "compensated_real", "compensated_imaginary")
                    metadata, samples = groups.setdefault(index, ((name, gain), []))
                    if metadata != (name, gain):
                        raise ValueError(f"Inconsistent metadata for network {index}.")
                    samples.append(sample)
                else:
                    for index, (name, real, imaginary) in enumerate(legacy, 1):
                        _, samples = groups.setdefault(index, ((name, None), []))
                        samples.append(_read_sample(row, real, imaginary))
            except (TypeError, ValueError) as error:
                raise ValueError(f"CSV line {reader.line_num}: {error}") from error

    if not groups:
        raise ValueError("The Nyquist design CSV contains no samples.")

    networks = []
    for index, ((name, _), samples) in sorted(groups.items()):
        samples.sort(key=lambda sample: sample[0])
        frequencies, original, compensated = map(list, zip(*samples))
        if any(a == b for a, b in zip(frequencies, frequencies[1:])):
            raise ValueError(f"Repeated sample frequency for network {index}.")
        networks.append(NetworkResponse(
            index, name, frequencies, original, compensated))
    return networks


def find_nearest_frequency_index(frequencies, target_frequency):
    """Find the closest index in a nonempty, sorted frequency sweep."""
    index = bisect_left(frequencies, target_frequency)
    if index == 0 or index == len(frequencies):
        return min(index, len(frequencies) - 1)
    lower_distance = target_frequency - frequencies[index - 1]
    upper_distance = frequencies[index] - target_frequency
    if lower_distance <= upper_distance:
        return index - 1
    return index


def _contour_distances(response):
    distances = [0.0]
    for start, end in zip(response, response[1:]):
        distances.append(distances[-1] + abs(end - start))
    return distances


def add_contour_arrows(ax, response, color, fractions, *, reverse=False):
    """Place direction arrows along visible portions of the sampled curve."""
    distances = _contour_distances(response)
    total_distance = distances[-1]
    if total_distance == 0 or not math.isfinite(total_distance):
        return
    used_segments = set()
    for fraction in fractions:
        start = bisect_left(distances, total_distance * (fraction - 0.025))
        end = bisect_left(distances, total_distance * (fraction + 0.025))
        start = min(start, end - 1)
        if (start, end) in used_segments or response[start] == response[end]:
            continue
        used_segments.add((start, end))
        tail, head = response[start], response[end]
        if reverse:
            tail, head = head, tail
        ax.annotate("", (head.real, head.imag), (tail.real, tail.imag),
                    arrowprops={"arrowstyle": "->", "color": color,
                                "linewidth": 1.5, "shrinkA": 0, "shrinkB": 0})


def plot_unit_circle(ax):
    angles = [math.tau * i / 360 for i in range(361)]
    ax.plot([math.cos(angle) for angle in angles],
            [math.sin(angle) for angle in angles], color="gray",
            linestyle="--", linewidth=1.2, label="Unit Circle")


def _unwrap_phase(response):
    phases = []
    previous = None
    unwrapped = None
    phase_defined = True
    for point in response:
        if point == 0:
            phase_defined = False
        if not phase_defined:
            phases.append(None)
            continue
        phase = math.atan2(point.imag, point.real)
        if previous is None:
            unwrapped = -math.pi if phase == math.pi else phase
        else:
            unwrapped += math.remainder(phase - previous, math.tau)
        previous = phase
        phases.append(unwrapped)
    return phases


def find_gain_crossovers(frequencies, response):
    """Estimate all bracketed unit-magnitude crossings in the sweep."""
    magnitudes = [abs(point) - 1.0 for point in response]
    phases = _unwrap_phase(response)
    crossovers = []
    for i, left in enumerate(magnitudes[:-1]):
        right = magnitudes[i + 1]
        if not (math.isfinite(left) and math.isfinite(right)):
            continue
        if (left < 0 < right) or (right < 0 < left):
            fraction = -left / (right - left)
            frequency = frequencies[i] + fraction * (
                frequencies[i + 1] - frequencies[i])
            phase = None
            if phases[i] is not None and phases[i + 1] is not None:
                phase = phases[i] + fraction * (phases[i + 1] - phases[i])
                angle = phase
            else:
                # A zero endpoint leaves the crossover angle undetermined.
                if response[i] == 0 or response[i + 1] == 0:
                    continue
                start = math.atan2(response[i].imag, response[i].real)
                end = math.atan2(response[i + 1].imag, response[i + 1].real)
                angle = start + fraction * math.remainder(end - start, math.tau)
            point = complex(math.cos(angle), math.sin(angle))
            crossovers.append(GainCrossover(frequency, point, phase))
        elif left == 0 and i > 0:
            # An exact interior sample counts only if the two sides cross.
            before = magnitudes[i - 1]
            if math.isfinite(before) and (
                    (before < 0 < right) or (right < 0 < before)):
                crossovers.append(GainCrossover(
                    frequencies[i], response[i], phases[i]))
    return crossovers


def plot_phase_margin(ax, crossover, color, annotation_index=0, *, inline=True):
    """Draw the crossover and phase margin relative to the negative real axis."""
    point = crossover.point
    ax.scatter(point.real, point.imag, color=color, edgecolor="black", zorder=5)
    if crossover.phase is None:
        return
    margin = math.pi + crossover.phase
    # A radius and a short arc preserve the sign and direction of the margin.
    ax.plot([0, point.real], [0, point.imag], color=color, linewidth=1.0)
    radius = 0.35
    if abs(margin) <= math.tau:
        angles = [-math.pi + margin * i / 100 for i in range(101)]
        ax.plot([radius * math.cos(angle) for angle in angles],
                [radius * math.sin(angle) for angle in angles],
                color=color, linestyle="--", linewidth=1.2)
        label_angle = -math.pi + margin / 2
    else:
        # A circular arc cannot distinguish multiple revolutions.
        label_angle = crossover.phase
    anchor = (radius * math.cos(label_angle), radius * math.sin(label_angle))
    if not inline:
        return anchor
    x_offset = 14 * math.cos(label_angle)
    y_offset = math.copysign(12 + 24 * (annotation_index % 4),
                             math.sin(label_angle))
    ax.annotate(f"PM {math.degrees(margin):.1f}°\n{crossover.frequency:.3g} rad/s",
                anchor, xytext=(x_offset, y_offset),
                textcoords="offset points", ha="left" if x_offset > 0 else "right",
                va="bottom" if y_offset > 0 else "top", fontsize=8, color=color,
                arrowprops={"arrowstyle": "-", "color": color, "alpha": 0.55})


def _lead_landmark_indices(frequencies, parameters):
    if parameters is None:
        # Without pole/zero data, label only the plotted sample frequencies.
        last = len(frequencies) - 1
        for index in sorted({0, last // 2, last}):
            yield index, f"{frequencies[index]:.3g} rad/s"
        return

    zero, pole = parameters
    peak_frequency = math.sqrt(zero) * math.sqrt(pole)
    targets = (
        ("Max phase lead", peak_frequency, zero, pole),
        ("Low (below zero)", zero / 2, 0, zero),
        ("High (above pole)", pole * 2, pole, math.inf),
    )
    used = set()
    landmarks = []
    for name, target, lower, upper in targets:
        if name == "Max phase lead" and not frequencies[0] <= target <= frequencies[-1]:
            continue
        index = find_nearest_frequency_index(frequencies, target)
        sample = frequencies[index]
        if index in used or not lower < sample < upper:
            continue
        used.add(index)
        if abs(sample - target) <= 1e-12 * target or name != "Max phase lead":
            label = f"{name}: {sample:.3g} rad/s"
        else:
            label = (f"{name} at {target:.4g} rad/s"
                     f" (sample {sample:.3g})")
        landmarks.append((index, label))
    yield from sorted(landmarks)


def _plot_lead_landmarks(ax, network, color, parameters, name):
    labels = []
    for index, label in _lead_landmark_indices(network.frequencies, parameters):
        original = network.original[index]
        point = network.compensated[index]
        ax.scatter([original.real, point.real], [original.imag, point.imag],
                   color=color, s=14)
        if point != original:
            ax.annotate("", (point.real, point.imag),
                        (original.real, original.imag),
                        arrowprops={"arrowstyle": "->", "linestyle": "--",
                                    "color": color, "alpha": 0.6})
        text = f"{name}: {label}" if name else label
        labels.append(((point.real, point.imag), text, color))
    return labels


def _label_panel(ax, labels, *, top=0.96, span=0.44, avoid_vertical_axis=False):
    """Stack labels inside the axes and connect each to its data coordinate."""
    if not labels:
        return
    left, right = ax.get_xlim()
    use_left = avoid_vertical_axis and -left > right
    x = 0.03 if use_left else 0.97
    step = min(0.085, span / len(labels))
    height_points = ax.get_window_extent().height * 72 / ax.figure.dpi
    font_size = min(9, step * height_points * 0.70)
    for index, (anchor, text, color) in enumerate(labels):
        ax.annotate(
            text, anchor, xytext=(x, top - index * step),
            textcoords="axes fraction", va="top",
            ha="left" if use_left else "right", fontsize=font_size,
            color=color, zorder=10, annotation_clip=False,
            bbox={"facecolor": "white", "edgecolor": "none", "alpha": 0.9,
                  "pad": 1.0},
            arrowprops={"arrowstyle": "-", "color": color, "alpha": 0.6},
        )


def _plot_reference(ax, *, label_critical=True):
    plot_unit_circle(ax)
    ax.axhline(0, color="black", linewidth=0.8)
    ax.axvline(0, color="black", linewidth=0.8)
    ax.scatter(-1, 0, color="black", zorder=5)
    if label_critical:
        ax.annotate("-1 + j0", (-1, 0), xytext=(5, 5), textcoords="offset points")
    ax.set_aspect("equal", adjustable="box")
    ax.grid(True)


def _lead_parameters(config_path, networks):
    with open(config_path, encoding="utf-8-sig") as config_file:
        config = json.load(config_file)
    try:
        design = config["analysis"]["nyquist_design"]
        if design["compensation_type"] != "lead" or not design.get("enabled", True):
            raise ValueError("Expected an enabled lead compensation configuration.")
        compensators = design["compensators"]
        if len(compensators) != len(networks):
            raise ValueError("Lead configuration and CSV have different network counts.")
        parameters = {}
        for network in networks:
            compensator = compensators[network.index - 1]
            if network.name not in (compensator["name"], "Lead Compensated"):
                raise ValueError(f"Lead configuration does not match network {network.index}.")
            zero = float(compensator["zero"])
            pole = float(compensator["pole"])
            if not (0 < zero < pole and math.isfinite(pole)):
                raise ValueError("Expected finite lead parameters with 0 < zero < pole.")
            parameters[network.index] = (zero, pole)
    except (KeyError, IndexError, TypeError) as error:
        raise ValueError("Invalid lead configuration for the supplied CSV.") from error
    return parameters


def plot_design(networks, title, *, mirror=False, lead_landmarks=False,
                lead_parameters=None, separate_margins=False, margin_inset=False):
    if margin_inset:
        fig, (ax, inset) = plt.subplots(
            ncols=2, figsize=(12, 6), width_ratios=(2.2, 1),
            layout="constrained")
    else:
        fig, ax = plt.subplots(figsize=(9, 6), layout="constrained")
        inset = None
    counts = Counter(["Original", "Unit Circle", *(network.name for network in networks)])
    margin_index = 0
    margin_labels = []
    lead_labels = []

    def plot_contour(points, label, fractions, linestyle="-", linewidth=None):
        line, = ax.plot([p.real for p in points], [p.imag for p in points],
                        label=label, linestyle=linestyle, linewidth=linewidth)
        color = line.get_color()
        add_contour_arrows(ax, points, color, fractions)
        if inset is not None:
            inset.plot([p.real for p in points], [p.imag for p in points],
                       color=color, linewidth=1, alpha=0.52)
        if mirror:
            reflected = [point.conjugate() for point in points]
            ax.plot([p.real for p in reflected], [p.imag for p in reflected],
                    color=color, linestyle=linestyle)
            add_contour_arrows(ax, reflected, color, fractions, reverse=True)
        return color

    plot_contour(networks[0].original, "Original", (0.3, 0.7),
                 linewidth=2.8 if separate_margins else None)
    color_count = len(plt.rcParams["axes.prop_cycle"])
    line_styles = ("-", "--", "-.", ":")
    for i, network in enumerate(networks, 1):
        label = network.name
        if counts[label] > 1:
            label += f" (#{network.index})"
        margin_label = label
        fraction = 0.3 + 0.4 * i / (len(networks) + 1)
        style = line_styles[(i // color_count) % len(line_styles)]
        if separate_margins and network.compensated == network.original:
            label += " (coincides with Original)"
            style = "--"
        color = plot_contour(network.compensated, label, (fraction,), style)
        if lead_landmarks and (len(networks) == 1 or lead_parameters):
            parameters = (lead_parameters or {}).get(network.index)
            lead_labels.extend(_plot_lead_landmarks(
                ax, network, color, parameters, label if len(networks) > 1 else ""))
        for crossover in find_gain_crossovers(
                network.frequencies, network.compensated):
            anchor = plot_phase_margin(
                ax, crossover, color, margin_index,
                inline=not (separate_margins or margin_inset))
            if inset is not None:
                anchor = plot_phase_margin(inset, crossover, color, inline=False)
            if anchor is not None:
                text = (f"{margin_label}: "
                        f"PM {math.degrees(math.pi + crossover.phase):.1f}°"
                        f" at {crossover.frequency:.3g} rad/s")
                margin_labels.append((anchor, text, color))
            if crossover.phase is not None:
                margin_index += 1

    _plot_reference(ax)
    ax.set(xlabel="Re", ylabel="Im", title=title)
    if inset is not None:
        _plot_reference(inset)
        inset.set(xlim=(-1.18, 1.18), ylim=(-1.18, 1.18),
                  title="Critical point and phase margins")
        inset.title.set_fontsize(8)
        inset.tick_params(labelsize=7)
        ax.indicate_inset_zoom(inset, edgecolor="0.4", alpha=0.5)
    _label_panel(inset if inset is not None else ax, margin_labels)
    _label_panel(ax, lead_labels, avoid_vertical_axis=True, span=0.36)
    if len(networks) > 6:
        if inset is not None:
            ax.legend(loc="upper center", bbox_to_anchor=(0.5, -0.12),
                      ncols=min(4, math.ceil((len(networks) + 2) / 4)))
        else:
            ax.legend(loc="upper left", bbox_to_anchor=(1.02, 1),
                      ncols=math.ceil((len(networks) + 2) / 18))
    elif separate_margins:
        ax.legend(loc="upper left")
    else:
        ax.legend()
    return fig, ax


def run_plot_cli(title, default_stem, **plot_options):
    parser = argparse.ArgumentParser(description=title)
    parser.add_argument("--input", default=f"output/{default_stem}.csv",
                        help="Input CSV (default: %(default)s)")
    parser.add_argument("--output", default=f"output/{default_stem}.png",
                        help="Output PNG (default: %(default)s)")
    parser.add_argument("--no-show", action="store_true",
                        help="Save without opening a plot window")
    if plot_options.get("lead_landmarks"):
        parser.add_argument("--config", help="Matching JSON with lead pole and zero data")
    args = parser.parse_args()
    try:
        networks = load_design_data(args.input)
        if getattr(args, "config", None):
            plot_options["lead_parameters"] = _lead_parameters(args.config, networks)
        fig, _ = plot_design(networks, title, **plot_options)
        fig.savefig(args.output, dpi=300, format="png", bbox_inches="tight")
    except (OSError, ValueError, csv.Error) as error:
        parser.exit(1, f"{parser.prog}: {error}\n")
    try:
        if not args.no_show:
            plt.show()
    finally:
        plt.close(fig)
