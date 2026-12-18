import argparse
from bisect import bisect_left
import csv
import math

import matplotlib.pyplot as plt

# Read in value from csv file
def read_nyquist_analysis(filename):
  s_real_values = []
  s_imaginary_values = []
  mapped_real_values = []
  mapped_imaginary_values = []

  with open(filename, "r") as file:
    reader = csv.DictReader(file)

    for row in reader:
      s_real_values.append(float(row["s_real"]))
      s_imaginary_values.append(float(row["s_imaginary"]))
      mapped_real_values.append(float(row["mapped_real"]))
      mapped_imaginary_values.append(float(row["mapped_imaginary"]))

  return s_real_values, s_imaginary_values, mapped_real_values, mapped_imaginary_values

# Read in myquist metrics
def read_nyquist_metrics(filename):
  with open(filename, "r") as file:
    reader = csv.DictReader(file)
    row = next(reader)

    phase_crossover_frequency = float(
      row["phase_crossover_frequency"]
    )
    phase_crossover_real = float(
      row["phase_crossover_real"]
    )
    phase_crossover_imaginary = float(
      row["phase_crossover_imaginary"]
    )
    gain_margin = float(
      row["gain_margin"]
    )
    gain_crossover_frequency = float(
      row["gain_crossover_frequency"]
    )
    gain_crossover_real = float(
      row["gain_crossover_real"]
    )
    gain_crossover_imaginary = float(
     row["gain_crossover_imaginary"] 
    )
    phase_margin = float(
      row["phase_margin"]
    )

  return (
    phase_crossover_frequency,
    phase_crossover_real,
    phase_crossover_imaginary,
    gain_margin,
    gain_crossover_frequency,
    gain_crossover_real,
    gain_crossover_imaginary,
    phase_margin
  )

# ------ Calculating M-Values ------

def calculate_m_values(mapped_real_values, mapped_imaginary_values):
  # Verify that the mapped arrays have the same length
  if len(mapped_real_values) != len(mapped_imaginary_values):
    raise ValueError("The list of mapped real and imaginary values must have the same length.")
  
  m_values = []

  for i in range(len(mapped_real_values)):
    # Construct L from the mapped real and imaginary values
    L = complex(mapped_real_values[i], mapped_imaginary_values[i])

    # Check whether the denominator (1 + L) is too close to zero
    denominator = 1 + L
    if abs(denominator) < 1e-8:
      continue

    # Calculate the closed loop, and by extension M
    closed_loop = L / denominator
    M = abs(closed_loop)

    if math.isfinite(M):
      m_values.append(M)

  return m_values

# Get the m range based on the m values
def get_m_range(m_values):
  # Verify that the m_values list is not empty
  if len(m_values) == 0:
    raise ValueError("M values cannot be empty.")

  # Find the minimum and maximum values present, then return it
  min_m = min(m_values)
  max_m = max(m_values)

  return min_m, max_m

# Generate M level circles
def generate_m_levels(min_m, max_m, num_levels):
  # Validate the inputs
  if num_levels < 2:
    raise ValueError("There must be at least than 2 M-levels to be graphed.")

  if min_m < 0:
    raise ValueError("The minimum of M cannot be negative.")

  if max_m < min_m:
    raise ValueError("The maximum of M must be greater than the minimum of M.")

  if math.isclose(min_m, max_m, abs_tol=1e-12):
    return []

  # Calculate the spacing between the M levels
  linear_step = (max_m - min_m) / (num_levels - 1)

  m_levels = []

  # For each level, calculate the M value representing that level
  for i in range(num_levels):
    M = min_m + i * linear_step
    m_levels.append(M)

  return m_levels

# Calculate the M circle
def calculate_m_circle(M):
  # Validiate passed in M
  if M < 0:
    raise ValueError("M cannot be negative.")

  # Calculate the denominator used by the M-circle
  denominator = (M ** 2) - 1

  # Special case if M = 1
  if abs(denominator) < 1e-8:
    return {
      "type": "line",
      "x": -0.5 
    }

  # Calculate the x-coordinate of the circle's center
  center_x = -(M ** 2) / denominator

  # All M-circle centers lie on the real axis
  center_y = 0

  # calculate the radius
  radius = M / abs(denominator)

  # return the circle geometry
  return {
    "type": "circle",
    "center_x": center_x,
    "center_y": center_y,
    "radius": radius
  }

