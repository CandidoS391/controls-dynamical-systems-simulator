#ifndef PERFORMANCEANALYSIS_H_
#define PERFORMANCEANALYSIS_H_

#include <vector>
#include <stdexcept>
#include <algorithm>

class PerformanceAnalysis {
  private:
    std::vector<double> time_values;
    std::vector<double> response_values;
    double steady_state_value;

  public:
    class UndefinedMeasurement : public std::domain_error {
     public:
      using std::domain_error::domain_error;
    };

    class MeasurementUnavailable : public std::runtime_error {
     public:
      using std::runtime_error::runtime_error;
    };

    struct Sample {
      double time;
      double response;
    };
    struct RiseSamples {
      Sample start;
      Sample end;
    };
    struct ResponseThresholds {
      double ten_percent;
      double fifty_percent;
      double ninety_percent;
    };
    struct SettlingBand {
      double lower;
      double upper;
    };

    PerformanceAnalysis(const std::vector<double>& time_vals, const std::vector<double>& response_vals);
    double GetSteadyStateValue() const;
    double GetOvershoot() const;
    double GetPercentOvershoot() const;
    double GetDelayTime() const;
    double GetRiseTime() const;
    double GetSettlingTime(double tolerance_percent) const;
    Sample GetPeakSample() const;
    Sample GetDelaySample() const;
    RiseSamples GetRiseSamples() const;
    Sample GetSettlingSample(double tolerance_percent) const;
    ResponseThresholds GetResponseThresholds() const;
    SettlingBand GetSettlingBand(double tolerance_percent) const;
}; 

#endif
