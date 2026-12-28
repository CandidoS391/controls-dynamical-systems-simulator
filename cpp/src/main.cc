#include <algorithm>
#include <exception>
#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <complex>
#include <cmath>
#include <iomanip>
#include <limits>
#include <memory>
#include <optional>
#include <variant>

#include "StateVector.h"
#include "DynamicalSystem.h"
#include "FirstOrderDecay.h"
#include "EulerIntegration.h"
#include "HarmonicOscillator.h"
#include "RK4Integration.h"
#include "DampedOscillator.h"
#include "ForcedOscillator.h"
#include "SineSignal.h"
#include "StepSignal.h"
#include "ConstantSignal.h"
#include "RampSignal.h"
#include "ImpulseSignal.h"
#include "TransferFunction.h"
#include "RLCCircuit.h"
#include "SignalFlowGraph.h"
#include "RouthTable.h"
#include "StabilityStatus.h"
#include "FeedbackSystem.h"
#include "SensitivityAnalysis.h"
#include "PerformanceAnalysis.h"
#include "FrequencyResponse.h"
#include "NyquistAnalysis.h"
#include "NyquistDesign.h"
#include "ConfigLoader.h"

//const double kPi = 3.14159265358979323846;

void SimulateFirstOrderDecayEuler() {
  FirstOrderDecay decay(0.5);
  EulerIntegration euler;

  StateVector state({10.0});

  double time = 0.0, dt = 0.01;
  int steps = 1000;
  std::ofstream ofs("output/decay_euler.csv");
  if (!ofs.is_open()) {
    std::cerr << "Error opening file: output/decay_euler.csv" << std::endl;
    return;
  }

  ofs << "time,x\n";
  for (int i = 0; i <= steps; i++) {
    ofs << time << "," << state.Get(0) << "\n";
    state = euler.Integrate(decay, state, time, dt);
    time += dt;
  }
}

void SimulateFirstOrderDecayRK4() {
  FirstOrderDecay decay(0.5);
  RK4Integration rk4;
  StateVector state({10.0});

  double time = 0.0;
  double dt = 0.01;
  int steps = 1000;

  std::ofstream ofs("output/decay_rk4.csv");
  if (!ofs.is_open()) {
    std::cerr << "Error opening file: output/decay_rk4.csv" << std::endl;
    return;
  }

  ofs << "time,x\n";
  for (int i = 0; i <= steps; i++) {
    ofs << time << "," << state.Get(0) << "\n";
    state = rk4.Integrate(decay, state, time, dt);
    time += dt;
  }
}

void SimulateHarmonicOscillatorEuler() {
  HarmonicOscillator oscillator(1.0);
  EulerIntegration euler;

  StateVector state({1.0, 0.0});

  double time = 0.0;
  double dt = 0.01;
  int steps = 1000;

  std::ofstream ofs("output/harmonic_oscillator_euler.csv");
  if (!ofs.is_open()) {
    std::cerr << "Error opening file: output/harmonic_oscillator_euler.csv" << std::endl;
    return;
  }

  ofs << "time,x,v\n";
  for (int i = 0; i <= steps; i++) {
    ofs << time << "," << state.Get(0) << "," << state.Get(1) << "\n";
    state = euler.Integrate(oscillator, state, time, dt);
    time += dt;
  }
}

void SimulateHarmonicOscillatorRK4() {
  HarmonicOscillator oscillator(1.0);
  RK4Integration rk4;
  StateVector state({1.0, 0.0});

  double time = 0.0;
  double dt = 0.01;
  int steps = 1000;

  std::ofstream ofs("output/harmonic_oscillator_rk4.csv");
  if (!ofs.is_open()) {
    std::cerr << "Error opening file output/harmonic_oscillator_rk4.csv" << std::endl;
    return;
  }

  ofs << "time,x,v\n";
  for (int i = 0; i <= steps; i++) {
    ofs << time << "," << state.Get(0) << "," << state.Get(1) << "\n";
    state = rk4.Integrate(oscillator, state, time, dt);
    time += dt;
  }
}

void SimulateDampedOscillatorEuler() {
  DampedOscillator damped(0.5, 1.0);
  EulerIntegration euler;

  StateVector state({1.0, 0.0});

  double time = 0.0;
  double dt = 0.01;
  int steps = 3000;

  std::ofstream ofs("../output/damped_oscillator_euler.csv");
  if (!ofs.is_open()) {
    std::cerr << "Error opening file output/damped_oscillator_euler.csv" << std::endl;
    return;
  }

  ofs << "time,x,v\n";

  for (int i = 0; i <= steps; i++) {
    ofs << time << "," << state[0] << "," << state[1] << "\n";

    state = euler.Integrate(damped, state, time, dt);
    time += dt;
  }
}

void SimulateDampedOscillatorRK4() {
  DampedOscillator damped(0.5, 1.0);
  RK4Integration rk4;

  StateVector state({1.0, 0.0});

  double time = 0.0, dt = 0.01;
  int steps = 3000;

  std::string filename = "../output/damped_oscillator_rk4.csv";
  std::ofstream ofs(filename);
  if (!ofs.is_open()) {
    std::cerr << "Error opening file " << filename << std::endl;
    return;
  }

  ofs << "time,x,v\n";
  for (int i = 0; i <= steps; i++) {
    ofs << time << "," << state[0] << "," << state[1] << "\n";
    
    state = rk4.Integrate(damped, state, time, dt);
    time += dt;
  }

}

void SimulateForcedOscillatorEuler() {
  SineSignal sine_input(1.0, 1.0);
  ForcedOscillator forced(0.3, 1.0, sine_input);
  EulerIntegration euler;

  StateVector state({0.0, 0.0});

  double time = 0.0;
  double dt = 0.01;
  int steps = 5000;

  std::string filename = "../output/forced_oscillator_euler.csv";
  std::ofstream ofs(filename);
  if (!ofs.is_open()) {
    std::cerr << "Error opening file " << filename << std::endl;
    return;
  }

  ofs << "time,x,v\n";
  for (int i = 0; i <= steps; i++) {
    ofs << time << "," << state[0] << "," << state[1] << "\n";

    state = euler.Integrate(forced, state, time, dt);
    time += dt;
  }
}

void SimulateForcedOscillatorRK4() {
  SineSignal sine_input(1.0, 1.0);
  ForcedOscillator forced(0.3, 1.0, sine_input);
  RK4Integration rk4;

  StateVector state({0.0, 0.0});

  double time = 0.0;
  double dt = 0.01;
  int steps = 5000;

  std::string filename = "../output/forced_oscillator_rk4.csv";
  std::ofstream ofs(filename);
  if (!ofs.is_open()) {
    std::cerr << "Error opening file " << filename << std::endl;
    return;
  }

  ofs << "time,x,v\n";
  for (int i = 0; i <= steps; i++) {
    ofs << time << "," << state[0] << "," << state[1] << "\n";

    state = rk4.Integrate(forced, state, time, dt);
    time += dt;
  } 
}

void SimulateStepResponseEuler() {
  StepSignal step_input(1.0, 0.0);
  ForcedOscillator forced(0.3, 1.0, step_input);

  EulerIntegration euler;

  StateVector state({0.0, 0.0});

  double time = 0.0;
  double dt = 0.01;
  int steps = 5000;

  std::string filename = "../output/step_response_euler.csv";
  std::ofstream ofs(filename);
  if (!ofs.is_open()) {
    std::cerr << "Error opening file " << filename << std::endl;
    return;
  }

  ofs << "time,x,v\n";
  for (int i = 0; i <= steps; i++) {
    ofs << time << "," << state[0] << "," << state[1] << "\n";

    state = euler.Integrate(forced, state, time, dt);
    time += dt;
  }  
}

void SimulateStepResponseRK4() {
  StepSignal step_input(1.0, 0.0);
  ForcedOscillator forced(0.3, 1.0, step_input); 

  RK4Integration rk4;

 StateVector state({0.0, 0.0});

  double time = 0.0;
  double dt = 0.01;
  int steps = 5000; 

  std::string filename = "../output/step_response_rk4.csv";
  std::ofstream ofs(filename);
  if (!ofs.is_open()) {
    std::cerr << "Error opening file " << filename << std::endl;
    return;
  }

  ofs << "time,x,v\n";
  for (int i = 0; i <= steps; i++) {
    ofs << time << "," << state[0] << "," << state[1] << "\n";

    state = rk4.Integrate(forced, state, time, dt);
    time += dt;
  } 

}

