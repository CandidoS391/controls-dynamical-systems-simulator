#ifndef CONFIG_LOADER_H_
#define CONFIG_LOADER_H_

#include <string>
#include <vector>
#include <nlohmann/json_fwd.hpp>
#include <cmath>
#include <optional>
#include <variant>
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

enum class CompensationType { kGainFactor, kLead, kLag, kLeadLag };
enum class FrequencySpacing { kLinear, kLogarithmic };

struct FixedGainConfig {
  double gain;
};

// The resonant peak search uses the design's max_frequency and num_samples.
struct GainSearchConfig {
  double desired_peak;
  double min_gain;
  double max_gain;
  double tolerance;
  std::size_t max_iterations;
};

struct PoleZeroConfig {
  double zero;
  double pole;
};

struct SingleStageConfig {
  double gain;
  PoleZeroConfig stage;
};

struct LeadLagConfig {
  double gain;
  PoleZeroConfig lead;
  PoleZeroConfig lag;
};

// Each network holds only the parameters for its selected compensation mode.
struct CompensatorConfig {
  std::string name;
  std::variant<FixedGainConfig, GainSearchConfig, SingleStageConfig,
               LeadLagConfig> parameters;
};

struct NyquistDesignConfig {
  bool enabled = true;
  CompensationType compensation_type = CompensationType::kGainFactor;
  double min_frequency = 0.0;
  double max_frequency = 0.0;
  std::size_t num_samples = 0;
  FrequencySpacing frequency_spacing = FrequencySpacing::kLinear;
  std::string output_file;
  std::vector<CompensatorConfig> compensators;
};

// Polynomials for (A_1 + k A_2) / (A_3 + k A_4).
struct SensitivityPolynomials {
  std::vector<double> a_1;
  std::vector<double> a_2;
  std::vector<double> a_3;
  std::vector<double> a_4;
};

// An omitted path is held fixed while varying the shared parameter.
struct FeedbackParameterSensitivityConfig {
  bool enabled = true;
  double k_parameter = 0.0;
  std::optional<SensitivityPolynomials> forward_path;
  std::optional<SensitivityPolynomials> feedback_path;
};

// The top-level system supplies the forward path for this analysis.
struct FeedbackSystemConfig {
  bool enabled = true;
  TransferFunctionConfig feedback_path;
  TransferFunctionConfig desired_transfer_function;
  std::optional<FeedbackParameterSensitivityConfig> parameter_sensitivity;
};

// Independent model T(s, k) = (A_1 + k A_2) / (A_3 + k A_4).
struct SensitivityConfig {
  bool enabled = true;
  double k_parameter = 0.0;
  std::vector<double> a_1;
  std::vector<double> a_2;
  std::vector<double> a_3;
  std::vector<double> a_4;
};

struct PerformanceCsvSource {
  std::string input_file;
  std::string time_column;
  std::string response_column;
};

// Both source formats are loaded into the same pair of sample vectors.
struct PerformanceConfig {
  bool enabled = true;
  std::vector<double> time_values;
  std::vector<double> response_values;
  double settling_tolerance_percent = 0.0;
  std::optional<PerformanceCsvSource> csv_source;
  std::optional<std::string> response_output_file;
  std::optional<std::string> metrics_output_file;
};

// Each optional analysis can be omitted or explicitly disabled.
struct SimulationConfig {
    TransferFunctionConfig system;
    std::optional<FrequencyResponseConfig> frequency_response;
    std::optional<NyquistConfig> nyquist;
    std::optional<NyquistDesignConfig> nyquist_design;
    std::optional<FeedbackSystemConfig> feedback_system;
    std::optional<SensitivityConfig> sensitivity;
    std::optional<PerformanceConfig> performance;
};

class ConfigLoader {
  private:
    // Parse the JSON document and report file-open or syntax errors.
    static nlohmann::json ReadJsonFile(const std::string& filename);
    // Check for a nonempty name and nonempty, finite coefficient arrays.
    // The leading denominator coefficient must also be nonzero.
    static void ValidateTransferFunctionConfig(const TransferFunctionConfig& config);
    // Parse a transfer function object. A supplied default makes its name optional.
    static TransferFunctionConfig ParseTransferFunctionConfig(
        const nlohmann::json& data, const char* default_name = nullptr);
    // Read the frequency response settings and apply defaults where supported.
    static FrequencyResponseConfig ParseFrequencyResponseConfig(const nlohmann::json& analysis);
    // Check the frequency bounds, sample count, and output path.
    static void ValidateFrequencyResponseConfig(const FrequencyResponseConfig& config);
    // Read the Nyquist settings and validate enabled analyses.
    static NyquistConfig ParseNyquistConfig(const nlohmann::json& analysis);
    static void ValidateNyquistConfig(const NyquistConfig& config);
    // Validate the shared sweep and each named network in input order.
    static NyquistDesignConfig ParseNyquistDesignConfig(
        const nlohmann::json& analysis);
    // Read both auxiliary transfer functions for an enabled feedback analysis.
    static FeedbackSystemConfig ParseFeedbackSystemConfig(
        const nlohmann::json& analysis, const TransferFunctionConfig& system);
    // Validate the independent model at the specified nominal parameter.
    static SensitivityConfig ParseSensitivityConfig(
        const nlohmann::json& analysis);
    // Read and validate an inline or CSV time-domain response.
    static PerformanceConfig ParsePerformanceConfig(
        const nlohmann::json& analysis);
  public:
    // Extract the name, numerator, and denominator from the JSON system object.
    static TransferFunctionConfig LoadTransferFunctionConfig(const std::string& filename);
    // Load the required system and optional analysis settings from a file.
    static SimulationConfig LoadSimulationConfig(const std::string& filename);
};

#endif
