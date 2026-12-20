#include <nlohmann/json.hpp>
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <limits>
#include <utility>

#include "ConfigLoader.h"
#include "SensitivityAnalysis.h"

namespace {

std::vector<double> ReadCoefficients(const nlohmann::json& data,
                                     const char* key) {
  const auto& array = data.at(key);
  if (!array.is_array()) {
    throw std::invalid_argument(std::string(key) + " must be an array.");
  }

  std::vector<double> coefficients;
  coefficients.reserve(array.size());
  for (const auto& value : array) {
    if (!value.is_number()) {
      throw std::invalid_argument(std::string(key) +
                                  " coefficients must be numbers.");
    }
    coefficients.push_back(value.get<double>());
  }
  return coefficients;
}

}  // namespace

nlohmann::json ConfigLoader::ReadJsonFile(const std::string& filename) {
  // Check that the configuration file opens before passing it to the parser.
  std::ifstream file(filename);

  if (!file.is_open()) {
    throw std::runtime_error("Unable to open configuration file: " + filename);
  }

  try {
    return nlohmann::json::parse(file);
  } catch (const nlohmann::json::parse_error& error) {
    // Include the filename and the parser's diagnostic in the error message.
    throw std::runtime_error( "Invalid JSON in configuration file " + filename + ": " + error.what());
  }
}

TransferFunctionConfig ConfigLoader::ParseTransferFunctionConfig(
    const nlohmann::json& data, const char* default_name) {
  if (!data.is_object()) {
    throw std::invalid_argument("Transfer function must be an object.");
  }

  TransferFunctionConfig config;

  // Convert the JSON fields to C++ types, preserving the coefficient order.
  config.name = default_name ? data.value("name", std::string(default_name))
                             : data.at("name").get<std::string>();
  config.numerator = ReadCoefficients(data, "numerator");
  config.denominator = ReadCoefficients(data, "denominator");

  ValidateTransferFunctionConfig(config);

  return config;
}

TransferFunctionConfig ConfigLoader::LoadTransferFunctionConfig(
    const std::string& filename) {

    const auto json_data = ReadJsonFile(filename);
    return ParseTransferFunctionConfig(json_data.at("system"));
}

void ConfigLoader::ValidateTransferFunctionConfig(
    const TransferFunctionConfig& config) {

    if (config.name.empty()) {
        throw std::invalid_argument(
            "System name cannot be empty.");
    }

    if (config.numerator.empty()) {
        throw std::invalid_argument(
            "Numerator cannot be empty.");
    }

    if (config.denominator.empty()) {
        throw std::invalid_argument(
            "Denominator cannot be empty.");
    }

    for (double coefficient : config.numerator) {
        if (!std::isfinite(coefficient)) {
            throw std::invalid_argument(
                "Numerator coefficients must be finite.");
        }
    }

    for (double coefficient : config.denominator) {
        if (!std::isfinite(coefficient)) {
            throw std::invalid_argument(
                "Denominator coefficients must be finite.");
        }
    }

    if (config.denominator.front() == 0.0) {
        throw std::invalid_argument(
            "Leading denominator coefficient cannot be zero.");
    }
}


FrequencyResponseConfig ConfigLoader::ParseFrequencyResponseConfig(
    const nlohmann::json& analysis) {

    const auto& data = analysis.at("frequency_response");

    if (!data.is_object()) {
        throw std::invalid_argument(
            "Frequency response configuration must be an object.");
    }

    FrequencyResponseConfig config{};

    // An analysis block is enabled by default. A disabled block can omit
    // the sweep and output settings.
    config.enabled = data.value("enabled", true);

    if (!config.enabled) {
        return config;
    }

    config.min_frequency = data.at("min_frequency").get<double>();
    config.max_frequency = data.at("max_frequency").get<double>();

    const auto& samples = data.at("num_samples");

    if (!samples.is_number_integer()) {
        throw std::invalid_argument(
            "Number of frequency samples must be an integer.");
    }

    // Reject negative signed counts before converting to an unsigned type.
    if (!samples.is_number_unsigned() &&
        samples.get<long long>() < 2) {
        throw std::invalid_argument(
            "Number of frequency samples must be at least 2.");
    }

    const auto sample_count = samples.get<unsigned long long>();

    // Check that the count fits in std::size_t before narrowing it.
    if (sample_count > std::numeric_limits<std::size_t>::max()) {
        throw std::invalid_argument(
            "Number of frequency samples exceeds the supported range.");
    }

    config.num_samples = static_cast<std::size_t>(sample_count);

    config.output_file = data.value(
        "output_file", std::string("output/frequency_response.csv"));

    ValidateFrequencyResponseConfig(config);

    return config;
}

