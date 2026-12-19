"""Plot Nyquist design using lead-lag compensation."""

from nyquist_design_common import run_plot_cli


def main():
    run_plot_cli(
        "Nyquist Design via Lead-Lag Compensation",
        "nyquist_lag_lead_design",
    )


if __name__ == "__main__":
    main()