# Generate the points needed for the M circle
def generate_m_circle_points(geometry, num_points):
  # Validate the number of points
  if num_points < 2:
    raise ValueError("The number of points must be at least 2.")

  # Determine what kind of M-contour was passed in
  if geometry["type"] == "line":
    # M = 1 is not a cricle, therefore circular points must not be generated
    return "The geometry is NOT a circle, it's a line."

  if geometry["type"] != "circle":
    raise ValueError("Invalid geometric type (Line or Circle).")

  # Extract the circle geometry
  center_x = geometry["center_x"]
  center_y = geometry["center_y"]
  radius = geometry["radius"]

  # Create empty coordinate lists
  x_values = []
  y_values = []

  # Generate points from 0 to 2pi
  for i in range(num_points):
    # Convert the current index into an angle
    # num_points - 1 ensures the final point reaches exactly 2pi
    theta = i * (2 * math.pi) / (num_points - 1)

    # Parameterize the circle
    x = center_x + radius * math.cos(theta)
    y = center_y + radius * math.sin(theta)

    # Store this point
    x_values.append(x)
    y_values.append(y)

  # Return coordinates for Matplotlib
  return x_values, y_values

# ------ Calculating N-Points ------
# Calculate n values based on the mapped real/imaginary values
def calculate_n_values(mapped_real_values, mapped_imaginary_values):
  # Verify that the list of mapped_real_values and mapped_imaginary_values are the same length
  if len(mapped_real_values) != len(mapped_imaginary_values):
    raise ValueError("The list of mapped real and imaginary values must have the same length.")

  n_values = []

  # Iterate through the list
  for i in range(len(mapped_real_values)):
    L = complex(mapped_real_values[i], mapped_imaginary_values[i])

    # Calculate the denominator, and then check if its approximately close to 0.
    denominator = 1 + L
    if abs(denominator) < 1e-8:
      continue

    # Phase is undefined at zero and for nonfinite closed-loop responses.
    closed_loop = L / denominator
    if closed_loop == 0 or not math.isfinite(abs(closed_loop)):
      continue
    N = math.atan2(closed_loop.imag, closed_loop.real)
    N = math.degrees(N)

    # If N is a finite value, then append it to n_values
    if math.isfinite(N):
      n_values.append(N)

  return n_values

# Calculate the n-circle based on n_values
def calculate_n_circle(N):
  # Convert N values from radians to degrees for python trig
  N_radians = math.radians(N)

  # Calcualte sin(N)
  sin_n = math.sin(N_radians)

  '''
  Special case: if sin(N) approximates to 0, this means that the finite circle formula breaks down.
  This usually occurs at 0 degrees, at both positive and negative 180 degrees, etc.
  The constant-phase contour degenerates to the real axis.
  '''
  if abs(sin_n) < 1e-8:
    return {
      "type": "line",
      "y": 0.0
    }

  # Calculate the fixed x-coordinate of the center
  center_x = -0.5

  # Calculate cot(N) for cot(N) = cos(N) / sin(N)
  cot_n = math.cos(N_radians) / sin_n

  # Calculate vertical coordinate of center
  center_y = 0.5 * cot_n

  # Calculate circle radius
  radius = 1.0 / (2.0 * abs(sin_n))

  # Return the geometry
  return {
    "type": "circle",
    "center_x": center_x,
    "center_y": center_y,
    "radius": radius
  }

# Calculate the range that N operates
def get_n_range(n_values):
  if len(n_values) == 0:
    raise ValueError("The list of n_values is empty.")

  min_n = min(n_values)
  max_n = max(n_values)

  return min_n, max_n