void ConfigLoader::ValidateFrequencyResponseConfig(
    const FrequencyResponseConfig& config) {

    if (!std::isfinite(config.min_frequency) ||
        !std::isfinite(config.max_frequency)) {
        throw std::invalid_argument(
            "Frequency limits must be finite.");
    }

    if (config.min_frequency < 0.0) {
        throw std::invalid_argument(
            "Minimum frequency cannot be negative.");
    }

    if (config.max_frequency <= config.min_frequency) {
        throw std::invalid_argument(
            "Maximum frequency must exceed minimum frequency.");
    }

    if (config.num_samples < 2) {
        throw std::invalid_argument(
            "Number of frequency samples must be at least 2.");
    }

    if (config.output_file.empty()) {
        throw std::invalid_argument(
            "Frequency response output path cannot be empty.");
    }
}

NyquistConfig ConfigLoader::ParseNyquistConfig(const nlohmann::json& analysis) {
  const auto& data = analysis.at("nyquist");
  if (!data.is_object()) {
    throw std::invalid_argument("Nyquist configuration must be an object.");
  }

  NyquistConfig config;
  config.enabled = data.value("enabled", true);
  if (!config.enabled) {
    return config;
  }

  config.max_frequency = data.at("max_frequency").get<double>();
  const auto& samples = data.at("num_samples");
  if (!samples.is_number_integer()) {
    throw std::invalid_argument("Nyquist num_samples must be an integer.");
  }
  // Reject negative counts before converting to an unsigned size.
  if (!samples.is_number_unsigned() && samples.get<long long>() < 0) {
    throw std::invalid_argument("Nyquist num_samples must be at least 3.");
  }
  const auto count = samples.get<unsigned long long>();
  if (count > std::numeric_limits<std::size_t>::max()) {
    throw std::invalid_argument("Nyquist num_samples exceeds the supported range.");
  }
  config.num_samples = static_cast<std::size_t>(count);
  config.indentation_radius =
      data.value("indentation_radius", config.indentation_radius);
  config.output_file = data.value("output_file", config.output_file);
  config.metrics_file = data.value("metrics_file", config.metrics_file);

  ValidateNyquistConfig(config);
  return config;
}

void ConfigLoader::ValidateNyquistConfig(const NyquistConfig& config) {
  if (!std::isfinite(config.max_frequency) || config.max_frequency <= 0.0) {
    throw std::invalid_argument(
        "Nyquist max_frequency must be finite and positive.");
  }
  if (config.num_samples < 3) {
    throw std::invalid_argument("Nyquist num_samples must be at least 3.");
  }
  if (!std::isfinite(config.indentation_radius) ||
      config.indentation_radius < 0.0 ||
      config.indentation_radius >= config.max_frequency) {
    throw std::invalid_argument(
        "Nyquist indentation_radius must be finite, nonnegative, and "
        "less than max_frequency.");
  }
  if (config.output_file.empty() || config.metrics_file.empty()) {
    throw std::invalid_argument("Nyquist output paths cannot be empty.");
  }
  // Compare paths even when the output files have yet to be created.
  if (std::filesystem::path(config.output_file).lexically_normal() ==
      std::filesystem::path(config.metrics_file).lexically_normal()) {
    throw std::invalid_argument(
        "Nyquist output_file and metrics_file must be different.");
  }
}

