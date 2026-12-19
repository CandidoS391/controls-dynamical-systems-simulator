"""Plot Nyquist design using gain-factor compensation."""

from nyquist_design_common import run_plot_cli


def main():
    run_plot_cli(
        "Nyquist Design via Gain-Factor Compensation",
        "nyquist_gain_factor_design",
        separate_margins=True,
    )


if __name__ == "__main__":
    main()