void SimulateConstantResponseEuler() {
  ConstantSignal constant_input(1.0);
  ForcedOscillator forced(0.3, 1.0, constant_input);

  EulerIntegration euler;

  StateVector state({0.0, 0.0});

  double time = 0.0;
  double dt = 0.01;
  int steps = 5000;

  std::string filename = "../output/constant_response_euler.csv";
  std::ofstream ofs(filename);
  if (!ofs.is_open()) {
    std::cerr << "Error opening file " << filename << std::endl;
    return;
  }

  ofs << "time,x,v\n";
  for (int i = 0; i <= steps; i++) {
    ofs << time << "," << state[0] << "," << state[1] << "\n";

    state = euler.Integrate(forced, state, time, dt);
    time += dt;
  }
}

void SimulateConstantResponseRK4() {
  ConstantSignal constant_input(1.0);
  ForcedOscillator forced(0.3, 1.0, constant_input);

  RK4Integration rk4;

  StateVector state({0.0, 0.0});

  double time = 0.0;
  double dt = 0.01;
  int steps = 5000;

  std::string filename = "../output/constant_response_rk4.csv";
  std::ofstream ofs(filename);
  if (!ofs.is_open()) {
    std::cerr << "Error opening file " << filename << std::endl;
    return;
  }

  ofs << "time,x,v\n";
  for (int i = 0; i <= steps; i++) {
    ofs << time << "," << state[0] << "," << state[1] << "\n";

    state = rk4.Integrate(forced, state, time, dt);
    time += dt;
  }
}

void SimulateRampResponseEuler() {
  RampSignal ramp_input(1.0, 0.0);
  ForcedOscillator forced(0.3, 1.0, ramp_input);

  EulerIntegration euler;

  StateVector state({0.0, 0.0});

  double time = 0.0;
  double dt = 0.01;
  int steps = 5000;

  std::string filename = "../output/ramp_response_euler.csv";
  std::ofstream ofs(filename);
  if (!ofs.is_open()) {
    std::cerr << "Error opening file " << filename << std::endl;
    return;
  }

  ofs << "time,x,v\n";
  for (int i = 0; i <= steps; i++) {
    ofs << time << "," << state[0] << "," << state[1] << "\n";

    state = euler.Integrate(forced, state, time, dt);
    time += dt;
  }
}

void SimulateRampResponseRK4() {
  RampSignal ramp_input(1.0, 0.0);
  ForcedOscillator forced(0.3, 1.0, ramp_input);

  RK4Integration rk4;

  StateVector state({0.0, 0.0});

  double time = 0.0;
  double dt = 0.01;
  int steps = 5000;

  std::string filename = "../output/ramp_response_rk4.csv";
  std::ofstream ofs(filename);
  if (!ofs.is_open()) {
    std::cerr << "Error opening file " << filename << std::endl;
    return;
  }

  ofs << "time,x,v\n";
  for (int i = 0; i <= steps; i++) {
    ofs << time << "," << state[0] << "," << state[1] << "\n";

    state = rk4.Integrate(forced, state, time, dt);
    time += dt;
  }
}

void SimulatePulseResponseEuler() {
  ImpulseSignal pulse_input(1.0, 5.0, 10.0);
  ForcedOscillator forced(0.3, 1.0, pulse_input);

  EulerIntegration euler;

  StateVector state({0.0, 0.0});

  double time = 0.0;
  double dt = 0.01;
  int steps = 5000;

  std::string filename = "../output/pulse_response_euler.csv";
  std::ofstream ofs(filename);
  if (!ofs.is_open()) {
    std::cerr << "Error opening file " << filename << std::endl;
    return;
  }

  ofs << "time,x,v\n";
  for (int i = 0; i <= steps; i++) {
    ofs << time << "," << state[0] << "," << state[1] << "\n";

    state = euler.Integrate(forced, state, time, dt);
    time += dt;
  }
}

void SimulatePulseResponseRK4() {
  ImpulseSignal pulse_input(1.0, 5.0, 10.0);
  ForcedOscillator forced(0.3, 1.0, pulse_input);

  RK4Integration rk4;

  StateVector state({0.0, 0.0});

  double time = 0.0;
  double dt = 0.01;
  int steps = 5000;

  std::string filename = "../output/pulse_response_rk4.csv";
  std::ofstream ofs(filename);
  if (!ofs.is_open()) {
    std::cerr << "Error opening file " << filename << std::endl;
    return;
  }

  ofs << "time,x,v\n";
  for (int i = 0; i <= steps; i++) {
    ofs << time << "," << state[0] << "," << state[1] << "\n";

    state = rk4.Integrate(forced, state, time, dt);
    time += dt;
  }
}

void SimulateRLCStepResponseEuler() {
  StepSignal step_input(1.0, 0.0);
  RLCCircuit rlc(0.3, 1.0, 1.0, step_input);

  EulerIntegration euler;

  StateVector state({0.0, 0.0});

  double time = 0.0;
  double dt = 0.01;
  int steps = 5000;

  std::string filename = "../output/rlc_step_response_euler.csv";
  std::ofstream ofs(filename);
  if (!ofs.is_open()) {
    std::cerr << "Error opening file " << filename << std::endl;
    return;
  }

  ofs << "time,q,i\n";
  for (int k = 0; k <= steps; k++) {
    ofs << time << "," << state[0] << "," << state[1] << "\n";

    state = euler.Integrate(rlc, state, time, dt);
    time += dt;
  }
}

void SimulateRLCStepResponseRK4() {
  StepSignal step_input(1.0, 0.0);
  RLCCircuit rlc(0.3, 1.0, 1.0, step_input);

  RK4Integration rk4;

  StateVector state({0.0, 0.0});

  double time = 0.0;
  double dt = 0.01;
  int steps = 5000;

  std::string filename = "../output/rlc_step_response_rk4.csv";
  std::ofstream ofs(filename);
  if (!ofs.is_open()) {
    std::cerr << "Error opening file " << filename << std::endl;
    return;
  }

  ofs << "time,q,i\n";
  for (int k = 0; k <= steps; k++) {
    ofs << time << "," << state[0] << "," << state[1] << "\n";

    state = rk4.Integrate(rlc, state, time, dt);
    time += dt;
  }
}

void ExportPoleZeroData() {
  // Test 1 (simple case)
  TransferFunction g({1, 1}, {1, 5, 4});

  std::vector<std::complex<double>> zeros = g.GetZeros();
  std::cout << "Zero:\n";
  for (const auto& zero : zeros) {
    std::cout << zero << std::endl;
  }
  std::cout << std::endl;

  std::vector<std::complex<double>> poles = g.GetPoles();
  std::cout << "Pole:\n";
  for (const auto& pole : poles) {
    std::cout << pole << std::endl;
  }
  std::cout << std::endl;


  // Test 2: (Complex)
  TransferFunction g_2({1}, {1, 2, 5});
  
  std::vector<std::complex<double>> comp_zeros = g_2.GetZeros();
  std::cout << "Zero:\n";
  for (const auto& zero : comp_zeros) {
    std::cout << zero << std::endl;
  }
  std::cout << std::endl; 
  
  std::vector<std::complex<double>> comp_poles = g_2.GetPoles();
  std::cout << "Pole:\n";
  for (const auto& pole : comp_poles) {
    std::cout << pole << std::endl;
  }
  std::cout << std::endl;

  std::string filename_1 = "../output/simple_pole_zero_data.csv";
  std::ofstream ofs_1(filename_1);
  if(!ofs_1.is_open()) {
    std::cerr << "Error opening " << filename_1 << std::endl;
    return;
  }

  ofs_1 << "type,real,imaginary\n";

  for (const auto& zero : zeros) {
    ofs_1 << "zero," << zero.real() << "," << zero.imag() << "\n";
  }

  for (const auto& pole : poles) {
    ofs_1 << "pole," << pole.real() << "," << pole.imag() << "\n";
  }

  ofs_1.close();

  std::string filename_2 = "../output/complex_pole_zero_data.csv";
  std::ofstream ofs_2(filename_2);
  if (!ofs_2.is_open()) {
    std::cerr << "Error opening " << filename_2 << std::endl;
    return;
  }

  ofs_2 << "type,real,imaginary\n";

  for (const auto& zero : comp_zeros) {
    ofs_2 << "zero," << zero.real() << "," << zero.imag() << "\n";
  }
  for (const auto& pole : comp_poles) {
    ofs_2 << "pole," << pole.real() << "," << pole.imag() << "\n";
  }
  ofs_2.close();
}