namespace {

std::string ReadNonemptyString(const nlohmann::json& data, const char* key) {
  const auto& value = data.at(key);
  if (!value.is_string() ||
      value.get_ref<const std::string&>().find_first_not_of(" \t\r\n") ==
          std::string::npos) {
    throw std::invalid_argument(std::string(key) + " must be a nonempty string.");
  }
  return value.get<std::string>();
}

double ReadFiniteNumber(const nlohmann::json& data, const char* key) {
  const auto& value = data.at(key);
  if (!value.is_number() || !std::isfinite(value.get<double>())) {
    throw std::invalid_argument(std::string(key) + " must be a finite number.");
  }
  return value.get<double>();
}

double ReadPositiveNumber(const nlohmann::json& data, const char* key) {
  const double value = ReadFiniteNumber(data, key);
  if (value <= 0.0) {
    throw std::invalid_argument(std::string(key) + " must be positive.");
  }
  return value;
}

std::size_t ReadCount(const nlohmann::json& data, const char* key,
                      std::size_t minimum) {
  const auto& value = data.at(key);
  // Check the sign before converting to avoid wrapping a negative count.
  if (!value.is_number_integer() ||
      (!value.is_number_unsigned() && value.get<long long>() < 0) ||
      value.get<unsigned long long>() < minimum) {
    throw std::invalid_argument(std::string(key) + " must be an integer >= " +
                                std::to_string(minimum) + ".");
  }
  const auto count = value.get<unsigned long long>();
  if (count > std::numeric_limits<std::size_t>::max()) {
    throw std::invalid_argument(std::string(key) + " exceeds the supported range.");
  }
  return static_cast<std::size_t>(count);
}

CompensationType ParseCompensationType(const std::string& type) {
  if (type == "gain_factor") return CompensationType::kGainFactor;
  if (type == "lead") return CompensationType::kLead;
  if (type == "lag") return CompensationType::kLag;
  if (type == "lead_lag") return CompensationType::kLeadLag;
  throw std::invalid_argument("Unsupported compensation_type: " + type);
}

// Single-stage networks and the two halves of a lead-lag network share
// the same pole and zero ordering rules.
PoleZeroConfig ReadStage(const nlohmann::json& data, CompensationType type,
                         const char* zero_key, const char* pole_key) {
  const double zero = ReadPositiveNumber(data, zero_key);
  const double pole = ReadPositiveNumber(data, pole_key);
  if (type == CompensationType::kLead && pole <= zero) {
    throw std::invalid_argument("Lead pole must exceed lead zero.");
  }
  if (type == CompensationType::kLag && zero <= pole) {
    throw std::invalid_argument("Lag zero must exceed lag pole.");
  }
  return {zero, pole};
}

CompensatorConfig ParseCompensator(const nlohmann::json& data,
                                   CompensationType type) {
  if (!data.is_object()) {
    throw std::invalid_argument("Each compensator must be an object.");
  }
  const auto name = ReadNonemptyString(data, "name");
  if (type == CompensationType::kGainFactor) {
    if (data.contains("gain")) {
      if (data.contains("desired_peak") || data.contains("min_gain") ||
          data.contains("max_gain") || data.contains("tolerance") ||
          data.contains("max_iterations")) {
        throw std::invalid_argument("Fixed gain and gain search are exclusive.");
      }
      return {name, FixedGainConfig{ReadPositiveNumber(data, "gain")}};
    }

    GainSearchConfig search{ReadPositiveNumber(data, "desired_peak"),
                            ReadPositiveNumber(data, "min_gain"),
                            ReadPositiveNumber(data, "max_gain"),
                            ReadPositiveNumber(data, "tolerance"),
                            ReadCount(data, "max_iterations", 1)};
    if (search.max_gain <= search.min_gain) {
      throw std::invalid_argument("max_gain must exceed min_gain.");
    }
    return {name, search};
  }

  const double gain = ReadPositiveNumber(data, "gain");
  if (type == CompensationType::kLeadLag) {
    const auto lead = ReadStage(data, CompensationType::kLead, "lead_zero",
                                "lead_pole");
    const auto lag = ReadStage(data, CompensationType::kLag, "lag_zero",
                               "lag_pole");
    return {name, LeadLagConfig{gain, lead, lag}};
  }
  return {name, SingleStageConfig{gain, ReadStage(data, type, "zero", "pole")}};
}

}  // namespace