# Generate the n levels
def generate_n_levels(min_n, max_n, num_levels, min_abs_phase):
  # Validate the inputs
  if num_levels < 2:
    raise ValueError("The number of levels must be at least 2.")

  if max_n < min_n:
    raise ValueError("The max of n must be greater than the min of n.")

  if min_abs_phase < 0:
    raise ValueError("The minimum absolute value phase must be at least 0 or above.")

  if math.isclose(min_n, max_n, abs_tol=1e-10):
    return []

  # Calculate the spacing between min and max n
  linear_step = (max_n - min_n) / (num_levels - 1)
  n_levels = []

  # Iterate num_levels times to calculate the N value representing that level
  for i in range(num_levels):
    N = min_n + i * linear_step
    N_radians = math.radians(N)

    # Skip phase levels too close to 0 degrees
    if abs(math.sin(N_radians)) < math.sin(math.radians(min_abs_phase)):
      continue

    n_levels.append(N)

  return n_levels

# Generate the points needed for the n circle
def generate_n_circle_points(geometry, num_points):
  # Verify the inputs
  if num_points < 2:
    raise ValueError("The number of points must be at least 2.")

  # Special N-circle case
  if geometry["type"] == "line":
    return "The geometry is NOT a circle, it is a line."

  # If the geometric type is neither a line or a circle, raise an error
  if geometry["type"] != "circle":
    raise ValueError("Invalid geometric type.")

  # Gather all data from the geometry dictionary
  center_x = geometry["center_x"]
  center_y = geometry["center_y"]
  radius = geometry["radius"]

  x_values = []
  y_values = []


  for i in range(num_points):
    theta = i * (2 * math.pi) / (num_points - 1)
    x = center_x + radius * math.cos(theta)
    y = center_y + radius * math.sin(theta)

    x_values.append(x)
    y_values.append(y)

  return x_values, y_values

# ---------- Plotting the Nyquist, the M circle, and the N circle ----------

def arc_lengths(x, y):
    """Accumulate distance in CSV traversal order, including the indentation."""
    distances = [0.0]
    for i in range(1, len(x)):
        step = math.hypot(x[i] - x[i - 1], y[i] - y[i - 1])
        distances.append(distances[-1] + step)
    return distances


def draw_direction_arrows(ax, x, y, distances):
    total = distances[-1]
    if not math.isfinite(total) or total == 0:
        return

    # Interpolate along the selected segment, even on sparsely sampled paths.
    for fraction in (0.125, 0.375, 0.625, 0.875):
        target = fraction * total
        i = bisect_left(distances, target, lo=1)
        length = distances[i] - distances[i - 1]
        if length == 0:
            continue
        dx = (x[i] - x[i - 1]) / length
        dy = (y[i] - y[i - 1]) / length
        offset = target - distances[i - 1]
        tip = (x[i - 1] + dx * offset, y[i - 1] + dy * offset)
        ax.annotate(
            "", xy=tip, xytext=(-14 * dx, -14 * dy),
            textcoords="offset points",
            arrowprops=dict(arrowstyle="->", color="black", lw=1.4,
                            shrinkA=0, shrinkB=0),
            zorder=7,
        )


def label_frequencies(ax, s_real, s_imag, x, y, distances, reserved):
    # The first segment of the exported path follows the positive imaginary
    # axis from the origin (or indentation radius) to the maximum frequency.
    end = 0
    while (end + 1 < len(x) and s_real[end + 1] == 0
           and s_imag[end + 1] > s_imag[end]):
        end += 1
    if not end or not math.isfinite(distances[end]) or distances[end] == 0:
        return

    # Keep labels separated in display space regardless of the model's gain.
    occupied = [ax.transData.transform(p) for p in reserved]
    pixels_per_point = ax.figure.dpi / 72
    for step in range(7):
        i = bisect_left(distances, distances[end] * (step / 6), hi=end + 1)
        point = (x[i], y[i])
        px, py = ax.transData.transform(point)
        if any(abs(px - u) < 65 * pixels_per_point
               and abs(py - v) < 24 * pixels_per_point for u, v in occupied):
            continue
        occupied.append((px, py))
        # Offset labels across the curve so they do not cover its arrows.
        before, after = max(0, i - 1), min(end, i + 1)
        vertical = abs(y[after] - y[before]) > abs(x[after] - x[before])
        if vertical:
            left = px > ax.bbox.x0 + 0.8 * ax.bbox.width
            offset = (-8 if left else 8, 0)
            horizontal_align = "right" if left else "left"
            vertical_align = "center"
        else:
            above = y[i] >= 0
            offset = (0, 7 if above else -7)
            horizontal_align = "center"
            vertical_align = "bottom" if above else "top"
        ax.scatter(*point, s=22, zorder=5)
        ax.annotate(
            f"ω = {s_imag[i]:.3g}", point, xytext=offset,
            textcoords="offset points", ha=horizontal_align,
            va=vertical_align, fontsize=9, zorder=8,
            bbox=dict(facecolor="white", edgecolor="none", alpha=0.8, pad=1),
        )


