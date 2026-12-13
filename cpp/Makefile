CXX := g++
JSON_INCLUDE := $(shell brew --prefix nlohmann-json)/include
CXXFLAGS := -Wall -Werror -std=c++17 -Iinclude -I$(JSON_INCLUDE)

all: simulation

simulation: src/main.cc \
	src/StateVector.cc \
	src/FirstOrderDecay.cc \
	src/EulerIntegration.cc \
	src/HarmonicOscillator.cc \
	src/RK4Integration.cc \
	src/DampedOscillator.cc \
	src/ForcedOscillator.cc \
	src/SineSignal.cc \
	src/StepSignal.cc \
	src/ConstantSignal.cc \
	src/RampSignal.cc \
	src/ImpulseSignal.cc \
	src/TransferFunction.cc \
	src/RLCCircuit.cc \
	src/SignalFlowGraph.cc \
	src/RouthTable.cc \
	src/FeedbackSystem.cc \
	src/SensitivityAnalysis.cc \
	src/PerformanceAnalysis.cc \
	src/FrequencyResponse.cc \
	src/NyquistAnalysis.cc \
	src/NyquistDesign.cc \
	src/ConfigLoader.cc
	$(CXX) $(CXXFLAGS) \
	src/main.cc \
	src/StateVector.cc \
	src/FirstOrderDecay.cc \
	src/EulerIntegration.cc \
	src/HarmonicOscillator.cc \
	src/RK4Integration.cc \
	src/DampedOscillator.cc \
	src/ForcedOscillator.cc \
	src/SineSignal.cc \
	src/StepSignal.cc \
	src/ConstantSignal.cc \
	src/RampSignal.cc \
	src/ImpulseSignal.cc \
	src/TransferFunction.cc \
	src/RLCCircuit.cc \
	src/SignalFlowGraph.cc \
	src/RouthTable.cc \
	src/FeedbackSystem.cc \
	src/SensitivityAnalysis.cc \
	src/PerformanceAnalysis.cc \
	src/FrequencyResponse.cc \
	src/NyquistAnalysis.cc \
	src/NyquistDesign.cc \
	src/ConfigLoader.cc \
	-o simulation

.PHONY: run
# Example: make run CONFIG=../configs/examples/basic_transfer_function.json
run: simulation
	./simulation "$$CONFIG"

clean:
	rm -f simulation