NyquistDesignConfig ConfigLoader::ParseNyquistDesignConfig(
    const nlohmann::json& analysis) {
  const auto& data = analysis.at("nyquist_design");
  if (!data.is_object()) {
    throw std::invalid_argument("nyquist_design must be an object.");
  }
  NyquistDesignConfig config;
  config.enabled = data.value("enabled", true);
  if (!config.enabled) {
    return config;
  }

  config.compensation_type =
      ParseCompensationType(ReadNonemptyString(data, "compensation_type"));
  config.min_frequency = ReadFiniteNumber(data, "min_frequency");
  config.max_frequency = ReadFiniteNumber(data, "max_frequency");
  if (config.min_frequency < 0 || config.max_frequency <= config.min_frequency) {
    throw std::invalid_argument("Require 0 <= min_frequency < max_frequency.");
  }
  const auto spacing = ReadNonemptyString(data, "frequency_spacing");
  if (spacing == "logarithmic") {
    config.frequency_spacing = FrequencySpacing::kLogarithmic;
    if (config.min_frequency == 0) {
      throw std::invalid_argument("Logarithmic sweeps require min_frequency > 0.");
    }
  } else if (spacing != "linear") {
    throw std::invalid_argument("Unsupported frequency_spacing: " + spacing);
  }

  // CalculateResonantPeak requires more than two samples.
  config.num_samples = ReadCount(
      data, "num_samples",
      config.compensation_type == CompensationType::kGainFactor ? 3 : 2);
  config.output_file = ReadNonemptyString(data, "output_file");
  const auto& networks = data.at("compensators");
  if (!networks.is_array() || networks.empty()) {
    throw std::invalid_argument("compensators must be a nonempty array.");
  }
  for (const auto& network : networks) {
    config.compensators.push_back(
        ParseCompensator(network, config.compensation_type));
  }
  return config;
}