def draw_contour(ax, x, y):
    ax.plot(x, y, color="C0", lw=1.8, zorder=4)
    if min(x) == max(x) and min(y) == max(y):
        ax.scatter(x[0], y[0], color="C0", zorder=5)
    ax.axhline(0, lw=0.9)
    ax.axvline(0, lw=0.9)
    ax.scatter(-1, 0, color="C3", zorder=6)
    ax.annotate("(-1, 0)", (-1, 0), xytext=(-5, 8), textcoords="offset points",
                ha="right", va="bottom", zorder=8,
                bbox=dict(facecolor="white", edgecolor="none", alpha=0.8, pad=1))
    ax.set(xlabel="Re", ylabel="Im", title="Nyquist plot", aspect="equal")
    ax.grid(True, alpha=0.45)


def plot_nyquist(
    s_real_values, s_imaginary_values, mapped_real_values, mapped_imaginary_values,
    phase_crossover_frequency, phase_crossover_real, phase_crossover_imaginary,
    gain_margin, gain_crossover_frequency, gain_crossover_real,
    gain_crossover_imaginary, phase_margin,
):
    ax = plt.gca()
    x, y = mapped_real_values, mapped_imaginary_values
    draw_contour(ax, x, y)

    pc = (phase_crossover_real, phase_crossover_imaginary)
    gc = (gain_crossover_real, gain_crossover_imaginary)
    reserved = [(-1, 0)]
    labels = []
    if all(math.isfinite(v) for v in (phase_crossover_frequency, *pc)):
        reserved.append(pc)
        ax.scatter(*pc, color="C2", zorder=6)
        label = rf"$\omega_{{pc}}$ = {phase_crossover_frequency:.3g}"
        if math.isfinite(gain_margin):
            ax.plot([pc[0], -1], [pc[1], 0], "--", color="C2", zorder=3)
            label = f"GM = {gain_margin:.3g}\n" + label
        labels.append((pc, label, "C2", "top"))

    if all(math.isfinite(v) for v in (gain_crossover_frequency, *gc)):
        reserved.append(gc)
        ax.scatter(*gc, color="C1", zorder=6)
        label = rf"$\omega_{{gc}}$ = {gain_crossover_frequency:.3g}"
        if math.isfinite(phase_margin):
            ax.plot([0, gc[0]], [0, gc[1]], "--", color="C1", zorder=3)
            ax.plot([0, -1], [0, 0], "--", color="C1")
            # Use the signed margin so negative margins follow the short arc.
            angles = [-math.pi + math.radians(phase_margin) * i / 99
                      for i in range(100)]
            radius = 0.2 * math.hypot(*gc)
            ax.plot([radius * math.cos(a) for a in angles],
                    [radius * math.sin(a) for a in angles], color="C1", zorder=4)
            label = f"PM = {phase_margin:.2f}°\n" + label
        labels.append((gc, label, "C1", "bottom"))

    # Fit the locus and reference points before drawing the background grid.
    ax.update_datalim([(0, 0)])
    xmin, ymin, width, height = ax.dataLim.bounds
    padding = 0.13 * max(width, height)
    ax.set_xlim(xmin - padding, xmin + width + padding)
    ax.set_ylim(ymin - padding, ymin + height + padding)
    ax.apply_aspect()

    for point, label, color, alignment in labels:
        # Anchor callouts inside the axes, above and below the contour.
        left = point[0] < xmin + width / 2
        if height > 1.5 * width:
            left = not left
        top = alignment == "top"
        ax.annotate(
            label, point, xytext=(0.04 if left else 0.96, 0.96 if top else 0.04),
            textcoords="axes fraction", ha="left" if left else "right",
            va=alignment, zorder=9,
            bbox=dict(facecolor="white", edgecolor="none", alpha=0.9),
            arrowprops=dict(arrowstyle="->", color=color),
        )

    distances = arc_lengths(x, y)
    draw_direction_arrows(ax, x, y, distances)
    label_frequencies(ax, s_real_values, s_imaginary_values, x, y,
                      distances, reserved)


