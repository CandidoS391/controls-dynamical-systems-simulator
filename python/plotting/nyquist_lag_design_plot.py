"""Plot Nyquist design using lag compensation."""

from nyquist_design_common import run_plot_cli


def main():
    run_plot_cli(
        "Nyquist Design via Lag Compensation",
        "nyquist_lag_design",
        margin_inset=True,
    )


if __name__ == "__main__":
    main()