namespace {

bool HasFiniteCoefficients(const std::vector<double>& coefficients) {
  return std::all_of(coefficients.begin(), coefficients.end(),
                     [](double coefficient) {
                       return std::isfinite(coefficient);
                     });
}

SensitivityPolynomials ReadSensitivityPolynomials(const nlohmann::json& data) {
  if (!data.is_object()) {
    throw std::invalid_argument("Sensitivity model must be an object.");
  }
  const auto read_polynomial = [&data](const char* key) {
    auto coefficients = ReadCoefficients(data, key);
    if (coefficients.empty() || !HasFiniteCoefficients(coefficients)) {
      throw std::invalid_argument(std::string(key) +
                                  " must be a nonempty array of finite numbers.");
    }
    return coefficients;
  };
  return {read_polynomial("a_1"), read_polynomial("a_2"),
          read_polynomial("a_3"), read_polynomial("a_4")};
}

TransferFunction ValidateNominalModel(const SensitivityPolynomials& model,
                                      double k_parameter) {
  const SensitivityAnalysis analysis(model.a_1, model.a_2, model.a_3,
                                     model.a_4, k_parameter);
  TransferFunction nominal = analysis.GetNominalTransferFunction();
  if (!HasFiniteCoefficients(nominal.GetDenominator()) ||
      !HasFiniteCoefficients(nominal.GetNumerator())) {
    throw std::invalid_argument("Nominal coefficients must be finite.");
  }
  return nominal;
}

struct PolynomialProductTerm {
  long double value = 0.0L;
  long double magnitude_sum = 0.0L;
};

// Use constant-term-first products so different degrees align naturally.
// Keep small coefficients intact for the algebraic comparison.
std::vector<PolynomialProductTerm> CrossProduct(
    const std::vector<double>& lhs, const std::vector<double>& rhs) {
  std::vector<PolynomialProductTerm> product(lhs.size() + rhs.size() - 1);
  for (std::size_t i = 0; i < lhs.size(); ++i) {
    for (std::size_t j = 0; j < rhs.size(); ++j) {
      const double left = lhs[lhs.size() - 1 - i];
      const double right = rhs[rhs.size() - 1 - j];
      const long double value = static_cast<long double>(left) * right;
      if (value == 0.0L && left != 0.0 && right != 0.0) {
        throw std::invalid_argument("Nominal path comparison underflowed.");
      }
      product[i + j].value += value;
      product[i + j].magnitude_sum += std::abs(value);
    }
  }
  return product;
}

bool HasEquivalentTransferFunction(const TransferFunction& lhs,
                                    const TransferFunction& rhs) {
  auto left = CrossProduct(lhs.GetNumerator(), rhs.GetDenominator());
  auto right = CrossProduct(rhs.GetNumerator(), lhs.GetDenominator());
  const auto size = std::max(left.size(), right.size());
  left.resize(size);
  right.resize(size);
  // Scale the tolerance by the terms contributing to each coefficient.
  constexpr long double kRelativeTolerance =
      64.0L * std::numeric_limits<double>::epsilon();
  for (std::size_t i = 0; i < size; ++i) {
    const long double scale =
        std::max(left[i].magnitude_sum, right[i].magnitude_sum);
    const long double difference = std::abs(left[i].value - right[i].value);
    if (!std::isfinite(scale) || !std::isfinite(difference)) {
      throw std::invalid_argument("Nominal path comparison overflowed.");
    }
    if (difference > kRelativeTolerance * scale) {
      return false;
    }
  }
  return true;
}

FeedbackParameterSensitivityConfig ReadFeedbackParameterSensitivity(
    const nlohmann::json& data, const TransferFunctionConfig& forward,
    const TransferFunctionConfig& feedback) {
  const std::string context = "analysis.feedback_system.parameter_sensitivity";
  if (!data.is_object()) {
    throw std::invalid_argument(context + " must be an object.");
  }
  if (data.contains("enabled") && !data.at("enabled").is_boolean()) {
    throw std::invalid_argument(context + ".enabled must be a boolean.");
  }
  FeedbackParameterSensitivityConfig config;
  config.enabled = data.value("enabled", true);
  if (!config.enabled) {
    return config;
  }

  try {
    config.k_parameter = ReadFiniteNumber(data, "k_parameter");
  } catch (const nlohmann::json::exception& error) {
    throw std::invalid_argument(context + ": " + error.what());
  } catch (const std::invalid_argument& error) {
    throw std::invalid_argument(context + ": " + error.what());
  }
  if (!data.contains("forward_path") && !data.contains("feedback_path")) {
    throw std::invalid_argument(context +
        " requires forward_path, feedback_path, or both.");
  }

  const auto read_path = [&](const char* key,
                             const TransferFunctionConfig& configured) {
    try {
      const auto& path = data.at(key);
      if (path.contains("k_parameter")) {
        throw std::invalid_argument(
            "Specify k_parameter once in the parameter_sensitivity block.");
      }
      auto model = ReadSensitivityPolynomials(path);
      const auto nominal = ValidateNominalModel(model, config.k_parameter);
      const TransferFunction actual(configured.numerator, configured.denominator);
      if (!HasEquivalentTransferFunction(nominal, actual)) {
        throw std::invalid_argument(
            "Nominal model does not match the configured path at k_parameter.");
      }
      return model;
    } catch (const nlohmann::json::exception& error) {
      throw std::invalid_argument(context + "." + key + ": " + error.what());
    } catch (const std::invalid_argument& error) {
      throw std::invalid_argument(context + "." + key + ": " + error.what());
    }
  };
  if (data.contains("forward_path")) {
    config.forward_path = read_path("forward_path", forward);
  }
  if (data.contains("feedback_path")) {
    config.feedback_path = read_path("feedback_path", feedback);
  }
  return config;
}

}  // namespace

