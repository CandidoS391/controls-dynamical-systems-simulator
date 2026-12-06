import csv
import matplotlib.pyplot as plt
import math

# Read in value from CSV file
def load_lag_lead_design_data(filename):
  # Create all the required lists to hold all the data
  frequencies = []
  original_real = []
  original_imaginary = []
  lag_lead_1_real = []
  lag_lead_1_imaginary = []
  lag_lead_2_real = []
  lag_lead_2_imaginary = []  
  lag_lead_3_real = []
  lag_lead_3_imaginary = []

  # Open up the file and start to read in the data row by row
  with open(filename, "r") as file:
    reader = csv.DictReader(file)

    for row in reader:
      frequencies.append(float(row["frequency"]))
      original_real.append(float(row["original_real"]))
      original_imaginary.append(float(row["original_imaginary"]))

      lag_lead_1_real.append(float(row["lag_lead_1_real"]))
      lag_lead_1_imaginary.append(float(row["lag_lead_1_imaginary"]))

      lag_lead_2_real.append(float(row["lag_lead_2_real"]))
      lag_lead_2_imaginary.append(float(row["lag_lead_2_imaginary"]))

      lag_lead_3_real.append(float(row["lag_lead_3_real"]))
      lag_lead_3_imaginary.append(float(row["lag_lead_3_imaginary"]))

  return frequencies, original_real, original_imaginary, lag_lead_1_real, lag_lead_1_imaginary, lag_lead_2_real, lag_lead_2_imaginary, lag_lead_3_real, lag_lead_3_imaginary


def plot_unit_circle():
    num_points = 500
    angles = [2 * math.pi * i / (num_points - 1)
              for i in range(num_points)]
    plt.plot(
        [math.cos(theta) for theta in angles],
        [math.sin(theta) for theta in angles],
        color="gray", linestyle="--", linewidth=1.2, label="Unit Circle"
    )


def find_nearest_frequency_index(frequencies, target_frequency):
    return min(range(len(frequencies)),
               key=lambda i: abs(frequencies[i] - target_frequency))

def find_gain_crossover(frequencies, real_values, imaginary_values):
    if not frequencies:
        return None

    for i in range(len(frequencies) - 1):
        g_i = math.hypot(real_values[i], imaginary_values[i]) - 1
        g_next = math.hypot(real_values[i + 1], imaginary_values[i + 1]) - 1

        if g_i == 0:
            return (i, i)

        if g_i * g_next < 0:
            return (i, i + 1)

    last_index = len(frequencies) - 1

    if math.hypot(real_values[last_index],
                  imaginary_values[last_index]) == 1:
        return (last_index, last_index)

    return None

def interpolate_gain_crossover(frequencies, real_values, imaginary_values):
    crossover = find_gain_crossover(
        frequencies, real_values, imaginary_values
    )

    if crossover is None:
        return None

    i, j = crossover

    if i == j:
        return frequencies[i], real_values[i], imaginary_values[i]

    g_i = math.hypot(real_values[i], imaginary_values[i]) - 1
    g_j = math.hypot(real_values[j], imaginary_values[j]) - 1

    t = -g_i / (g_j - g_i)

    omega_gc = frequencies[i] + t * (frequencies[j] - frequencies[i])
    x_gc = real_values[i] + t * (real_values[j] - real_values[i])
    y_gc = imaginary_values[i] + t * (
        imaginary_values[j] - imaginary_values[i]
    )

    return omega_gc, x_gc, y_gc

def calculate_phase_margin(x_gc, y_gc):
    phase = math.degrees(math.atan2(y_gc, x_gc))

    if phase > 0:
        phase -= 360

    return 180 + phase