def plot_m_circles(m_levels, num_points):
  # Validate the inputs
  if num_points < 2:
    raise ValueError("The number of points must be at least 2 or greater.")

  # Loop through each m-level
  for m in m_levels:
    # Determine whether or not the M-level is a circle or a line
    geometry = calculate_m_circle(m)

    # Special case: M = 1
    if geometry["type"] == "line":
      plt.axvline(
        x = geometry["x"]
      )
      continue

    # Ordinary M-circle case
    if geometry["type"] == "circle":
      x_values, y_values = generate_m_circle_points(
        geometry,
        num_points
      )
      plt.plot(x_values, y_values, lw=0.9, alpha=0.55, zorder=1)
      continue

    # Defensive case in case an invalid geometric type is catched
    raise ValueError("There exists an invalid geometric type.")

def plot_n_circles(n_levels, num_points):
  # Validate the inputs
  if num_points < 2:
    raise ValueError("The number of points must be at least 2.")

  # Iterate through each n_level
  for N in n_levels:
    # Obtain the geometry via calculate_n_circle
    geometry = calculate_n_circle(N)

    # Phase levels at multiples of 180 degrees lie on the real axis.
    if geometry["type"] == "line":
      plt.axhline(
        y = geometry["y"]
      )
      continue

    if geometry["type"] == "circle":
      x_values, y_values = generate_n_circle_points(geometry, num_points)
      plt.plot(x_values, y_values, lw=0.9, alpha=0.55, zorder=1)
      continue

    # If the geometry is not either a line or a cricle, raise a value error
    raise ValueError("Invalid geometric type.")

def main():
    parser = argparse.ArgumentParser(
        description="Plot the Nyquist contour and relative stability metrics.",
        formatter_class=argparse.ArgumentDefaultsHelpFormatter,
    )
    parser.add_argument("--contour-csv", default="output/nyquist_data.csv",
                        help="Nyquist contour CSV")
    parser.add_argument("--metrics-csv", default="output/nyquist_metrics.csv",
                        help="Crossover and margin CSV")
    parser.add_argument("--labeled-output",
                        default="output/nyquist_plot_with_labels.png",
                        help="PNG with frequency and margin annotations")
    parser.add_argument("--unlabeled-output",
                        default="output/nyquist_plot_without_labels.png",
                        help="PNG showing the full M/N grid")
    args = parser.parse_args()

    contour = read_nyquist_analysis(args.contour_csv)
    metrics = read_nyquist_metrics(args.metrics_csv)
    x, y = contour[2:]
    if not x or not all(math.isfinite(v) for values in contour for v in values):
        parser.error("The contour CSV must contain finite contour coordinates.")

    m_values = calculate_m_values(x, y)
    n_values = calculate_n_values(x, y)
    m_levels = generate_m_levels(*get_m_range(m_values), 5) if m_values else []
    # A real response can alternate between +180 and -180 degrees solely
    # because of signed zero. It has no spread of non-real phase contours.
    n_levels = []
    if any(abs(math.sin(math.radians(n))) > 1e-8 for n in n_values):
        n_levels = generate_n_levels(*get_n_range(n_values), 9, 10)

    # The labeled view keeps the contour limits when adding the grid.
    labeled = plt.figure(figsize=(9, 7))
    plot_nyquist(*contour, *metrics)
    plot_m_circles(m_levels, 200)
    plot_n_circles(n_levels, 200)
    labeled.savefig(args.labeled_output, bbox_inches="tight", dpi=150)

    # The overview includes the full circle geometry.
    overview, ax = plt.subplots(figsize=(9, 7))
    draw_contour(ax, x, y)
    plot_m_circles(m_levels, 200)
    plot_n_circles(n_levels, 200)
    overview.savefig(args.unlabeled_output, bbox_inches="tight", dpi=150)
    plt.show()


if __name__ == "__main__":
    main()
  

