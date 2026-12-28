#include <nlohmann/json.hpp>
#include <algorithm>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <limits>
#include <string_view>
#include <system_error>
#include <utility>

#include "ConfigLoader.h"
#include "SensitivityAnalysis.h"

namespace {

std::vector<double> ReadNumericArray(const nlohmann::json& data,
                                     const char* key,
                                     const char* element_name) {
  const auto& array = data.at(key);
  if (!array.is_array()) {
    throw std::invalid_argument(std::string(key) + " must be an array.");
  }

  std::vector<double> values;
  values.reserve(array.size());
  for (const auto& value : array) {
    if (!value.is_number()) {
      throw std::invalid_argument(std::string(key) + " " + element_name +
                                  " must be numbers.");
    }
    values.push_back(value.get<double>());
  }
  return values;
}

std::vector<double> ReadCoefficients(const nlohmann::json& data,
                                     const char* key) {
  return ReadNumericArray(data, key, "coefficients");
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

bool AllFinite(const std::vector<double>& values) {
  return std::all_of(values.begin(), values.end(),
                     [](double value) { return std::isfinite(value); });
}

SensitivityPolynomials ReadSensitivityPolynomials(const nlohmann::json& data) {
  if (!data.is_object()) {
    throw std::invalid_argument("Sensitivity model must be an object.");
  }
  const auto read_polynomial = [&data](const char* key) {
    auto coefficients = ReadCoefficients(data, key);
    if (coefficients.empty() || !AllFinite(coefficients)) {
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
  if (!AllFinite(nominal.GetDenominator()) ||
      !AllFinite(nominal.GetNumerator())) {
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

namespace {

std::string_view TrimCsvField(std::string_view value) {
  constexpr std::string_view kWhitespace = " \t\r";
  const auto first = value.find_first_not_of(kWhitespace);
  if (first == std::string_view::npos) {
    return {};
  }
  return value.substr(first, value.find_last_not_of(kWhitespace) - first + 1);
}

std::vector<std::string> ReadCsvRow(std::string_view row) {
  std::vector<std::string> fields;
  for (;;) {
    row = TrimCsvField(row);
    if (!row.empty() && row.front() == '"') {
      row.remove_prefix(1);
      std::string field;
      bool closed = false;
      while (!row.empty()) {
        const char character = row.front();
        row.remove_prefix(1);
        if (character == '"') {
          if (row.empty() || row.front() != '"') {
            closed = true;
            break;
          }
          row.remove_prefix(1);
        }
        field.push_back(character);
      }
      row = TrimCsvField(row);
      if (!closed || (!row.empty() && row.front() != ',')) {
        throw std::invalid_argument("Malformed quoted CSV field.");
      }
      fields.emplace_back(TrimCsvField(field));
    } else {
      const auto field = row.substr(0, row.find(','));
      if (field.find('"') != std::string_view::npos) {
        throw std::invalid_argument("Unexpected quote in CSV field.");
      }
      fields.emplace_back(TrimCsvField(field));
      row.remove_prefix(field.size());
    }
    if (row.empty()) {
      return fields;
    }
    row.remove_prefix(1);  // Skip the comma, retaining a trailing empty field.
  }
}

std::size_t FindCsvColumn(const std::vector<std::string>& header,
                          const std::string& name) {
  const auto column = std::find(header.begin(), header.end(), TrimCsvField(name));
  if (column == header.end()) {
    throw std::invalid_argument("Missing CSV column: " + name);
  }
  if (std::find(column + 1, header.end(), *column) != header.end()) {
    throw std::invalid_argument("Ambiguous CSV column: " + name);
  }
  return static_cast<std::size_t>(column - header.begin());
}

double ParseCsvSample(const std::string& field, const std::string& column) {
  const char* const begin = field.c_str();
  char* end = nullptr;
  const double value = std::strtod(begin, &end);
  if (end == begin || end != begin + field.size()) {
    throw std::invalid_argument("Invalid numeric value in CSV column: " + column);
  }
  if (!std::isfinite(value)) {
    throw std::invalid_argument("Nonfinite value in CSV column: " + column);
  }
  return value;
}

void LoadPerformanceCsv(const PerformanceCsvSource& source,
                        PerformanceConfig& config) {
  std::error_code status_error;
  if (std::filesystem::is_directory(source.input_file, status_error)) {
    throw std::invalid_argument("Unable to read CSV file (path is a directory): " +
                                source.input_file);
  }
  std::ifstream input(source.input_file);
  if (!input.is_open()) {
    throw std::invalid_argument("Unable to open CSV file: " + source.input_file);
  }
  std::string line;
  std::size_t line_number = 0;
  std::size_t num_columns = 0;
  std::size_t time_column = 0;
  std::size_t response_column = 0;
  while (std::getline(input, line)) {
    ++line_number;
    std::string_view row(line);
    constexpr std::string_view kUtf8Bom = "\xef\xbb\xbf";
    if (line_number == 1 && row.substr(0, kUtf8Bom.size()) == kUtf8Bom) {
      row.remove_prefix(kUtf8Bom.size());
    }
    if (TrimCsvField(row).empty()) {
      continue;
    }

    try {
      const auto fields = ReadCsvRow(row);
      if (num_columns == 0) {
        time_column = FindCsvColumn(fields, source.time_column);
        response_column = FindCsvColumn(fields, source.response_column);
        num_columns = fields.size();
        continue;
      }
      if (fields.size() != num_columns) {
        throw std::invalid_argument("CSV row does not match the header width.");
      }
      const double time = ParseCsvSample(fields[time_column], source.time_column);
      const double response =
          ParseCsvSample(fields[response_column], source.response_column);
      if (!config.time_values.empty() && time <= config.time_values.back()) {
        throw std::invalid_argument("time_values must be strictly increasing.");
      }
      config.time_values.push_back(time);
      config.response_values.push_back(response);
    } catch (const std::invalid_argument& error) {
      throw std::invalid_argument(source.input_file + ":" +
                                  std::to_string(line_number) + ": " +
                                  error.what());
    }
  }
  if (input.bad() || !input.eof()) {
    throw std::invalid_argument("Unable to read CSV file: " + source.input_file);
  }
  if (config.time_values.empty()) {
    throw std::invalid_argument("CSV contains no data samples: " + source.input_file);
  }
}

bool IsSamePath(const std::string& first, const std::string& second) {
  namespace fs = std::filesystem;
  std::error_code error;
  return fs::equivalent(first, second, error) ||
         fs::weakly_canonical(fs::absolute(first)) ==
             fs::weakly_canonical(fs::absolute(second));
}

IntegrationMethod ParseIntegrationMethod(const std::string& name) {
  if (name == "euler") return IntegrationMethod::kEuler;
  if (name == "rk4") return IntegrationMethod::kRk4;
  throw std::invalid_argument("Unsupported integration method: " + name);
}

PerformanceSimulationSource ReadSimulationSource(
    const nlohmann::json& data, const PhysicalSimulationConfig& simulation) {
  const auto name = ReadNonemptyString(data, "simulation_method");
  const auto method = ParseIntegrationMethod(name);
  const auto& runs = simulation.integration_methods;
  if (std::none_of(runs.begin(), runs.end(), [method](const auto& run) {
        return run.method == method;
      })) {
    throw std::invalid_argument("simulation_method is not configured: " + name);
  }

  const auto column = ReadNonemptyString(data, "response_column");
  const auto columns = simulation.StateColumns();
  const auto it = std::find(columns.begin(), columns.end(), column);
  if (it == columns.end()) {
    throw std::invalid_argument("Invalid response_column for this model: " +
                                column);
  }
  return {method, column, static_cast<std::size_t>(it - columns.begin())};
}

}  // namespace

std::vector<std::string> PhysicalSimulationConfig::StateColumns() const {
  if (std::holds_alternative<FirstOrderDecayConfig>(model)) return {"x"};
  if (std::holds_alternative<RLCCircuitConfig>(model)) return {"q", "i"};
  return {"x", "v"};
}

PerformanceConfig ConfigLoader::ParsePerformanceConfig(
    const nlohmann::json& analysis,
    const std::optional<PhysicalSimulationConfig>& simulation) {
  const auto& data = analysis.at("performance");
  if (!data.is_object()) {
    throw std::invalid_argument("analysis.performance must be an object.");
  }
  if (data.contains("enabled") && !data.at("enabled").is_boolean()) {
    throw std::invalid_argument("analysis.performance.enabled must be a boolean.");
  }

  PerformanceConfig config;
  config.enabled = data.value("enabled", true);
  if (!config.enabled) {
    return config;
  }

  try {
    const bool has_inline = data.contains("time_values") ||
                            data.contains("response_values");
    // response_column is shared by the CSV and simulation sources.
    const bool has_csv =
        data.contains("input_file") || data.contains("time_column");
    const bool has_simulation = data.contains("simulation_method");
    if (has_inline + has_csv + has_simulation != 1 ||
        (has_inline && data.contains("response_column"))) {
      throw std::invalid_argument(
          "Choose exactly one source: inline samples, CSV input, or "
          "simulation_method with response_column.");
    }
    config.settling_tolerance_percent =
        ReadPositiveNumber(data, "settling_tolerance_percent");
    if (data.contains("response_output_file")) {
      config.response_output_file =
          ReadNonemptyString(data, "response_output_file");
    }
    if (data.contains("metrics_output_file")) {
      config.metrics_output_file =
          ReadNonemptyString(data, "metrics_output_file");
    }
    if (config.response_output_file && config.metrics_output_file &&
        IsSamePath(*config.response_output_file, *config.metrics_output_file)) {
      throw std::invalid_argument("Performance output paths must be different.");
    }
    if (has_simulation) {
      if (!simulation) {
        throw std::invalid_argument(
            "simulation_method requires a simulation block.");
      }
      config.simulation_source = ReadSimulationSource(data, *simulation);
      return config;
    }
    if (has_csv) {
      config.csv_source = PerformanceCsvSource{
          ReadNonemptyString(data, "input_file"),
          ReadNonemptyString(data, "time_column"),
          ReadNonemptyString(data, "response_column")};
      for (const auto* output : {&config.response_output_file,
                                  &config.metrics_output_file}) {
        if (*output &&
            IsSamePath(**output, config.csv_source->input_file)) {
          throw std::invalid_argument("A performance output would overwrite input_file.");
        }
      }
      LoadPerformanceCsv(*config.csv_source, config);
      return config;
    }

    config.time_values = ReadNumericArray(data, "time_values", "samples");
    config.response_values = ReadNumericArray(data, "response_values", "samples");
    if (config.time_values.empty() || config.response_values.empty() ||
        config.time_values.size() != config.response_values.size()) {
      throw std::invalid_argument(
          "time_values and response_values must be nonempty and equally long.");
    }
    if (!AllFinite(config.time_values) || !AllFinite(config.response_values)) {
      throw std::invalid_argument("All time and response samples must be finite.");
    }
    const auto unordered = std::adjacent_find(
        config.time_values.begin(), config.time_values.end(),
        [](double first, double second) { return first >= second; });
    if (unordered != config.time_values.end()) {
      throw std::invalid_argument("time_values must be strictly increasing.");
    }
  } catch (const nlohmann::json::exception& error) {
    throw std::invalid_argument(std::string("analysis.performance: ") +
                                error.what());
  } catch (const std::invalid_argument& error) {
    throw std::invalid_argument(std::string("analysis.performance: ") +
                                error.what());
  }
  return config;
}

namespace {

std::size_t CountSimulationSteps(double start, double end, double step) {
  const double duration = end - start;
  if (duration <= 0 || !std::isfinite(duration)) {
    throw std::invalid_argument(
        "Require a finite interval with end_time > start_time.");
  }
  if (step >= duration) {
    return 1;
  }
  const double count = duration / step;
  if (!std::isfinite(count)) {
    throw std::invalid_argument("Simulation step count is not representable.");
  }

  // A step smaller than the local spacing can produce repeated timestamps
  // even when adding a single step to start_time appears to advance time.
  const double resolution = std::max(std::nextafter(start, end) - start,
                                     end - std::nextafter(end, start));
  if (step < resolution) {
    throw std::invalid_argument("time_step is below the time grid resolution.");
  }

  // Bound both runtime and CSV size before converting to an integer.
  constexpr std::size_t kMaxSteps = 10000000;
  // Avoid a spurious extra row for a division such as 0.07 / 0.01.
  const double tolerance = 4 * std::numeric_limits<double>::epsilon() * count;
  const double steps = std::ceil(count - tolerance);
  if (steps > kMaxSteps) {
    throw std::invalid_argument("Simulation exceeds the limit of " +
                                std::to_string(kMaxSteps) + " steps.");
  }
  auto num_steps = static_cast<std::size_t>(steps);
  // At large time offsets the last regular sample may round to end_time.
  if (num_steps > 1 && std::fma(num_steps - 1, step, start) >= end) {
    --num_steps;
  }
  return num_steps;
}

InputSignalConfig ParseInputSignal(const nlohmann::json& data) {
  if (!data.is_object()) {
    throw std::invalid_argument("simulation.input_signal must be an object.");
  }
  const auto type = ReadNonemptyString(data, "type");
  if (type == "constant") {
    return ConstantSignalConfig{ReadFiniteNumber(data, "amplitude")};
  }
  if (type == "step") {
    return StepSignalConfig{ReadFiniteNumber(data, "amplitude"),
                            ReadFiniteNumber(data, "start_time")};
  }
  if (type == "ramp") {
    return RampSignalConfig{ReadFiniteNumber(data, "slope"),
                            ReadFiniteNumber(data, "start_time")};
  }
  if (type == "sine") {
    return SineSignalConfig{ReadFiniteNumber(data, "amplitude"),
                            ReadPositiveNumber(data, "angular_frequency")};
  }
  if (type == "impulse") {
    const double start = ReadFiniteNumber(data, "start_time");
    const double end = ReadFiniteNumber(data, "end_time");
    if (end <= start || !std::isfinite(end - start)) {
      throw std::invalid_argument("Impulse requires a positive finite pulse width.");
    }
    return ImpulseSignalConfig{ReadFiniteNumber(data, "amplitude"), start, end};
  }
  throw std::invalid_argument("Unsupported input_signal type: " + type);
}

PhysicalSimulationConfig ParsePhysicalSimulation(const nlohmann::json& data) {
  if (!data.is_object()) {
    throw std::invalid_argument("simulation must be an object.");
  }
  PhysicalSimulationConfig config;
  config.name = ReadNonemptyString(data, "name");
  const auto type = ReadNonemptyString(data, "model_type");
  const auto& parameters = data.at("parameters");
  if (!parameters.is_object()) {
    throw std::invalid_argument("simulation.parameters must be an object.");
  }
  if (data.contains("input_signal") && type != "forced_oscillator" &&
      type != "rlc_circuit") {
    throw std::invalid_argument("input_signal is unsupported for " + type);
  }
  if (type == "first_order_decay") {
    config.model = FirstOrderDecayConfig{
        ReadPositiveNumber(parameters, "decay_rate")};
  } else if (type == "harmonic_oscillator") {
    const double frequency = ReadPositiveNumber(parameters, "angular_frequency");
    const double squared_frequency = frequency * frequency;
    if (!std::isfinite(squared_frequency) || squared_frequency == 0.0) {
      throw std::invalid_argument(
          "Squared angular_frequency must be finite and positive.");
    }
    config.model = HarmonicOscillatorConfig{frequency};
  } else if (type == "damped_oscillator" || type == "forced_oscillator") {
    const double damping = ReadFiniteNumber(parameters, "damping_coefficient");
    if (damping < 0.0) {
      throw std::invalid_argument("damping_coefficient must be nonnegative.");
    }
    const double stiffness = ReadPositiveNumber(parameters, "stiffness");
    if (type == "forced_oscillator") {
      config.model = ForcedOscillatorConfig{
          damping, stiffness, ParseInputSignal(data.at("input_signal"))};
    } else {
      config.model = DampedOscillatorConfig{damping, stiffness};
    }
  } else if (type == "rlc_circuit") {
    const double resistance = ReadFiniteNumber(parameters, "resistance");
    const double inductance = ReadPositiveNumber(parameters, "inductance");
    const double capacitance = ReadPositiveNumber(parameters, "capacitance");
    if (resistance < 0.0) {
      throw std::invalid_argument("resistance must be nonnegative.");
    }
    // Check the coefficients as evaluated by RLCCircuit::Derivative.
    const double product = inductance * capacitance;
    if (!std::isfinite(product) || product == 0.0 ||
        !std::isfinite(1.0 / product) ||
        !std::isfinite(resistance / inductance)) {
      throw std::invalid_argument("Unrepresentable RLC circuit coefficients.");
    }
    config.model = RLCCircuitConfig{resistance, inductance, capacitance,
                                    ParseInputSignal(data.at("input_signal"))};
  } else {
    throw std::invalid_argument("Unsupported simulation model_type: " + type);
  }

  config.initial_state = ReadNumericArray(data, "initial_state", "components");
  const std::size_t dimension = type == "first_order_decay" ? 1 : 2;
  if (config.initial_state.size() != dimension ||
      !AllFinite(config.initial_state)) {
    throw std::invalid_argument(type + " requires an initial_state with " +
                                std::to_string(dimension) + " finite value(s).");
  }
  config.start_time = ReadFiniteNumber(data, "start_time");
  config.end_time = ReadFiniteNumber(data, "end_time");
  config.time_step = ReadPositiveNumber(data, "time_step");
  config.num_steps = CountSimulationSteps(config.start_time, config.end_time,
                                          config.time_step);

  const auto& methods = data.at("integration_methods");
  if (!methods.is_array() || methods.empty()) {
    throw std::invalid_argument("integration_methods must be a nonempty array.");
  }
  for (const auto& entry : methods) {
    const auto name = ReadNonemptyString(entry, "method");
    const auto method = ParseIntegrationMethod(name);
    for (const auto& previous : config.integration_methods) {
      if (previous.method == method) {
        throw std::invalid_argument("Duplicate integration method: " + name);
      }
    }
    const auto path = ReadNonemptyString(entry, "output_file");
    if (path.find('\0') != std::string::npos) {
      throw std::invalid_argument("output_file cannot contain a null character.");
    }
    config.integration_methods.push_back({method, path});
  }
  return config;
}

// Check all destinations before opening any simulation CSV for writing.
void ValidateSimulationPaths(const SimulationConfig& config,
                             const std::string& filename) {
  std::vector<std::string> reserved = {filename};
  if (config.frequency_response && config.frequency_response->enabled) {
    reserved.push_back(config.frequency_response->output_file);
  }
  if (config.nyquist && config.nyquist->enabled) {
    reserved.push_back(config.nyquist->output_file);
    reserved.push_back(config.nyquist->metrics_file);
  }
  if (config.nyquist_design && config.nyquist_design->enabled) {
    reserved.push_back(config.nyquist_design->output_file);
  }
  const auto reserve_output = [&reserved](const std::string& output) {
    for (const auto& path : reserved) {
      if (IsSamePath(output, path)) {
        throw std::invalid_argument("Conflicting output path: " + output);
      }
    }
    reserved.push_back(output);
  };
  if (config.performance && config.performance->enabled) {
    const auto& performance = *config.performance;
    if (performance.csv_source) {
      reserved.push_back(performance.csv_source->input_file);
    }
    if (performance.response_output_file) {
      reserve_output(*performance.response_output_file);
    }
    if (performance.metrics_output_file) {
      reserve_output(*performance.metrics_output_file);
    }
  }
  for (const auto& run : config.simulation->integration_methods) {
    reserve_output(run.output_file);
  }
}

}  // namespace

SimulationConfig ConfigLoader::LoadSimulationConfig(
    const std::string& filename) {

    const nlohmann::json json_data = ReadJsonFile(filename);

    SimulationConfig config;

    if (json_data.contains("system")) {
        config.system = ParseTransferFunctionConfig(json_data.at("system"));
    }
    if (json_data.contains("simulation")) {
        config.simulation = ParsePhysicalSimulation(json_data.at("simulation"));
    }
    if (!config.HasSystem() && !config.simulation) {
        throw std::invalid_argument("A system or simulation block is required.");
    }

    // Only analyses that use the top-level transfer function require it.
    if (json_data.contains("analysis")) {
        const auto& analysis = json_data.at("analysis");

        if (!analysis.is_object()) {
            throw std::invalid_argument(
                "Analysis configuration must be an object.");
        }

        if (!config.HasSystem()) {
            for (const auto* key : {"frequency_response", "nyquist",
                                    "nyquist_design", "feedback_system"}) {
                if (analysis.contains(key) && analysis.at(key).value("enabled", true)) {
                    throw std::invalid_argument(std::string(key) +
                                                " requires a system block.");
                }
            }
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
        if (analysis.contains("performance")) {
            config.performance = ParsePerformanceConfig(analysis, config.simulation);
        }
    }

    if (config.simulation) {
        ValidateSimulationPaths(config, filename);
    }
    return config;
}