void ExportFrequencyResponseData(
    const TransferFunction& transfer_function,
    const FrequencyResponseConfig& config) {

    const auto frequencies = FrequencyResponse::GenerateFrequencySweep(
        config.min_frequency,
        config.max_frequency,
        config.num_samples);

    const FrequencyResponse frequency_response(
        transfer_function, frequencies);

    const auto& stored_frequencies = frequency_response.GetFrequencies();
    const auto& responses = frequency_response.GetResponses();
    const auto& magnitudes = frequency_response.GetMagnitudes();
    const auto& phases = frequency_response.GetPhases();

    std::ofstream output_file(config.output_file);

    if (!output_file.is_open()) {
        throw std::runtime_error(
            "Could not open output file: " + config.output_file);
    }

    output_file << std::setprecision(17);
    output_file << "frequency,real,imaginary,magnitude,phase\n";

    for (std::size_t i = 0; i < stored_frequencies.size(); i++) {
        output_file << stored_frequencies[i] << ","
                    << responses[i].real() << ","
                    << responses[i].imag() << ","
                    << magnitudes[i] << ","
                    << phases[i] << '\n';
    }

    output_file.close();

    if (!output_file) {
        throw std::runtime_error(
            "Failed to write output file: " + config.output_file);
    }

    std::cout << "Frequency response data exported to: "
              << config.output_file << '\n';
}

namespace {

struct CrossoverMetrics {
  double frequency;
  std::complex<double> response;
  double margin;
};

void WriteCrossoverMetrics(std::ostream& stream,
                           const std::optional<CrossoverMetrics>& metrics) {
  if (!metrics) {
    stream << "NaN,NaN,NaN,NaN";
    return;
  }
  stream << metrics->frequency << ',' << metrics->response.real() << ','
         << metrics->response.imag() << ',' << metrics->margin;
}

}  // namespace

void ExportNyquistData(const TransferFunction& transfer_function,
                       const NyquistConfig& config) {
  NyquistAnalysis analysis(transfer_function);
  const double max_frequency = config.max_frequency;
  const std::size_t num_samples = config.num_samples;
  analysis.GenerateNyquistPath(max_frequency, num_samples,
                               config.indentation_radius);
  analysis.MapNyquistPath();

  const int open_loop_poles = analysis.CountOpenLoopRHPPoles();
  const int encirclements = analysis.CountEncirclements();
  const int closed_loop_poles = analysis.GetClosedLoopRHPPoles();
  const bool stable = analysis.IsStable();

  std::cout << "Open-loop RHP poles: " << open_loop_poles
            << "\nNet encirclements of (-1, 0): " << encirclements
            << "\nClosed-loop RHP poles: " << closed_loop_poles
            << "\nClosed-loop stability: " << (stable ? "Stable" : "Unstable")
            << '\n';

  // Each crossover determines the opposite margin. Either can exist alone.
  std::optional<CrossoverMetrics> phase_crossover;
  try {
    const double omega =
        analysis.GetPhaseCrossoverFrequency(max_frequency, num_samples);
    phase_crossover = CrossoverMetrics{
        omega, transfer_function.Evaluate({0.0, omega}),
        analysis.GetGainMargin(max_frequency, num_samples)};
    std::cout << std::setprecision(10)
              << "Phase crossover frequency: " << omega << " rad/s\n"
              << "Gain margin: " << phase_crossover->margin << '\n';
  } catch (const NyquistAnalysis::CrossoverNotFound&) {
    std::cout << "Phase crossover frequency: NaN\nGain margin: NaN\n";
  }

  std::optional<CrossoverMetrics> gain_crossover;
  try {
    const double omega =
        analysis.GetGainCrossoverFrequency(max_frequency, num_samples);
    gain_crossover = CrossoverMetrics{
        omega, transfer_function.Evaluate({0.0, omega}),
        analysis.GetPhaseMargin(max_frequency, num_samples)};
    std::cout << std::setprecision(10)
              << "Gain crossover frequency: " << omega << " rad/s\n"
              << "Phase margin: " << gain_crossover->margin << " degrees\n";
  } catch (const NyquistAnalysis::CrossoverNotFound&) {
    std::cout << "Gain crossover frequency: NaN\nPhase margin: NaN\n";
  }

  std::ofstream output_file(config.output_file);
  if (!output_file) {
    throw std::runtime_error("Could not open Nyquist contour: " +
                             config.output_file);
  }
  std::ofstream metrics_file(config.metrics_file);
  if (!metrics_file) {
    throw std::runtime_error("Could not open Nyquist metrics: " +
                             config.metrics_file);
  }

  constexpr int kPrecision = std::numeric_limits<double>::max_digits10;
  const auto& s_path = analysis.GetSPath();
  const auto& mapped_path = analysis.GetMappedPath();
  output_file << std::setprecision(kPrecision)
              << "s_real,s_imaginary,mapped_real,mapped_imaginary\n";
  for (std::size_t i = 0; i < s_path.size(); ++i) {
    output_file << s_path[i].real() << ',' << s_path[i].imag() << ','
                << mapped_path[i].real() << ',' << mapped_path[i].imag() << '\n';
  }
  output_file.close();
  if (!output_file) {
    throw std::runtime_error("Failed to write Nyquist contour: " +
                             config.output_file);
  }

  metrics_file << std::setprecision(kPrecision)
               << "phase_crossover_frequency,phase_crossover_real,"
               << "phase_crossover_imaginary,gain_margin,"
               << "gain_crossover_frequency,gain_crossover_real,"
               << "gain_crossover_imaginary,phase_margin\n";
  WriteCrossoverMetrics(metrics_file, phase_crossover);
  metrics_file << ',';
  WriteCrossoverMetrics(metrics_file, gain_crossover);
  metrics_file << '\n';
  metrics_file.close();
  if (!metrics_file) {
    throw std::runtime_error("Failed to write Nyquist metrics: " +
                             config.metrics_file);
  }

  std::cout << "Nyquist contour exported to: " << config.output_file
            << "\nNyquist metrics exported to: " << config.metrics_file << '\n';
}

void TestNyquistDesign() {
  std::cout << "======================================" << std::endl;
  std::cout << "Testing Nyquist Design" << std::endl;
  std::cout << "======================================" << std::endl;

  // G(s) = 1 / (s + 1)
  TransferFunction transfer_function({1}, {1, 1});
  NyquistDesign nyquist_design(transfer_function);

  // Test 7: Lead-Lag compensated response
  std::cout << "Test 7 - Lead-Lag Compensated Response" << std::endl;

  // G(s) = 1 / ((s + 1)(s + 4))
  //      = 1 / (s^2 + 5s + 4)
  TransferFunction lead_lag_transfer_function({1}, {1, 5, 4});
  NyquistDesign lead_lag_design(lead_lag_transfer_function);

  // Lead: (s + 1) / (s + 2)
  // Lag:  (s + 4) / (s + 2)
  // Kc = 1, omega = 1
  std::complex<double> actual_response =
      lead_lag_design.CalculateLagLeadCompensatedResponse(
          1.0,
          1.0,
          1.0,
          2.0,
          4.0,
          2.0);

  std::complex<double> expected_response(0.12, -0.16);

  std::cout << "Expected response: "
            << expected_response << std::endl;

  std::cout << "Actual response:   "
            << actual_response << std::endl;

  std::cout << std::endl;
}

