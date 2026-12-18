#ifndef CONFIG_LOADER_H_
#define CONFIG_LOADER_H_

#include <string>
#include <vector>
#include <nlohmann/json_fwd.hpp>
#include <cmath>
#include <optional>
#include <cstddef>

// Store the system name and coefficients for G(s) = N(s) / D(s).
struct TransferFunctionConfig {
  std::string name;
  // Both polynomials list coefficients in descending powers of s.
  std::vector<double> numerator;
  std::vector<double> denominator;
};

// Store the frequency sweep and CSV output settings.
// The sweep settings are required only when the analysis is enabled.
struct FrequencyResponseConfig {
    bool enabled = true;
    double min_frequency;
    double max_frequency;
    std::size_t num_samples;
    std::string output_file = "output/frequency_response.csv";
};

// Store the Nyquist contour parameters and separate CSV destinations.
struct NyquistConfig {
  bool enabled = true;
  double max_frequency = 0.0;
  std::size_t num_samples = 0;
  double indentation_radius = 0.0;
  std::string output_file = "output/nyquist_data.csv";
  std::string metrics_file = "output/nyquist_metrics.csv";
};

// Each optional analysis can be omitted or explicitly disabled.
struct SimulationConfig {
    TransferFunctionConfig system;
    std::optional<FrequencyResponseConfig> frequency_response;
    std::optional<NyquistConfig> nyquist;
};

class ConfigLoader {
  private:
    // Parse the JSON document and report file-open or syntax errors.
    static nlohmann::json ReadJsonFile(const std::string& filename);
    // Check for a nonempty name and nonempty, finite coefficient arrays.
    // The leading denominator coefficient must also be nonzero.
    static void ValidateTransferFunctionConfig(const TransferFunctionConfig& config);
    // Extract and validate the system from an already parsed JSON document.
    static TransferFunctionConfig ParseTransferFunctionConfig(const nlohmann::json& json_data);
    // Read the frequency response settings and apply defaults where supported.
    static FrequencyResponseConfig ParseFrequencyResponseConfig(const nlohmann::json& analysis);
    // Check the frequency bounds, sample count, and output path.
    static void ValidateFrequencyResponseConfig(const FrequencyResponseConfig& config);
    // Read the Nyquist settings and validate enabled analyses.
    static NyquistConfig ParseNyquistConfig(const nlohmann::json& analysis);
    static void ValidateNyquistConfig(const NyquistConfig& config);
  public:
    // Extract the name, numerator, and denominator from the JSON system object.
    static TransferFunctionConfig LoadTransferFunctionConfig(const std::string& filename);
    // Load the required system and optional analysis settings from a file.
    static SimulationConfig LoadSimulationConfig(const std::string& filename);
};

#endif
