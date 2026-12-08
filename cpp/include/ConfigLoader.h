#ifndef CONFIG_LOADER_H_
#define CONFIG_LOADER_H_

#include <string>
#include <vector>
#include <nlohmann/json_fwd.hpp>

struct TransferFunctionConfig {
  std::string name;
  std::vector<double> numerator;
  std::vector<double> denominator;
};

class ConfigLoader {
  private:
    static nlohmann::json ReadJsonFile(const std::string& filename);
    static void ValidateTransferFunctionConfig(const TransferFunctionConfig& config);

  public:
    static TransferFunctionConfig LoadTransferFunctionConfig(const std::string& filename);
};

#endif