void ExportLeadNyquistDesign() {
  // Define the original plant
  TransferFunction plant({10}, {1, 6, 11, 6});

  // Construct the NyquistDesign object
  NyquistDesign design(plant);

  // Create the lead compensator
  double compensator_gain = 1.0, lead_zero = 1.0, lead_pole = 5.0;

  // Define the frequency sampling
  double max_frequency = 100.0;
  int num_samples = 10000;
  double freq_step = max_frequency / (num_samples - 1);

  // Open the CSV file
  std::ofstream output_file("../output/nyquist_lead_design.csv");
  if (!output_file.is_open())
    throw std::runtime_error("Could not open Nyquist lead design output file.");

  // Write to the CSV file the column names
  output_file << "frequency," << "original_real," << "original_imaginary," << "compensated_real," << "compensated_imaginary" << std::endl;

  // Sweep through the frequencies
  for (int i = 0; i < num_samples; i++) {
    // Determine the current angular frequency
    double omega = i * freq_step;

    // Construct complex variable s
    std::complex<double> s(0.0, omega);

    // Evaluate the uncompensated plant
    std::complex<double> original_response = plant.Evaluate(s);

    // Evaluate the lead-compensated plant
    std::complex<double> compensated_response = design.CalculateLeadCompensatedResponse(omega, compensator_gain, lead_zero, lead_pole);

    // Write the frequency sample to the CSV
    output_file << omega << "," << original_response.real() << "," << original_response.imag() << "," << compensated_response.real() << "," << compensated_response.imag() << std::endl;
  }

  // Close the file and return a success
  output_file.close();
  std::cout << "Lead Nyquist design data exported successfully.";
}

void ExportLagNyquistDesign() {
  // Define the original plant
  TransferFunction plant({10}, {1, 6, 11, 6});

  // Construct NyquistDesign using the original plant
  NyquistDesign design(plant);

  // Define the lag compensators
  double compensator_gain = 1.0;

  double lag_1_zero = 0.4, lag_1_pole = 0.1;
  double lag_2_zero = 1.0, lag_2_pole = 0.5;
  double lag_3_zero = 10.0, lag_3_pole = 2.0;

  // Define the frequency sampling
  double min_frequency = 0.0001;
  double max_frequency = 100.0;
  int num_samples = 10000;
  
  double log_min = std::log10(min_frequency), log_max = std::log10(max_frequency);
  double log_step = (log_max - log_min) / (num_samples - 1);

  // Open the lag CSV
  std::ofstream output_file("../output/nyquist_lag_design.csv");
  if (!output_file.is_open())
    throw std::runtime_error("Could not open Nyquist lag design output file.");

  // Write to the CSV the column names
  output_file << "frequency," << "original_real," << "original_imaginary," << "lag_1_real," << "lag_1_imaginary," << "lag_2_real," << "lag_2_imaginary," << "lag_3_real," << "lag_3_imaginary"  << std::endl;

  // Sweep from omega = 10^{-4} to omega = 100
  for (int i = 0; i < num_samples; i++) {
    double omega = std::pow(10.0, log_min + i * log_step);

    // Complex complex variable s
    std::complex<double> s(0, omega);

    // Evaluate the original transfer function
    std::complex<double> original_response = plant.Evaluate(s);

    // Evaluate the transfer function for each of the Lag Compensated Response
    std::complex<double> lag_1_response = design.CalculateLagCompensatedResponse(omega, compensator_gain, lag_1_zero, lag_1_pole);
    std::complex<double> lag_2_response = design.CalculateLagCompensatedResponse(omega, compensator_gain, lag_2_zero, lag_2_pole);
    std::complex<double> lag_3_response = design.CalculateLagCompensatedResponse(omega, compensator_gain, lag_3_zero, lag_3_pole);

    // Export the corresponding points
    output_file << omega << ","
            << original_response.real() << ","
            << original_response.imag() << ","
            << lag_1_response.real() << ","
            << lag_1_response.imag() << ","
            << lag_2_response.real() << ","
            << lag_2_response.imag() << ","
            << lag_3_response.real() << ","
            << lag_3_response.imag()
            << std::endl;
  }

  output_file.close();
  std::cout << "Lag Nyquist design data exported successfully.";
}

void ExportLagLeadNyquistDesign() {
  // Define the original plant
  TransferFunction plant({10}, {1, 6, 11, 6});

  // Construct NyquistDesign using the original plant
  NyquistDesign design(plant);
  
  // ---- Define the Lag-Lead compensators
  double compensator_gain = 1.0;

  // Lead-Lag 1
  double lead_1_zero = 1.0;
  double lead_1_pole = 3.0;
  double lag_1_zero = 0.4;
  double lag_1_pole = 0.1;

  // Lead-Lag 2
  double lead_2_zero = 1.0;
  double lead_2_pole = 5.0;
  double lag_2_zero = 1.0;
  double lag_2_pole = 0.5;

  // Lead-Lag 3
  double lead_3_zero = 0.5;
  double lead_3_pole = 5.0;
  double lag_3_zero = 2.0;
  double lag_3_pole = 0.5;

  // Define the logarithmic sweep
  double min_frequency = 0.0001;
  double max_frequency = 100.0;
  int num_samples = 10000;

  double log_min = std::log10(min_frequency), log_max = std::log10(max_frequency);
  double log_step = (log_max - log_min) / (num_samples - 1); 
  
  // Open the Lag-Lead compensation file
  std::ofstream output_file("../output/nyquist_lag_lead_design.csv");
  if (!output_file.is_open())
    throw std::runtime_error("Could not open Nyquist lag-lead design output file.");

  // Write to the CSV the column names
  output_file << "frequency," << "original_real," << "original_imaginary," << "lag_lead_1_real," << "lag_lead_1_imaginary," << "lag_lead_2_real," << "lag_lead_2_imaginary," << "lag_lead_3_real," << "lag_lead_3_imaginary"  << std::endl;

  // Sweep from omega = 10^{-4} to omega = 100
  for (int i = 0; i < num_samples; i++) {
    double omega = std::pow(10.0, log_min + i * log_step);

    // Complex complex variable s
    std::complex<double> s(0, omega);

    // Evaluate the original transfer function
    std::complex<double> original_response = plant.Evaluate(s);

    // Evaluate the transfer function for each of the Lag-Lead Compensated Response
    std::complex<double> lag_lead_1_response = design.CalculateLagLeadCompensatedResponse(omega, compensator_gain, lead_1_zero, lead_1_pole, lag_1_zero, lag_1_pole);
    std::complex<double> lag_lead_2_response = design.CalculateLagLeadCompensatedResponse(omega, compensator_gain, lead_2_zero, lead_2_pole, lag_2_zero, lag_2_pole);
    std::complex<double> lag_lead_3_response = design.CalculateLagLeadCompensatedResponse(omega, compensator_gain, lead_3_zero, lead_3_pole, lag_3_zero, lag_3_pole);

    // Export the corresponding points
    output_file << omega << ","
            << original_response.real() << ","
            << original_response.imag() << ","
            << lag_lead_1_response.real() << ","
            << lag_lead_1_response.imag() << ","
            << lag_lead_2_response.real() << ","
            << lag_lead_2_response.imag() << ","
            << lag_lead_3_response.real() << ","
            << lag_lead_3_response.imag()
            << std::endl;
  }

  output_file.close();
  std::cout << "Lag-Lead Nyquist design data exported successfully.";  
}

void TestConfigLoader() {
    const std::vector<std::string> filenames = {
        "../configs/tests/empty_name.json",
        "../configs/tests/empty_numerator.json",
        "../configs/tests/empty_denominator.json",
        "../configs/tests/zero_leading_denominator.json",
        "../configs/tests/missing_denominator.json",
        "../configs/tests/invalid_coefficient_type.json",
        "../configs/tests/malformed_json.json",
        "../configs/tests/nonexistent.json"
    };

    for (const std::string& filename : filenames) {
        std::cout << "Testing: " << filename << '\n';

        try {
            ConfigLoader::LoadTransferFunctionConfig(filename);

            std::cout << "[FAIL] Invalid configuration accepted.\n";
        } catch (const std::exception& error) {
            std::cout << "[REJECTED] " << error.what() << '\n';
        }

        std::cout << '\n';
    }
}

