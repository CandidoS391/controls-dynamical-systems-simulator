#include <nlohmann/json.hpp>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <limits>

#include "ConfigLoader.h"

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
  const nlohmann::json& json_data) {

  // Use at() for required keys so a missing system or field raises an exception.
  const nlohmann::json& system = json_data.at("system");

  TransferFunctionConfig config;

  // Convert the JSON fields to C++ types, preserving the coefficient order.
  config.name = system.at("name").get<std::string>();
  config.numerator = system.at("numerator").get<std::vector<double>>();
  config.denominator = system.at("denominator").get<std::vector<double>>();

  ValidateTransferFunctionConfig(config);

  return config;
}

TransferFunctionConfig ConfigLoader::LoadTransferFunctionConfig(
    const std::string& filename) {

    return ParseTransferFunctionConfig(ReadJsonFile(filename));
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

SimulationConfig ConfigLoader::LoadSimulationConfig(
    const std::string& filename) {

    const nlohmann::json json_data = ReadJsonFile(filename);

    SimulationConfig config;

    config.system = ParseTransferFunctionConfig(json_data);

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
    }

    return config;
}
