"""Plot Nyquist design using lead compensation."""

from nyquist_design_common import run_plot_cli


def main():
    run_plot_cli(
        "Nyquist Design via Lead Compensation",
        "nyquist_lead_design",
        mirror=True,
        lead_landmarks=True,
    )


if __name__ == "__main__":
    main()