bool TestConfiguredTransferFunction() {
  const TransferFunctionConfig config = ConfigLoader::LoadTransferFunctionConfig(
      "../configs/examples/basic_transfer_function.json");
  const TransferFunction system(config.numerator, config.denominator);

  const auto poles = system.GetPoles();
  const auto zeros = system.GetZeros();
  const bool stable = system.GetStability() == StabilityStatus::k_stable;
  const auto system_type = system.GetSystemType();
  const double dc_gain = system.Evaluate(0.0);

  std::cout << "Testing: " << config.name << "\nPoles:";
  for (const auto& pole : poles) {
    std::cout << ' ' << pole;
  }
  std::cout << "\nFinite zero count: " << zeros.size()
            << "\nStable: " << (stable ? "yes" : "no")
            << "\nSystem type: " << system_type
            << "\nDC gain: " << dc_gain << '\n';

  // G(s) = 1 / ((s + 1)(s + 2)). The solver may return either pole first.
  constexpr double kTolerance = 1e-9;
  const auto has_pole = [&](double expected) {
    return std::any_of(poles.begin(), poles.end(), [&](const auto& pole) {
      return std::abs(pole - expected) <= kTolerance;
    });
  };
  return poles.size() == 2 && has_pole(-1.0) && has_pole(-2.0) &&
         zeros.empty() && stable && system_type == 0 &&
         std::abs(dc_gain - 0.5) <= kTolerance;
}

