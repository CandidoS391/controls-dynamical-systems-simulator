#include <nlohmann/json.hpp>
#include <fstream>
#include <stdexcept>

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

TransferFunctionConfig ConfigLoader::LoadTransferFunctionConfig(const std::string& filename) {
  const nlohmann::json json_data = ReadJsonFile(filename);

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