def plot_phase_margin_arc(x_gc, y_gc, phase_margin, radius=0.35):
    phase = math.atan2(y_gc, x_gc)

    if phase > 0:
        phase -= 2 * math.pi

    # Mark the gain crossover point
    plt.scatter(x_gc, y_gc, color="tab:orange", zorder=5)

    # Draw the radial line
    plt.plot(
        [0, x_gc],
        [0, y_gc],
        color="black",
        linewidth=1.2
    )

    # Generate the phase margin arc
    num_points = 100
    angles = [
        -math.pi + (phase + math.pi) * i / (num_points - 1)
        for i in range(num_points)
    ]

    arc_real = [radius * math.cos(theta) for theta in angles]
    arc_imaginary = [radius * math.sin(theta) for theta in angles]

    plt.plot(
        arc_real,
        arc_imaginary,
        color="black",
        linestyle="--",
        linewidth=1.2
    )

    # Annotate the phase margin
    plt.text(
        -0.65, -0.48,
        rf"$PM = {phase_margin:.2f}^\circ$",
        fontsize=11,
        color="black"
    )

def add_contour_arrow(real_values, imaginary_values, start_idx, end_idx,
                      color):
    plt.annotate(
        "",
        xy=(real_values[end_idx], imaginary_values[end_idx]),
        xytext=(real_values[start_idx], imaginary_values[start_idx]),
        arrowprops=dict(arrowstyle="->", linewidth=1.5, color=color)
    )


def plot_lag_lead_design(
        frequencies, original_real, original_imaginary,
        lag_lead_1_real, lag_lead_1_imaginary,
        lag_lead_2_real, lag_lead_2_imaginary,
        lag_lead_3_real, lag_lead_3_imaginary):
    plt.figure(figsize=(9, 6))

    # Separate frequency intervals keep the arrows clear on nearby contours.
    loci = [
        (original_real, original_imaginary, "Original", "tab:blue", 0.4, 0.5),
        (lag_lead_1_real, lag_lead_1_imaginary,
         "Lead-Lag 1", "tab:orange", 0.15, 0.2),
        (lag_lead_2_real, lag_lead_2_imaginary,
         "Lead-Lag 2", "tab:green", 0.35, 0.45),
        (lag_lead_3_real, lag_lead_3_imaginary,
         "Lead-Lag 3", "tab:red", 0.65, 0.8),
    ]
    for real_values, imaginary_values, label, color, start, end in loci:
        plt.plot(real_values, imaginary_values, label=label, color=color)
        start_idx = find_nearest_frequency_index(frequencies, start)
        end_idx = find_nearest_frequency_index(frequencies, end)
        add_contour_arrow(
            real_values, imaginary_values, start_idx, end_idx, color
        )

    # Direct annotations for compensated loci
    plt.text(1.6, -0.80, r"$GH_1$", color="tab:orange", fontsize=12)
    plt.text(0.30, -0.25, r"$GH_2$", color="tab:green", fontsize=12)
    plt.text(0.48, -0.49, r"$GH_3$", color="tab:red", fontsize=12)

    crossover = interpolate_gain_crossover(
        frequencies,
        lag_lead_1_real,
        lag_lead_1_imaginary
    )

    if crossover is not None:
        omega_gc, x_gc, y_gc = crossover
        phase_margin = calculate_phase_margin(x_gc, y_gc)

        plot_phase_margin_arc(x_gc, y_gc, phase_margin)

    plot_unit_circle()
    plt.axhline(0, color="black", linewidth=0.8)
    plt.axvline(0, color="black", linewidth=0.8)
    plt.scatter(-1, 0, color="black", zorder=5)
    plt.annotate("-1 + j0", (-1, 0), xytext=(8, 8),
                 textcoords="offset points")

    plt.xlabel("Re")
    plt.ylabel("Im")
    plt.title("Nyquist Design via Lead-Lag Compensation")
    plt.grid(True)
    plt.legend()

    # Include all exported loci and the unit circle with space at the edges.
    plt.xlim(-1.2, 2.4)
    plt.ylim(-1.3, 1.15)
    plt.gca().set_aspect("equal", adjustable="box")
    plt.tight_layout()
    plt.savefig("output/nyquist_lag_lead_design.png", dpi=300)
    plt.show()


def main():
    data = load_lag_lead_design_data("output/nyquist_lag_lead_design.csv")
    plot_lag_lead_design(*data)


if __name__ == "__main__":
    main()
