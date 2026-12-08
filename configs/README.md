# Configuration files

This directory holds example JSON inputs for the Computational Systems and EM
Toolkit. JSON keeps model parameters separate from C++ source in a readable,
machine-parseable format. Once connected to the executable, configuration files
can record the parameters for a run and allow users to change them without
recompiling. See the [project README](../README.md) for the broader project scope.

## Directory structure

```text
configs/
├── README.md
└── examples/
    └── basic_transfer_function.json
```

The `examples/` directory shows the intended input format. It currently
contains one transfer function example.

## Transfer function format

The root JSON object contains a `system` object with these fields.

| Field | JSON type | Meaning |
| --- | --- | --- |
| `name` | String | Descriptive label for the system. |
| `numerator` | Array of numbers | Coefficients of the numerator polynomial $N(s)$. |
| `denominator` | Array of numbers | Coefficients of the denominator polynomial $D(s)$. |

Following the C++ `TransferFunction` convention, coefficients are listed in
descending powers of $s$. An array of length $n+1$ starts with the coefficient
of $s^n$ and ends with the constant term. Include zero coefficients for missing
intermediate powers. The model is $G(s)=N(s)/D(s)$, so $D(s)$ must be a nonzero
polynomial.

## Example

The repository includes [basic_transfer_function.json](examples/basic_transfer_function.json).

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

## C++ integration and development status

[`TransferFunctionConfig` and `ConfigLoader`](../cpp/include/ConfigLoader.h)
define the configuration interface. The struct stores a system name and two
coefficient vectors of type `std::vector<double>`. The loader uses the
header-only `nlohmann/json` library to parse JSON. The
[Makefile](../cpp/Makefile) locates the headers through Homebrew's
`nlohmann-json` formula.

[`ConfigLoader.cc`](../cpp/src/ConfigLoader.cc) implements the private
`ReadJsonFile()` helper, which parses JSON syntax and reports file-open and
parse errors. The public `LoadTransferFunctionConfig()` method and the
private `ValidateTransferFunctionConfig()` helper are declared. Extracting
the fields into the struct and validating their types and coefficient values
remain to be implemented.

The `simulation` target currently omits `ConfigLoader.cc`, and
[`main.cc`](../cpp/src/main.cc) runs the lead-lag Nyquist exporter with
parameters defined in code. Connecting validated JSON parameters to
`TransferFunction` and the executable is a future integration step.
