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
