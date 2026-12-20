#include <cmath>
#include <iostream>

#include "TransferFunction.h"

namespace {

bool ExpectLimit(const char* description, const TransferFunction& system,
                 int power, double expected) {
  const double actual = system.LimitAtOriginAfterDividingBySPower(power);
  if (actual == expected || std::abs(actual - expected) < 1e-12) {
    return true;
  }
  std::cerr << description << ": expected " << expected << ", got " << actual
            << '\n';
  return false;
}

}  // namespace

int main() {
  // Both polynomials are below the tolerance but have nonzero constant terms.
  const TransferFunction scaled({2e-10, 3e-10}, {5e-10, 6e-10});
  const bool scaled_passed = ExpectLimit("Small coefficients", scaled, 0, 0.5);

  // The explicit zero terms still determine the powers of s at the origin.
  const TransferFunction scaled_with_zeros(
      {2e-10, 3e-10, 0.0, 0.0}, {5e-10, 6e-10, 0.0});
  const bool zeros_passed =
      ExpectLimit("Small coefficients with trailing zeros", scaled_with_zeros,
                  1, 0.5);
  const bool zero_polynomial_passed =
      ExpectLimit("Zero numerator", TransferFunction({0.0}, {5e-10, 0.0}),
                  2, 0.0);
  return scaled_passed && zeros_passed && zero_polynomial_passed ? 0 : 1;
}
