"""Plot time-domain measurements exported by the C++ engine."""

import argparse
import csv
import math

import matplotlib.pyplot as plt


RESPONSE_FIELDS = {"time", "response"}
METRIC_FIELDS = set(
    "steady_state_value overshoot percentage_overshoot delay_time rise_time "
    "settling_time settling_tolerance_percent threshold_10 threshold_50 "
    "threshold_90 peak_time peak_response delay_response rise_start_time "
    "rise_start_response rise_end_time rise_end_response settling_response "
    "settling_lower_bound settling_upper_bound".split()
)


def read_numeric_rows(path, fields):
    """Read required columns and allow NaN as an unavailable metric."""
    with open(path, encoding="utf-8-sig", newline="") as stream:
        reader = csv.DictReader(stream, strict=True)
        header = reader.fieldnames or []
        if fields.difference(header) or len(header) != len(set(header)):
            raise ValueError(f"{path}: missing or duplicate CSV columns.")
        rows = []
        for row in reader:
            if None in row or any(value is None for value in row.values()):
                raise ValueError(f"{path}:{reader.line_num}: malformed CSV row.")
            try:
                values = {field: float(row[field]) for field in fields}
            except ValueError as error:
                raise ValueError(
                    f"{path}:{reader.line_num}: expected numeric CSV values."
                ) from error
            if any(math.isinf(value) for value in values.values()):
                raise ValueError(f"{path}:{reader.line_num}: infinite CSV value.")
            rows.append(values)
        return rows


def load_performance_data(response_path, metrics_path):
    rows = read_numeric_rows(response_path, RESPONSE_FIELDS)
    if not rows or any(not all(map(math.isfinite, row.values())) for row in rows):
        raise ValueError("The response CSV must contain finite samples.")
    times = [row["time"] for row in rows]
    response = [row["response"] for row in rows]
    if any(a >= b for a, b in zip(times, times[1:])):
        raise ValueError("Response times must be strictly increasing.")

    metrics_rows = read_numeric_rows(metrics_path, METRIC_FIELDS)
    if len(metrics_rows) != 1:
        raise ValueError("The metrics CSV must contain one row.")
    metrics = metrics_rows[0]
    if metrics["steady_state_value"] != response[-1]:
        raise ValueError("The steady-state estimate must match the final sample.")
    if not metrics["settling_tolerance_percent"] > 0:
        raise ValueError("The settling tolerance must be positive.")
    return times, response, metrics


