#include "PerformanceAnalysis.h"

#include <cmath>

PerformanceAnalysis::PerformanceAnalysis(const std::vector<double>& time_vals, const std::vector<double>& response_vals) {
  // Check vector to ensure that they're both the same size, 
  if (time_vals.empty() || response_vals.empty())
    throw std::invalid_argument("Passed in vector(s) are empty.");

  if (time_vals.size() != response_vals.size())
    throw std::invalid_argument("Passed in vector(s) are of different size to each other!");

  // Verify that time values are strictly increasing
  for (size_t i = 0; i + 1 < time_vals.size(); ++i) {
    if (time_vals[i] >= time_vals[i + 1])
      throw std::invalid_argument("Passed in time values are not strictly increasing!");
  }

  // Store both passed in vectors
  time_values = time_vals;
  response_values = response_vals;

  // Steady_state_value is the value stored as the last response value
  steady_state_value = response_values[response_values.size() - 1];
}

double PerformanceAnalysis::GetSteadyStateValue() const {
  return steady_state_value;
}

double PerformanceAnalysis::GetOvershoot() const {
  const double peak = GetPeakSample().response;
  const double overshoot = steady_state_value > 0
                               ? peak - steady_state_value
                               : steady_state_value - peak;
  return overshoot < 0 ? 0.0 : overshoot;
}

PerformanceAnalysis::Sample PerformanceAnalysis::GetPeakSample() const {
  if (std::abs(steady_state_value) < 1e-8)
    throw UndefinedMeasurement("Final response is zero or near zero.");

  // Both extrema algorithms select the first sample if the peak is tied.
  const auto peak = steady_state_value > 0
      ? std::max_element(response_values.begin(), response_values.end())
      : std::min_element(response_values.begin(), response_values.end());
  return {time_values[peak - response_values.begin()], *peak};
}

double PerformanceAnalysis::GetPercentOvershoot() const {
  // Check if steady_state_error is approximately zero
  // if true, then stop as percent overshoot is underfined relative to a zero final value
  if (std::abs(steady_state_value) < 1e-8)
    throw UndefinedMeasurement("Final response is zero or near zero.");

  double overshoot = GetOvershoot();

  return (overshoot / std::abs(steady_state_value)) * 100;
}

double PerformanceAnalysis::GetDelayTime() const {
  return GetDelaySample().time;
}

PerformanceAnalysis::ResponseThresholds
PerformanceAnalysis::GetResponseThresholds() const {
  return {0.10 * steady_state_value, 0.50 * steady_state_value,
          0.90 * steady_state_value};
}

PerformanceAnalysis::Sample PerformanceAnalysis::GetDelaySample() const {
  if (std::abs(steady_state_value) < 1e-8)
    throw UndefinedMeasurement("Final response is zero or near zero.");

  const double target = GetResponseThresholds().fifty_percent;

  // From the beginning of the response values, if a sample is greater than or equal to
  // the target at the direction of the steady_state_value, 
  // then return that value. Otherwise, throw a runtime_error
  for (size_t i = 0; i < response_values.size(); i++) {
    if ((steady_state_value > 0 && response_values[i] >= target) || (steady_state_value < 0 && response_values[i] <= target))
      return {time_values[i], response_values[i]};
  }

  throw MeasurementUnavailable(
      "No response sample reached 50 percent of the final value.");
}

double PerformanceAnalysis::GetRiseTime() const {
  const auto endpoints = GetRiseSamples();
  return endpoints.end.time - endpoints.start.time;
}

PerformanceAnalysis::RiseSamples PerformanceAnalysis::GetRiseSamples() const {
  if (std::abs(steady_state_value) < 1e-8)
    throw UndefinedMeasurement("Final response is zero or near zero.");

  // Calculate the lower and upper targets using 10 percent and 90 percent of the steady_state_value
  const auto thresholds = GetResponseThresholds();

  bool lower_time_found = false, upper_time_found = false;
  RiseSamples endpoints{};

  // Iterate through the response samples from beginning to end
  for (size_t i = 0; i < response_values.size(); i++) {
    // If there's yet to be a lower_time
    if (!lower_time_found) {
      // Check if the response value has reached or crossed
      // The lower target at the direction of the steady_state_value. If yes, store the lower_time as the current_time 
      if ((steady_state_value > 0 && response_values[i] >= thresholds.ten_percent) ||
          (steady_state_value < 0 && response_values[i] <= thresholds.ten_percent)) {
        endpoints.start = {time_values[i], response_values[i]};
        lower_time_found = true;
      }
    } // Otherwise, find the upper_time 
    else {
      // Check if the response value has reached or crossed
      // The upper_target at the direction of the steady_state_value. If yes, store the upper_time as the current_time
      if ((steady_state_value > 0 && response_values[i] >= thresholds.ninety_percent) ||
          (steady_state_value < 0 && response_values[i] <= thresholds.ninety_percent)) {
        endpoints.end = {time_values[i], response_values[i]};
        upper_time_found = true;
        break;
      }
    }
  }

  // If lower_time_found or upper_time_found is false, then throw runtime_error
  if (!lower_time_found)
    throw MeasurementUnavailable(
        "No response sample reached 10 percent of the final value.");

  if (!upper_time_found)
    throw MeasurementUnavailable(
        "No later sample reached 90 percent of the final value.");

  return endpoints;
}

double PerformanceAnalysis::GetSettlingTime(double tolerance_percent) const {
  return GetSettlingSample(tolerance_percent).time;
}

PerformanceAnalysis::SettlingBand PerformanceAnalysis::GetSettlingBand(
    double tolerance_percent) const {
  // Check if tolerance_percent is less than or equal to zero
  if (tolerance_percent <= 0)
    throw std::invalid_argument("tolerance cannot be less than or equal to zero.");

  // Check if steady_state_value is approximately equal to zero
  if (std::abs(steady_state_value) < 1e-8)
    throw UndefinedMeasurement("Final response is zero or near zero.");

  // Calculate the tolerance amount, the lower_tolerance bound, and the upper tolerance bound
  const double tolerance =
      std::abs(steady_state_value) * (tolerance_percent / 100);
  return {steady_state_value - tolerance, steady_state_value + tolerance};
}

PerformanceAnalysis::Sample PerformanceAnalysis::GetSettlingSample(
    double tolerance_percent) const {
  const auto band = GetSettlingBand(tolerance_percent);
  for (std::size_t i = response_values.size(); i-- > 0;) {
    // Check if the current response is outside the tolerance bounds
    if (response_values[i] < band.lower || response_values[i] > band.upper) {
      // If the final response sample is outside the tolerance bound, then the response hasn't settled
      if (i == response_values.size() - 1)
        throw MeasurementUnavailable("Response has not settled in the samples.");

      // The current sample is the last sample outside the band.
      // Therefore, the next sample begins the settled portion.
      return {time_values[i + 1], response_values[i + 1]};
    }
  }

  // If every response was already inside the tolerance band,
  // the system was settled from the beginning
  return {time_values.front(), response_values.front()};
}

