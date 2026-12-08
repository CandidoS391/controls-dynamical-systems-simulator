#include <nlohmann/json.hpp>
#include <fstream>
#include <stdexcept>

#include "ConfigLoader.h"

nlohmann::json ConfigLoader::ReadJsonFile(const std::string& filename) {
  std::ifstream file(filename);

  if (!file.is_open()) {
    throw std::runtime_error("Unable to open configuration file: " + filename);
  }

  try {
    return nlohmann::json::parse(file);
  } catch (const nlohmann::json::parse_error& error) {
    throw std::runtime_error( "Invalid JSON in configuration file " + filename + ": " + error.what());
  }
}