FeedbackSystemConfig ConfigLoader::ParseFeedbackSystemConfig(
    const nlohmann::json& analysis, const TransferFunctionConfig& system) {
  const auto& data = analysis.at("feedback_system");
  if (!data.is_object()) {
    throw std::invalid_argument("feedback_system must be an object.");
  }

  FeedbackSystemConfig config;
  const auto enabled = data.find("enabled");
  if (enabled != data.end()) {
    if (!enabled->is_boolean()) {
      throw std::invalid_argument("feedback_system.enabled must be a boolean.");
    }
    config.enabled = enabled->get<bool>();
  }
  if (!config.enabled) {
    return config;
  }

  // Give unnamed paths a name and identify their location in validation errors.
  const auto parse_path = [&data](const char* key) {
    const std::string context = std::string("feedback_system.") + key + ": ";
    try {
      return ParseTransferFunctionConfig(data.at(key), key);
    } catch (const nlohmann::json::exception& error) {
      throw std::invalid_argument(context + error.what());
    } catch (const std::invalid_argument& error) {
      throw std::invalid_argument(context + error.what());
    }
  };
  config.feedback_path = parse_path("feedback_path");
  config.desired_transfer_function = parse_path("desired_transfer_function");
  if (data.contains("parameter_sensitivity")) {
    config.parameter_sensitivity = ReadFeedbackParameterSensitivity(
        data.at("parameter_sensitivity"), system, config.feedback_path);
  }
  return config;
}

SensitivityConfig ConfigLoader::ParseSensitivityConfig(
    const nlohmann::json& analysis) {
  const auto& data = analysis.at("sensitivity");
  if (!data.is_object()) {
    throw std::invalid_argument("sensitivity must be an object.");
  }

  SensitivityConfig config;
  if (data.contains("enabled") && !data.at("enabled").is_boolean()) {
    throw std::invalid_argument("sensitivity.enabled must be a boolean.");
  }
  config.enabled = data.value("enabled", true);
  if (!config.enabled) {
    return config;
  }

  try {
    config.k_parameter = ReadFiniteNumber(data, "k_parameter");
    auto polynomials = ReadSensitivityPolynomials(data);
    ValidateNominalModel(polynomials, config.k_parameter);
    config.a_1 = std::move(polynomials.a_1);
    config.a_2 = std::move(polynomials.a_2);
    config.a_3 = std::move(polynomials.a_3);
    config.a_4 = std::move(polynomials.a_4);
  } catch (const nlohmann::json::exception& error) {
    throw std::invalid_argument(std::string("analysis.sensitivity: ") +
                                error.what());
  } catch (const std::invalid_argument& error) {
    throw std::invalid_argument(std::string("analysis.sensitivity: ") +
                                error.what());
  }
  return config;
}

SimulationConfig ConfigLoader::LoadSimulationConfig(
    const std::string& filename) {

    const nlohmann::json json_data = ReadJsonFile(filename);

    SimulationConfig config;

    config.system = ParseTransferFunctionConfig(json_data.at("system"));

    // A system-only file is valid. Parse each analysis independently.
    if (json_data.contains("analysis")) {
        const auto& analysis = json_data.at("analysis");

        if (!analysis.is_object()) {
            throw std::invalid_argument(
                "Analysis configuration must be an object.");
        }

        if (analysis.contains("frequency_response")) {
            config.frequency_response =
                ParseFrequencyResponseConfig(analysis);
        }
        if (analysis.contains("nyquist")) {
            config.nyquist = ParseNyquistConfig(analysis);
        }
        if (analysis.contains("nyquist_design")) {
            config.nyquist_design = ParseNyquistDesignConfig(analysis);
        }
        if (analysis.contains("feedback_system")) {
            config.feedback_system = ParseFeedbackSystemConfig(analysis, config.system);
        }
        if (analysis.contains("sensitivity")) {
            config.sensitivity = ParseSensitivityConfig(analysis);
        }
    }

    return config;
}