namespace {

void PrintRoots(const char* label,
                const std::vector<std::complex<double>>& roots) {
  std::cout << label << ':';
  if (roots.empty()) {
    std::cout << " none";
  }
  for (const auto& root : roots) {
    std::cout << ' ' << root;
  }
  std::cout << '\n';
}

std::vector<double> GenerateDesignSweep(const NyquistDesignConfig& config) {
  if (config.frequency_spacing == FrequencySpacing::kLinear) {
    return FrequencyResponse::GenerateFrequencySweep(
        config.min_frequency, config.max_frequency, config.num_samples);
  }

  // Interpolate in log space and retain the exact configured endpoints.
  const double start = std::log(config.min_frequency);
  const double step = (std::log(config.max_frequency) - start) /
                      (config.num_samples - 1);
  std::vector<double> frequencies(config.num_samples);
  frequencies.front() = config.min_frequency;
  for (std::size_t i = 1; i + 1 < frequencies.size(); ++i) {
    frequencies[i] = std::exp(start + i * step);
  }
  frequencies.back() = config.max_frequency;
  return frequencies;
}

double ResolveGainFactor(const NyquistDesign& design,
                         const NyquistDesignConfig& config,
                         const CompensatorConfig& network) {
  const auto* search = std::get_if<GainSearchConfig>(&network.parameters);
  double gain;
  double peak;
  try {
    if (search) {
      gain = design.FindGainForResonantPeak(
          search->desired_peak, search->min_gain, search->max_gain,
          config.max_frequency, config.num_samples, search->tolerance,
          search->max_iterations);
    } else {
      gain = std::get<FixedGainConfig>(network.parameters).gain;
    }
    peak = design.CalculateResonantPeak(gain, config.max_frequency,
                                       config.num_samples);
    if (!std::isfinite(gain) || !std::isfinite(peak)) {
      throw std::runtime_error("Nonfinite gain or resonant peak.");
    }
  } catch (const std::exception& error) {
    throw std::runtime_error("Gain-factor network '" + network.name +
                             "': " + error.what());
  }

  std::cout << "Network: " << network.name << "\nGain: " << gain
            << "\nResonant peak: " << peak << '\n';
  if (search) {
    std::cout << "Target resonant peak: " << search->desired_peak << '\n';
  }
  return gain;
}

double ResolveNetworkGain(const NyquistDesign& design,
                          const NyquistDesignConfig& config,
                          const CompensatorConfig& network) {
  if (config.compensation_type == CompensationType::kGainFactor) {
    return ResolveGainFactor(design, config, network);
  }

  // The configured factors (s + zero)/(s + pole) have negative real roots.
  std::cout << "Network: " << network.name << '\n';
  if (const auto* single = std::get_if<SingleStageConfig>(&network.parameters)) {
    std::cout << "Gain: " << single->gain << "\nZero: " << -single->stage.zero
              << "\nPole: " << -single->stage.pole << '\n';
    return single->gain;
  }
  const auto& stages = std::get<LeadLagConfig>(network.parameters);
  std::cout << "Gain: " << stages.gain
            << "\nLead zero: " << -stages.lead.zero
            << "\nLead pole: " << -stages.lead.pole
            << "\nLag zero: " << -stages.lag.zero
            << "\nLag pole: " << -stages.lag.pole << '\n';
  return stages.gain;
}

std::complex<double> EvaluateDesignResponse(
    const NyquistDesign& design, CompensationType type,
    const CompensatorConfig& network, double gain, double omega,
    std::complex<double> original) {
  switch (type) {
    case CompensationType::kGainFactor:
      return gain * original;
    case CompensationType::kLead:
    case CompensationType::kLag: {
      const auto& stage = std::get<SingleStageConfig>(network.parameters).stage;
      if (type == CompensationType::kLead) {
        return design.CalculateLeadCompensatedResponse(
            omega, gain, stage.zero, stage.pole);
      }
      return design.CalculateLagCompensatedResponse(
          omega, gain, stage.zero, stage.pole);
    }
    case CompensationType::kLeadLag: {
      const auto& stages = std::get<LeadLagConfig>(network.parameters);
      return design.CalculateLagLeadCompensatedResponse(
          omega, gain, stages.lead.zero, stages.lead.pole,
          stages.lag.zero, stages.lag.pole);
    }
  }
  throw std::invalid_argument("Unsupported Nyquist compensation type.");
}

void ExportNyquistDesign(const TransferFunction& system,
                         const NyquistDesignConfig& config) {
  constexpr int kPrecision = std::numeric_limits<double>::max_digits10;
  const NyquistDesign design(system);
  std::cout << std::setprecision(kPrecision);
  if (config.compensation_type == CompensationType::kGainFactor) {
    std::cout << "Resonant peak sampling: " << config.num_samples
              << " linear samples from 0 to " << config.max_frequency << " rad/s\n";
  }
  std::cout << "CSV sweep: "
            << (config.frequency_spacing == FrequencySpacing::kLinear
                    ? "linear" : "logarithmic")
            << " from " << config.min_frequency << " to " << config.max_frequency
            << " rad/s\n";

  // Resolve every search before opening the CSV so a failed search preserves
  // any existing results. All networks share the same plant response.
  std::vector<double> gains;
  gains.reserve(config.compensators.size());
  for (const auto& network : config.compensators) {
    gains.push_back(ResolveNetworkGain(design, config, network));
  }
  const auto frequencies = GenerateDesignSweep(config);
  const FrequencyResponse response(system, frequencies);
  const auto& original = response.GetResponses();

  std::ofstream output(config.output_file);
  if (!output) {
    throw std::runtime_error("Could not open output file: " + config.output_file);
  }
  output << std::setprecision(kPrecision)
         << "network_index,network_name,gain,frequency,original_real,"
            "original_imaginary,compensated_real,compensated_imaginary\n";
  for (std::size_t i = 0; i < gains.size(); ++i) {
    const auto& network = config.compensators[i];
    for (std::size_t j = 0; j < frequencies.size(); ++j) {
      const auto compensated = EvaluateDesignResponse(
          design, config.compensation_type, network, gains[i], frequencies[j],
          original[j]);
      if (!std::isfinite(compensated.real()) ||
          !std::isfinite(compensated.imag())) {
        throw std::runtime_error("Nonfinite response for network: " + network.name);
      }
      // Double embedded quotes to keep each network name in one CSV field.
      output << i + 1 << ',' << std::quoted(network.name, '"', '"') << ',' << gains[i]
             << ',' << frequencies[j] << ',' << original[j].real() << ','
             << original[j].imag() << ',' << compensated.real() << ','
             << compensated.imag() << '\n';
    }
  }
  output.close();
  if (!output) {
    throw std::runtime_error("Failed to write output file: " + config.output_file);
  }
  std::cout << "Nyquist design exported to: " << config.output_file << '\n';
}

void AnalyzeTransferFunction(const TransferFunction& system,
                             const TransferFunctionConfig& config) {
  std::cout << "System: " << config.name << '\n';
  PrintRoots("Poles", system.GetPoles());
  PrintRoots("Zeros", system.GetZeros());
  system.PrintStability();
  std::cout << "System type: " << system.GetSystemType() << '\n';

  // Use the limit when direct substitution at s = 0 would divide by zero.
  const double dc_gain = config.denominator.back() == 0.0
                             ? system.LimitAtOriginAfterDividingBySPower(0)
                             : system.Evaluate(0.0);
  std::cout << "DC gain: " << dc_gain << '\n';
}

bool IsZeroPolynomial(const std::vector<double>& coefficients) {
  return std::all_of(coefficients.begin(), coefficients.end(),
                     [](double coefficient) { return coefficient == 0.0; });
}

void CheckFiniteCoefficients(const TransferFunction& system) {
  const auto finite = [](const std::vector<double>& coefficients) {
    return std::all_of(coefficients.begin(), coefficients.end(),
                       [](double value) { return std::isfinite(value); });
  };
  if (!finite(system.GetNumerator()) || !finite(system.GetDenominator())) {
    throw std::runtime_error("Transfer function coefficients are nonfinite.");
  }
}

TransferFunction GetClosedLoopCharacteristicForm(
    const TransferFunction& forward, const TransferFunction& feedback_path,
    const TransferFunction& loop) {
  if (IsZeroPolynomial(forward.GetNumerator())) {
    return TransferFunction({0.0}, {1.0});
  }
  if (IsZeroPolynomial(feedback_path.GetNumerator())) {
    return forward;
  }

  // With G = N_G/D_G and H = N_H/D_H, the denominator of L/(1 + L)
  // is also the characteristic denominator of T = G/(1 + L).
  // Its numerator N_G D_H omits the redundant D_G from the division.
  const TransferFunction closed_loop_ratio = loop.Feedback();
  const TransferFunction numerator = forward.Series(
      TransferFunction(feedback_path.GetDenominator(), {1.0}));
  return TransferFunction(numerator.GetNumerator(),
                          closed_loop_ratio.GetDenominator());
}

std::optional<double> GetFiniteDcGain(const TransferFunction& system) {
  const auto numerator = system.GetNumerator();
  const auto denominator = system.GetDenominator();
  const auto nonzero = [](double coefficient) { return coefficient != 0.0; };
  const auto numerator_term =
      std::find_if(numerator.rbegin(), numerator.rend(), nonzero);
  const auto denominator_term =
      std::find_if(denominator.rbegin(), denominator.rend(), nonzero);
  if (denominator_term == denominator.rend()) {
    return std::nullopt;
  }
  if (numerator_term == numerator.rend()) {
    return 0.0;
  }

  // Compare the lowest nonzero powers of s to take the limit at the origin.
  const auto numerator_power = numerator_term - numerator.rbegin();
  const auto denominator_power = denominator_term - denominator.rbegin();
  if (numerator_power > denominator_power) {
    return 0.0;
  }
  if (numerator_power < denominator_power) {
    return std::nullopt;
  }
  const double gain = *numerator_term / *denominator_term;
  return std::isfinite(gain) ? std::optional<double>(gain) : std::nullopt;
}

void AnalyzeFeedbackParameterSensitivity(
    const FeedbackSystem& feedback, const TransferFunction& closed_loop,
    const FeedbackParameterSensitivityConfig& config) {
  const auto make_model = [&config](
      const std::optional<SensitivityPolynomials>& polynomials)
      -> std::optional<SensitivityAnalysis> {
    if (!polynomials) {
      return std::nullopt;
    }
    return SensitivityAnalysis(polynomials->a_1, polynomials->a_2,
                               polynomials->a_3, polynomials->a_4,
                               config.k_parameter);
  };
  const auto forward_model = make_model(config.forward_path);
  const auto feedback_model = make_model(config.feedback_path);

  const bool zero_response = IsZeroPolynomial(closed_loop.GetNumerator());
  const bool zero_feedback =
      IsZeroPolynomial(feedback.GetFeedbackPath().GetNumerator());
  std::optional<TransferFunction> forward_contribution;
  std::optional<TransferFunction> feedback_contribution;
  std::optional<TransferFunction> combined;
  if (!zero_response) {
    const TransferFunction zero({0.0}, {1.0});
    forward_contribution = forward_model
        ? feedback.GetForwardParameterSensitivity(*forward_model) : zero;
    if (!feedback_model) {
      feedback_contribution = zero;
    } else if (!zero_feedback) {
      feedback_contribution =
          feedback.GetFeedbackParameterSensitivity(*feedback_model);
    }
    if (feedback_contribution) {
      if (forward_model && feedback_model) {
        combined = feedback.GetCombinedParameterSensitivity(*forward_model,
                                                             *feedback_model);
      } else {
        combined = forward_model ? forward_contribution : feedback_contribution;
      }
    }
  }

  const auto print_contribution = [](
      const char* label, const std::optional<TransferFunction>& contribution) {
    std::cout << label << '\n';
    if (contribution) {
      CheckFiniteCoefficients(*contribution);
      contribution->Print();
    } else {
      std::cout << "Undefined\n";
    }
  };
  std::cout << "Closed-loop parameter sensitivity\n"
            << "Nominal parameter k: " << config.k_parameter << '\n';
  if (zero_response) {
    std::cout << "The nominal closed-loop response is identically zero.\n";
  } else if (feedback_model && zero_feedback) {
    std::cout << "The parameterized feedback path is identically zero at "
                 "the nominal parameter. Its normalized sensitivity is "
                 "undefined.\n";
  }
  print_contribution("Forward contribution", forward_contribution);
  print_contribution("Feedback contribution", feedback_contribution);
  print_contribution("Combined parameter sensitivity", combined);
}

void AnalyzeFeedbackSystem(const TransferFunction& forward,
                           const FeedbackSystemConfig& config) {
  const TransferFunction feedback_path(config.feedback_path.numerator,
                                       config.feedback_path.denominator);
  const TransferFunction desired(config.desired_transfer_function.numerator,
                                 config.desired_transfer_function.denominator);
  const FeedbackSystem feedback(forward, feedback_path, desired);

  const TransferFunction loop = feedback.GetLoopTransferFunction();
  const TransferFunction closed_loop = feedback.GetClosedLoopTransferFunction();
  const TransferFunction error = feedback.GetTransferError();
  const TransferFunction forward_sensitivity =
      feedback.GetForwardPathSensitivity();
  const TransferFunction feedback_sensitivity =
      feedback.GetFeedbackPathSensitivity();
  const TransferFunction characteristic =
      GetClosedLoopCharacteristicForm(forward, feedback_path, loop);
  for (const auto* system : {&loop, &closed_loop, &error, &characteristic,
                             &forward_sensitivity, &feedback_sensitivity}) {
    CheckFiniteCoefficients(*system);
  }

  const auto poles = characteristic.GetPoles();
  const auto zeros = characteristic.GetZeros();
  const auto finite_root = [](const std::complex<double>& root) {
    return std::isfinite(root.real()) && std::isfinite(root.imag());
  };
  if (!std::all_of(poles.begin(), poles.end(), finite_root) ||
      !std::all_of(zeros.begin(), zeros.end(), finite_root)) {
    throw std::runtime_error("Closed-loop pole or zero calculation is nonfinite.");
  }

  std::cout << "\nFeedback system analysis\n"
            << std::setprecision(std::numeric_limits<double>::max_digits10)
            << "Open-loop transfer function L(s) = G(s)H(s)\n";
  loop.Print();
  std::cout << "Closed-loop transfer function T(s) = G(s)/(1 + L(s))\n";
  closed_loop.Print();
  std::cout << "Transfer error E(s) = Td(s) - T(s)\n";
  error.Print();

  std::cout << "Closed-loop properties (characteristic form)\n";
  PrintRoots("Closed-loop poles", poles);
  if (IsZeroPolynomial(characteristic.GetNumerator())) {
    std::cout << "Closed-loop zeros: undefined (zero transfer function)\n";
  } else {
    PrintRoots("Closed-loop zeros", zeros);
  }
  switch (characteristic.GetStability()) {
    case StabilityStatus::k_stable:
      std::cout << "Closed-loop stability: Stable\n";
      break;
    case StabilityStatus::k_marginally_stable:
      std::cout << "Closed-loop stability: Marginally stable\n";
      break;
    case StabilityStatus::k_unstable:
      std::cout << "Closed-loop stability: Unstable\n";
      break;
  }
  const auto dc_gain = GetFiniteDcGain(characteristic);
  std::cout << "Closed-loop DC gain: ";
  if (dc_gain) {
    std::cout << *dc_gain << '\n';
  } else {
    std::cout << "undefined (no finite value at s = 0)\n";
  }

  std::cout << "Transfer-error constants from E(s) = Td(s) - T(s)\n"
            << "Each constant is the reciprocal of the origin limit of "
               "E(s), E(s)/s, or E(s)/s^2, respectively.\n"
            << "Conventional static error constants use the open-loop "
               "transfer function.\n"
            << "Step (Ks): " << feedback.GetStepErrorConstant() << '\n'
            << "Ramp (Kr): " << feedback.GetRampErrorConstant() << '\n'
            << "Parabolic (Kpa): " << feedback.GetParabolicErrorConstant()
            << '\n'
            << "Steady-state tracking requires the conditions of the "
               "final value theorem. An unstable closed loop may fail to "
               "converge.\n";

  std::cout << "Closed-loop path sensitivity\n";
  if (IsZeroPolynomial(closed_loop.GetNumerator())) {
    std::cout << "Normalized sensitivities are undefined for an identically "
                 "zero closed-loop response. The formulas below are formal "
                 "limits.\n";
  } else if (IsZeroPolynomial(feedback_path.GetNumerator())) {
    std::cout << "Normalized feedback-path sensitivity is undefined at "
                 "identically zero feedback. The feedback formula below "
                 "gives its formal limit.\n";
  }
  std::cout << "Forward-path sensitivity S_G(s) = 1/(1 + L(s))\n";
  forward_sensitivity.Print();
  std::cout << "Feedback-path sensitivity S_H(s) = -L(s)/(1 + L(s))\n";
  feedback_sensitivity.Print();

  if (config.parameter_sensitivity && config.parameter_sensitivity->enabled) {
    AnalyzeFeedbackParameterSensitivity(feedback, closed_loop,
                                        *config.parameter_sensitivity);
  }
}

void AnalyzeParameterSensitivity(const SensitivityConfig& config) {
  const SensitivityAnalysis model(config.a_1, config.a_2, config.a_3,
                                  config.a_4, config.k_parameter);
  const TransferFunction nominal = model.GetNominalTransferFunction();
  std::cout << "\nParameter sensitivity (independent model)\n"
            << std::setprecision(std::numeric_limits<double>::max_digits10)
            << "T(s,k) = (A_1(s) + k*A_2(s))/(A_3(s) + k*A_4(s))\n"
            << "Nominal parameter k: " << config.k_parameter << '\n'
            << "Nominal transfer function T(s,k)\n";
  nominal.Print();

  if (IsZeroPolynomial(nominal.GetNumerator())) {
    std::cout << "Normalized parameter sensitivity: undefined "
                 "(zero nominal transfer function)\n";
    return;
  }

  const TransferFunction sensitivity = model.GetTransferFunctionSensitivity();
  CheckFiniteCoefficients(sensitivity);
  std::cout << "Normalized parameter sensitivity S_k(s) = (k/T) * dT/dk\n";
  sensitivity.Print();
}

struct PerformanceMeasurements {
  double steady_state_value;
  double overshoot;
  double percentage_overshoot;
  double delay_time;
  double rise_time;
  double settling_time;
};

void ExportPerformanceResponse(const PerformanceConfig& config,
                               const std::string& path) {
  std::ofstream output(path);
  if (!output) {
    throw std::runtime_error("Could not open performance response CSV: " + path);
  }
  output << std::setprecision(std::numeric_limits<double>::max_digits10)
         << "time,response\n";
  for (std::size_t i = 0; i < config.time_values.size(); ++i) {
    output << config.time_values[i] << ',' << config.response_values[i] << '\n';
  }
  output.close();
  if (!output) {
    throw std::runtime_error("Failed to write performance response CSV: " + path);
  }
  std::cout << "Performance response exported to: " << path << '\n';
}

void ExportPerformanceMetrics(const PerformanceAnalysis& analysis,
                              const PerformanceMeasurements& measurements,
                              double settling_tolerance_percent,
                              const std::string& path) {
  const double nan = std::numeric_limits<double>::quiet_NaN();
  const PerformanceAnalysis::Sample missing_sample{nan, nan};
  const bool has_reference = std::isfinite(measurements.overshoot);
  const auto thresholds = has_reference
      ? analysis.GetResponseThresholds()
      : PerformanceAnalysis::ResponseThresholds{nan, nan, nan};
  const auto peak = has_reference ? analysis.GetPeakSample() : missing_sample;
  const auto delay = std::isfinite(measurements.delay_time)
      ? analysis.GetDelaySample() : missing_sample;
  const auto rise = std::isfinite(measurements.rise_time)
      ? analysis.GetRiseSamples()
      : PerformanceAnalysis::RiseSamples{missing_sample, missing_sample};
  const bool has_settling_time = std::isfinite(measurements.settling_time);
  const auto settling = has_settling_time
      ? analysis.GetSettlingSample(settling_tolerance_percent) : missing_sample;
  const auto band = has_settling_time
      ? analysis.GetSettlingBand(settling_tolerance_percent)
      : PerformanceAnalysis::SettlingBand{nan, nan};

  std::ofstream output(path);
  if (!output) {
    throw std::runtime_error("Could not open performance metrics CSV: " + path);
  }
  output << std::setprecision(std::numeric_limits<double>::max_digits10)
         << "steady_state_value,overshoot,percentage_overshoot,delay_time,"
            "rise_time,settling_time,settling_tolerance_percent,threshold_10,"
            "threshold_50,threshold_90,peak_time,peak_response,delay_response,"
            "rise_start_time,rise_start_response,rise_end_time,"
            "rise_end_response,settling_response,settling_lower_bound,"
            "settling_upper_bound\n";
  const double values[] = {
      measurements.steady_state_value, measurements.overshoot,
      measurements.percentage_overshoot, measurements.delay_time,
      measurements.rise_time, measurements.settling_time,
      settling_tolerance_percent, thresholds.ten_percent,
      thresholds.fifty_percent, thresholds.ninety_percent,
      peak.time, peak.response, delay.response, rise.start.time,
      rise.start.response, rise.end.time, rise.end.response, settling.response,
      band.lower, band.upper};
  const char* separator = "";
  for (double value : values) {
    output << separator;
    if (std::isfinite(value)) {
      output << value;
    } else {
      output << "NaN";
    }
    separator = ",";
  }
  output << '\n';
  output.close();
  if (!output) {
    throw std::runtime_error("Failed to write performance metrics CSV: " + path);
  }
  std::cout << "Performance metrics exported to: " << path << '\n';
}

void AnalyzeTimeDomainPerformance(const PerformanceConfig& config) {
  const PerformanceAnalysis analysis(config.time_values, config.response_values);
  std::cout << "\nTime-domain performance\n";
  if (config.simulation_source) {
    const auto& source = *config.simulation_source;
    const bool euler = source.method == IntegrationMethod::kEuler;
    std::cout << "Input source: current simulation (" << (euler ? "Euler" : "RK4")
              << ", response column " << std::quoted(source.response_column)
              << ")\n";
  } else if (config.csv_source) {
    const auto& source = *config.csv_source;
    std::cout << "Input source: CSV " << std::quoted(source.input_file)
              << " (time column " << std::quoted(source.time_column)
              << ", response column " << std::quoted(source.response_column)
              << ")\n";
  } else {
    std::cout << "Input source: inline JSON samples\n";
  }
  std::cout << "The final response sample estimates steady state. It does not "
               "establish convergence. Periodic, divergent, short or sparsely "
               "sampled responses can give misleading results. Reported times "
               "describe only the sampled record.\n"
            << "Steady-state estimate (final sample): "
            << analysis.GetSteadyStateValue() << '\n'
            << "Settling tolerance: " << config.settling_tolerance_percent
            << "%\n";

  const auto report = [](const char* label, const auto& calculate) -> double {
    try {
      const double value = calculate();
      if (!std::isfinite(value)) {
        throw std::runtime_error(std::string(label) +
                                 " calculation produced a nonfinite result.");
      }
      std::cout << label << ": " << value << '\n';
      return value;
    } catch (const PerformanceAnalysis::UndefinedMeasurement& error) {
      std::cout << label << ": undefined (" << error.what() << ")\n";
    } catch (const PerformanceAnalysis::MeasurementUnavailable& error) {
      std::cout << label << ": unavailable (" << error.what() << ")\n";
    }
    return std::numeric_limits<double>::quiet_NaN();
  };
  const PerformanceMeasurements measurements{
      analysis.GetSteadyStateValue(),
      report("Overshoot", [&] { return analysis.GetOvershoot(); }),
      report("Percentage overshoot", [&] { return analysis.GetPercentOvershoot(); }),
      report("Delay time", [&] { return analysis.GetDelayTime(); }),
      report("Rise time", [&] { return analysis.GetRiseTime(); }),
      report("Settling time", [&] {
        return analysis.GetSettlingTime(config.settling_tolerance_percent);
      })};
  if (config.response_output_file) {
    ExportPerformanceResponse(config, *config.response_output_file);
  }
  if (config.metrics_output_file) {
    ExportPerformanceMetrics(analysis, measurements,
                             config.settling_tolerance_percent,
                             *config.metrics_output_file);
  }
}

void RunTransferFunctionAnalyses(const SimulationConfig& config) {
  const TransferFunction system(config.system.numerator,
                                config.system.denominator);
  const bool analyze_feedback =
      config.feedback_system && config.feedback_system->enabled;
  if (analyze_feedback) {
    std::cout << "Open-loop forward path G(s)\n";
  }
  AnalyzeTransferFunction(system, config.system);

  if (config.frequency_response && config.frequency_response->enabled) {
    ExportFrequencyResponseData(system, *config.frequency_response);
  }
  if (config.nyquist && config.nyquist->enabled) {
    ExportNyquistData(system, *config.nyquist);
  }
  if (config.nyquist_design && config.nyquist_design->enabled) {
    ExportNyquistDesign(system, *config.nyquist_design);
  }
  if (analyze_feedback) {
    try {
      AnalyzeFeedbackSystem(system, *config.feedback_system);
    } catch (const std::invalid_argument& error) {
      throw std::runtime_error(
          std::string("Feedback system analysis could not construct "
                      "a transfer function: ") + error.what());
    }
  }
}

void ExportSimulation(const DynamicalSystem& system,
                      const PhysicalSimulationConfig& config,
                      const IntegrationConfig& run,
                      PerformanceConfig* capture) {
  std::ofstream output(run.output_file);
  if (!output) {
    throw std::runtime_error("Could not open simulation CSV: " + run.output_file);
  }
  StateVector state(config.initial_state);
  double time = config.start_time;
  EulerIntegration euler;
  RK4Integration rk4;
  const bool use_euler = run.method == IntegrationMethod::kEuler;
  output << std::setprecision(std::numeric_limits<double>::max_digits10)
         << "time";
  for (const auto& column : config.StateColumns()) {
    output << ',' << column;
  }
  output << '\n';

  if (capture) {
    capture->time_values.reserve(config.num_steps + 1);
    capture->response_values.reserve(config.num_steps + 1);
  }

  const auto write_sample = [&]() {
    output << time;
    for (std::size_t j = 0; j < state.Size(); ++j) {
      output << ',' << state[j];
    }
    output << '\n';
    if (!output) {
      throw std::runtime_error("Failed to write simulation CSV: " + run.output_file);
    }
    // Keep the exact samples emitted by this run, including both endpoints.
    if (capture) {
      capture->time_values.push_back(time);
      const auto index = capture->simulation_source->state_index;
      capture->response_values.push_back(state[index]);
    }
  };

  write_sample();
  for (std::size_t i = 1; i <= config.num_steps; ++i) {
    // Index the grid from the start to avoid cumulative time drift. Both
    // methods advance over the actual interval between exported samples.
    const double next_time = i == config.num_steps
                                 ? config.end_time
                                 : std::fma(i, config.time_step, config.start_time);
    if (next_time <= time || next_time > config.end_time) {
      throw std::runtime_error("Cannot represent distinct simulation times.");
    }
    const double dt = next_time - time;
    state = use_euler ? euler.Integrate(system, state, time, dt)
                      : rk4.Integrate(system, state, time, dt);
    for (std::size_t j = 0; j < state.Size(); ++j) {
      if (!std::isfinite(state[j])) {
        throw std::runtime_error("Nonfinite simulation state at step " +
                                 std::to_string(i) + " in " + run.output_file);
      }
    }
    time = next_time;
    write_sample();
  }
  output.close();
  if (!output) {
    throw std::runtime_error("Failed to write simulation CSV: " + run.output_file);
  }
  std::cout << (use_euler ? "Euler" : "RK4") << " exported "
            << config.num_steps + 1 << " samples to " << run.output_file << '\n';
}

std::unique_ptr<InputSignal> MakeInputSignal(const InputSignalConfig& config) {
  if (const auto* constant = std::get_if<ConstantSignalConfig>(&config)) {
    return std::make_unique<ConstantSignal>(constant->amplitude);
  }
  if (const auto* step = std::get_if<StepSignalConfig>(&config)) {
    return std::make_unique<StepSignal>(step->amplitude, step->start_time);
  }
  if (const auto* ramp = std::get_if<RampSignalConfig>(&config)) {
    return std::make_unique<RampSignal>(ramp->slope, ramp->start_time);
  }
  if (const auto* sine = std::get_if<SineSignalConfig>(&config)) {
    return std::make_unique<SineSignal>(sine->amplitude, sine->angular_frequency);
  }
  const auto& pulse = std::get<ImpulseSignalConfig>(config);
  return std::make_unique<ImpulseSignal>(pulse.amplitude, pulse.start_time,
                                         pulse.end_time);
}

void RunPhysicalSimulation(const PhysicalSimulationConfig& config,
                           std::optional<PerformanceConfig>& performance) {
  std::cout << "Simulation: " << config.name << '\n';
  const auto run = [&config, &performance](const DynamicalSystem& system) {
    for (const auto& integration : config.integration_methods) {
      PerformanceConfig* capture = nullptr;
      if (performance && performance->enabled && performance->simulation_source &&
          performance->simulation_source->method == integration.method) {
        capture = &*performance;
      }
      ExportSimulation(system, config, integration, capture);
    }
  };
  if (const auto* decay = std::get_if<FirstOrderDecayConfig>(&config.model)) {
    run(FirstOrderDecay(decay->decay_rate));
  } else if (const auto* oscillator =
                 std::get_if<HarmonicOscillatorConfig>(&config.model)) {
    run(HarmonicOscillator(oscillator->angular_frequency));
  } else if (const auto* damped =
                 std::get_if<DampedOscillatorConfig>(&config.model)) {
    run(DampedOscillator(damped->damping_coefficient, damped->stiffness));
  } else if (const auto* forced =
                 std::get_if<ForcedOscillatorConfig>(&config.model)) {
    // Both driven models borrow their signal throughout all method runs.
    const auto signal = MakeInputSignal(forced->input_signal);
    run(ForcedOscillator(forced->damping_coefficient, forced->stiffness, *signal));
  } else {
    const auto& circuit = std::get<RLCCircuitConfig>(config.model);
    const auto signal = MakeInputSignal(circuit.input_signal);
    run(RLCCircuit(circuit.resistance, circuit.inductance, circuit.capacitance,
                   *signal));
  }
}

}  // namespace

int main(int argc, char* argv[]) {
    if (argc != 2 || argv[1][0] == '\0') {
        std::cerr << "Usage: " << argv[0] << " <config.json>\n";
        return 2;
    }

    try {
        SimulationConfig config =
            ConfigLoader::LoadSimulationConfig(argv[1]);

        if (config.HasSystem()) {
            RunTransferFunctionAnalyses(config);
        }
        if (config.simulation) {
            RunPhysicalSimulation(*config.simulation, config.performance);
        }
        if (config.sensitivity && config.sensitivity->enabled) {
            AnalyzeParameterSensitivity(*config.sensitivity);
        }
        if (config.performance && config.performance->enabled) {
            AnalyzeTimeDomainPerformance(*config.performance);
        }

    } catch (const std::exception& error) {
        std::cerr << "Error: " << error.what() << '\n';
        return 1;
    }

    return 0;
}