def plot_performance(times, response, metrics):
    fig, (ax, summary) = plt.subplots(
        1, 2, figsize=(11, 5.8), width_ratios=(3.5, 1), layout="constrained"
    )
    fig.suptitle("Time-domain performance", fontsize=16, x=0.5)
    start, end = times[0], times[-1]
    steady_state = metrics["steady_state_value"]

    colors = {
        "response": "#225ea8",
        "reference": "#394755",
        "threshold": "#6a7480",
        "delay": "#935400",
        "rise": "#7151a1",
        "peak": "#a33148",
        "settling": "#187467",
    }
    lower = metrics["settling_lower_bound"]
    upper = metrics["settling_upper_bound"]
    if math.isfinite(lower) and math.isfinite(upper) and start < end:
        ax.fill_between(
            [start, end], lower, upper, color=colors["settling"], alpha=0.14,
            label=f'±{metrics["settling_tolerance_percent"]:g}% band',
        )

    labels = [("10%", "threshold_10"), ("50%", "threshold_50"),
              ("90%", "threshold_90")]
    for label, key in labels:
        value = metrics[key]
        if math.isfinite(value):
            ax.hlines(value, start, end, color=colors["threshold"],
                      linewidth=0.8, linestyle=":", alpha=0.85)
            ax.annotate(label, (start, value), xytext=(4, 3),
                        textcoords="offset points", color=colors["threshold"],
                        fontsize=8)

    ax.plot(times, response, color=colors["response"], linewidth=2,
            marker="." if len(times) <= 30 else None, label="Response")
    ax.hlines(steady_state, start, end, color=colors["reference"],
              linestyle="--", linewidth=1, label="Final-sample estimate")
    ax.scatter(end, steady_state, marker="s", facecolor="white",
               edgecolor=colors["reference"], s=30, zorder=5)

    for name, time_key, response_key, marker in (
        ("Delay", "delay_time", "delay_response", "o"),
        ("Settling", "settling_time", "settling_response", "D"),
    ):
        time, value = metrics[time_key], metrics[response_key]
        if math.isfinite(time) and math.isfinite(value):
            color = colors[name.lower()]
            ax.axvline(time, color=color, linestyle="--", linewidth=1,
                       alpha=0.75)
            ax.scatter(time, value, marker=marker,
                       s=66 if name == "Delay" else 36,
                       facecolor="none" if name == "Delay" else color,
                       edgecolor=color if name == "Delay" else "white",
                       linewidth=1.2 if name == "Delay" else 0.6,
                       zorder=6, label=name)

    rise = [(metrics["rise_start_time"], metrics["rise_start_response"]),
            (metrics["rise_end_time"], metrics["rise_end_response"])]
    if math.isfinite(metrics["rise_time"]) and all(
        math.isfinite(value) for point in rise for value in point
    ):
        color = colors["rise"]
        ax.scatter(*zip(*rise), marker="^", color=color, s=38, zorder=6,
                   label="Rise endpoints")
        # Use the exported endpoint times to position a bracket inside the axes.
        left, right = rise[0][0], rise[1][0]
        ax.annotate("", (right, 0.09), (left, 0.09),
                    xycoords=ax.get_xaxis_transform(),
                    arrowprops={"arrowstyle": "|-|", "color": color,
                                "shrinkA": 0, "shrinkB": 0})
        ax.text(left + (right - left) / 2, 0.12, "Rise",
                transform=ax.get_xaxis_transform(), ha="center", color=color,
                fontsize=8, bbox={"facecolor": "white", "edgecolor": "none",
                                  "alpha": 0.85, "pad": 1})

    peak = (metrics["peak_time"], metrics["peak_response"])
    if metrics["overshoot"] > 0 and all(map(math.isfinite, peak)):
        ax.scatter(*peak, color=colors["peak"], marker="v", s=40, zorder=6,
                   label="Peak")
        ax.annotate("", peak, (peak[0], steady_state),
                    arrowprops={"arrowstyle": "<->", "color": colors["peak"],
                                "shrinkA": 0, "shrinkB": 0})

    ax.set(xlabel="Time (input units)", ylabel="Response")
    ax.grid(alpha=0.22)
    ax.set_axisbelow(True)
    ax.margins(x=0.07, y=0.14)
    ax.legend(loc="best", fontsize=8, ncols=2)

    summary.set_axis_off()
    summary.text(0.04, 0.92, "Measurements", fontsize=12, weight="semibold",
                 transform=summary.transAxes)
    metrics_labels = (
        ("Final-sample estimate", "steady_state_value", ""),
        ("Overshoot", "overshoot", ""),
        ("Percentage overshoot", "percentage_overshoot", "%"),
        ("Delay time", "delay_time", ""),
        ("Rise time", "rise_time", ""),
        ("Settling time", "settling_time", ""),
        ("Settling tolerance", "settling_tolerance_percent", "%"),
    )
    for i, (label, key, unit) in enumerate(metrics_labels):
        value = metrics[key]
        y = 0.84 - 0.094 * i
        summary.text(0.04, y, label, fontsize=9, color=colors["reference"],
                     transform=summary.transAxes)
        summary.text(0.04, y - 0.043,
                     f"{value:.6g}{unit}" if math.isfinite(value) else "Unavailable",
                     fontsize=9, weight="semibold", transform=summary.transAxes)
    summary.text(0.04, 0.12, "Steady state is estimated\nfrom the final sample.\n"
                 "Measurements describe\nonly the sampled record.",
                 transform=summary.transAxes, fontsize=8, va="top",
                 color=colors["reference"])
    return fig


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--response-csv", default="output/performance_response.csv",
                        help="Sample data (default: %(default)s)")
    parser.add_argument("--metrics-csv", default="output/performance_metrics.csv",
                        help="Measurements (default: %(default)s)")
    parser.add_argument("--output", default="output/performance_analysis.png",
                        help="Output PNG (default: %(default)s)")
    parser.add_argument("--no-show", action="store_true",
                        help="Save without opening a plot window")
    args = parser.parse_args()
    fig = None
    try:
        fig = plot_performance(*load_performance_data(
            args.response_csv, args.metrics_csv))
        fig.savefig(args.output, dpi=300, format="png")
        if not args.no_show:
            plt.show()
    except (OSError, ValueError, csv.Error) as error:
        parser.exit(1, f"{parser.prog}: {error}\n")
    finally:
        if fig is not None:
            plt.close(fig)


if __name__ == "__main__":
    main()
