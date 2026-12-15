# Configuration files

This directory holds example JSON inputs for the Computational Systems and EM
Toolkit. JSON keeps model parameters separate from C++ source in a readable,
machine-parseable format. Pass a configuration file to the C++ executable to
analyze a transfer function and optionally export its frequency response.
See the [project README](../README.md) for the broader project scope.

## Directory structure

```text
configs/
├── README.md
└── examples/
    ├── basic_transfer_function.json
    └── frequency_response.json
```

## Transfer function format

The root JSON object contains a `system` object with these fields.

| Field | JSON type | Meaning |
| --- | --- | --- |
| `name` | String | Nonempty descriptive label for the system. |
| `numerator` | Array of numbers | Coefficients of the numerator polynomial $N(s)$. |
| `denominator` | Array of numbers | Coefficients of the denominator polynomial $D(s)$. |

Following the C++ `TransferFunction` convention, coefficients are listed in
descending powers of $s$. An array of length $n+1$ starts with the coefficient
of $s^n$ and ends with the constant term. Include zero coefficients for missing
intermediate powers. Both arrays must be nonempty and contain finite numbers.
The first denominator coefficient must be nonzero.

## Basic transfer function example

The [basic example](examples/basic_transfer_function.json) contains only the
required `system` object.

```json
{
  "system": {
    "name": "Basic Transfer Function",
    "numerator": [1.0],
    "denominator": [1.0, 3.0, 2.0]
  }
}
```

$$
G(s) = \frac{1}{s^2 + 3s + 2} = \frac{1}{(s+1)(s+2)}.
$$

The executable prints the system name, poles ($-1$ and $-2$), finite zeros
(none), stability (stable), system type (0), and DC gain (0.5). This example
produces console output only.

## Frequency response format

To export a linearly spaced sweep of $G(j\omega)$, place `analysis` alongside
`system` and nest the sweep settings under `frequency_response`. The
[frequency response example](examples/frequency_response.json) evaluates
$G(s)=1/(s+1)$ at 500 frequencies from 0 to 20 rad/s, including both endpoints.

```json
{
  "system": {
    "name": "First Order Frequency Response",
    "numerator": [1.0],
    "denominator": [1.0, 1.0]
  },
  "analysis": {
    "frequency_response": {
      "enabled": true,
      "min_frequency": 0.0,
      "max_frequency": 20.0,
      "num_samples": 500,
      "output_file": "output/frequency_response.csv"
    }
  }
}
```

Omit `analysis.frequency_response` or set its `enabled` field to `false` to
skip export. A disabled block can contain just `"enabled": false`.

| Field | JSON type | Meaning |
| --- | --- | --- |
| `enabled` | Boolean | Optional. Defaults to `true` when the object is present. |
| `min_frequency` | Number | Required when enabled. Finite lower bound in rad/s, at least zero. |
| `max_frequency` | Number | Required when enabled. Finite upper bound in rad/s, greater than the lower bound. |
| `num_samples` | Integer | Required when enabled. At least two samples and within the range of `std::size_t`. |
| `output_file` | String | Optional, nonempty CSV path. Defaults to `output/frequency_response.csv`. |

The CSV columns are `frequency` (rad/s), `real`, `imaginary`, `magnitude`
(linear scale), and `phase` (radians).

## Running and plotting the examples

Build and run from the repository root so that the example's relative output
path points into the repository's `output/` directory.

```sh
make -C cpp
mkdir -p output
./cpp/simulation configs/examples/basic_transfer_function.json
./cpp/simulation configs/examples/frequency_response.json
python3 python/plotting/plot_polar_response.py
```

Relative output paths resolve from the executable's working directory.
The parent directory must exist. Export overwrites an existing CSV at the
same path. With `make -C cpp run`, the working directory is `cpp/`, so the
default output path resolves to `cpp/output/frequency_response.csv`.

The [polar plotting script](../python/plotting/plot_polar_response.py) requires
Matplotlib. It reads `output/frequency_response.csv` and saves
`output/polar_response.png`. If you choose a custom CSV path, copy the CSV
to the script's input path before plotting.

Each point represents $G(j\omega)$ in the complex plane. Its distance from
the origin gives the magnitude and its angle from the positive real axis
gives the phase. For the first-order example,

$$
|G(j\omega)| = \frac{1}{\sqrt{1+\omega^2}}, \qquad
\arg G(j\omega) = -\arctan(\omega).
$$

## C++ integration

`ConfigLoader::LoadSimulationConfig()` validates the JSON and returns a
`SimulationConfig` with a required `TransferFunctionConfig` and optional
`FrequencyResponseConfig`. The driver constructs a `TransferFunction` from
the parsed coefficients and runs the enabled analysis.

The loader uses the header-only `nlohmann/json` library. The Makefile locates
the headers through Homebrew's `nlohmann-json` formula. See the
[C++ compilation instructions](../cpp/README.md#compilation-and-execution).
