#ifndef CONFIG_LOADER_H_
#define CONFIG_LOADER_H_

#include <string>
#include <vector>
#include <nlohmann/json_fwd.hpp>
#include <cmath>

// Store the system name and coefficients for G(s) = N(s) / D(s).
struct TransferFunctionConfig {
  std::string name;
  // Both polynomials list coefficients in descending powers of s.
  std::vector<double> numerator;
  std::vector<double> denominator;
};

class ConfigLoader {
  private:
    // Parse the JSON document and report file-open or syntax errors.
    static nlohmann::json ReadJsonFile(const std::string& filename);
    // Check for a nonempty name and nonempty, finite coefficient arrays.
    // The leading denominator coefficient must also be nonzero.
    static void ValidateTransferFunctionConfig(const TransferFunctionConfig& config);

  public:
    // Extract the name, numerator, and denominator from the JSON system object.
    static TransferFunctionConfig LoadTransferFunctionConfig(const std::string& filename);
};

#endif
