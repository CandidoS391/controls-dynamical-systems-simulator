# Computational Systems and EM Toolkit

This is a current work-in-process project that was started in the summer of 2026, in which using dynamical systems, Euler and RK4 Integration; the mathematics of feedback control systems - including dynamical systems, oscillators, transfer functions, etc - are simulated numerically using an Object-Oriented design language in C++ and visually displayed using Python/matplotlib.

## Repository
This repository spans across various directories that serve different functions. Here's how this repository is organized
```text
Computational_Systems_and_EM/
├── cpp/                        # Mathematical and numerical computation
├── python/                     # Data processing and visualization
├── configs/                    # Configuration files and examples
├── output/                     # Computational results and figures
├── report/                     # Mathematical and technical report
├── .gitignore
├── AGENTS.md
└── README.md
```

## How to Cite

If you use this toolkit's code, please cite the software and identify the Git
commit or release used. Citation metadata is provided in [CITATION.cff](CITATION.cff).

> Seneriches, Candido Manuel, IV. *Computational Systems and EM Toolkit*
> [Computer software]. https://github.com/CandidoS391/controls-dynamical-systems-simulator

For BibTeX users:

```bibtex
@misc{seneriches_computational_toolkit,
  author       = {Seneriches, IV, Candido Manuel},
  title        = {Computational Systems and {EM} Toolkit},
  howpublished = {Computer software},
  url          = {https://github.com/CandidoS391/controls-dynamical-systems-simulator},
  note         = {Specify the Git commit or release used}
}
```

If you also use the accompanying mathematical exposition, cite the
[technical report](report/) separately and identify the revision consulted:

> Seneriches, Candido Manuel, IV. *Computational Systems and EM Toolkit: Control
> Systems and Numerical Simulation*. Provisional technical report, in development.
> https://github.com/CandidoS391/controls-dynamical-systems-simulator/tree/main/report

The report is a work in progress, not a published or peer-reviewed paper.
No DOI or formal release date has been assigned in the current citation metadata.

# What is a Control System?
On a high level, a **control system** is an arrangement of physical parts, that command or regulate each other or other systems, whether its directly, or otherwise. Within engineering and other applied sciences, control systems are those systems whose main job is to regulate or command itself whether its actively or dynamically.

Within the theory of control systems, there's two categories a system can be classified, an open loop in which the control action is independent of the output of the system, and a closed-loop system, in which the control action is dependent. Open-loop systems have an ability to perform accurately based on the established input-output relation and are able to remain stable while instability is present, whereas closed-loop systems rely on the control's own actions to determine regulation, and thus are more conmmonly called *feedback control systems.*

In terms of representation, control systems and their physical components are represented via three ways:

- Differential equations and other mathematical relations
- Block Diagrams
- Signal Flow Graphs

With each representation being implemented in this project.

# Dynamical Systems and Oscillators
Using Euler's and RK4 Integration, Ordinary Differential Equations are solved numerically and produce the behvaior of dynamical systems that are shown through time-domain plots and phase portraits.

Below are the main oscillators being studied using this numerical simulator:

## The Harmonic Oscillator
defined as:

$$
\frac{\mathrm{d}x}{\mathrm{d}t} + kx = 0
$$

For $x(t)$ is the position at time $t$, $x'(t)$ represents the velocity, and $x''(t)$ is the acceleration at that time. Meanwhile $k$ represents the stiffness or restoring force coefficient of the oscillator. 

Here, the harmonic oscillator represents an ideal spring-mass system with energy being lost. As total energy remains constant, that leads in itself to a constant amplitude, which ultimately leads to the oscillator to continue oscillating forever.

This type of oscillator applies to various physical systems like a mass attached to a spring, a pendulum (with a small-angle approximation), and ideal LC circuits in electrical engineering.

## The Damped Oscillator
defined as:

$$
\frac{\mathrm{d}^2 x}{\mathrm{d}t^2} + c\frac{\mathrm{d}x}{\mathrm{d}t} + kx = 0
$$

Here with constants $c$ and $k$ representing the damping and stiffness coefficient respectively, now this oscillator represents a spring-mass system with some friction or resistance added on. With this friction applied, it causes the oscillator to lose energy and amplitude, causing motion to settle to equilibrium as $t \to \infty$, for $t$ denotes time.

As within the real-world, most phyiscal systems experience some form of damping - whether it is underdamped, or overdamped - the damped oscillator serves as the basis for stability analysis with many applications being found in the suspension of a car, RLC circuits with resistance, and in Mechanical vibrations with friction. 

## The Forced Oscillator
defined as:

$$
\frac{\mathrm{d}^2 x}{dt^2} + c\frac{\mathrm{d}x}{\mathrm{d}t} + kx = A\sin{\omega t}
$$

For $A$ is the forcing amplitude, and $\omega$ is the forcing angular frequency.

Here a damped system much like the oscillator in the previous section is subjected to some form of external input, such as the motion caused by an earthquake, or the driving AC voltage to an electrical circuit.

For this oscillator, the behaviors studied form the basis of control system theory as given some external input, the responses of the system such as the steady-state response (which studies the response of the system that does not approach 0) or the transient response (the complete opposite of the steady-state) can be studied to specify the control system performance.

# The Input Signals
This simulator besides oscillators also supports several input signal models that can be applied to the forced dynamical systems represented by the forced oscillator. These include the:

## Sine Signal
A sinusoidial input models periodic forcing applied to a system and is Denoted as:

```math
u(t)=A\sin(\omega t)
```

This signal is commonly used to study oscillatory behavior, resonance and frequency-dependent responses. Here, the amplitude $A$ controls the strenght of the forcing while the angular frequency $\omega$ determines how rapid the input oscillates. this signal has applications in:

- Mechanical vibrations
- AC electrical circuits
- Resonance Studies

## The Step Signal
A step response is used to measure how a dynamical system reacts to a sudden change in input. It is represented by the **Unit Step Function**, denoted as $u(t - t_0)$ and defined by:

$$
u(t - t_0) =
\begin{cases}
0 \quad & t \le 0 \\
1 \quad & t > 0
\end{cases}
$$

The step response is one of the most important tools in control systems engineering because it provides insight into a system's transient and steady-state behavior. For instance depending on the system's parameters, the response may exhibit behaviors such as:

- Overshooting
- Oscillations
- Settling Behavior
- Steady-State error

And it is used to study:

- Rise Time
- Peak Time
- Maximum Overshoot
- Settling Timne
- Steady-State Value

The applications of this signal include:

- Control-system testing
- Setpoint changes
- Motor Activation
- Stability Analyis

## The Constant Signal
A constant signal applies a fixed input to the system for the whole duration of the simulation. It is denoted as:

$$
u(t) = A
$$

this type of forcing is useful for stduying equilibrium behavior and long-term steady state responses, with applications including:

- Static loading
- constant force analysis
- DC voltage inputs
- Equilibrium studies

## The Ramp Signal
A ramp signal increases linearly with time after a specified starting point and is denoted as:

$$
u(t) =
\begin{cases}
0 \quad t < t_0 \\
m(t - t_0) \quad t \ge t_0
\end{cases}
$$

Unlike a step input, a ramp input grows gradually and continuously. Ramp responses are frequently used in control engineering to evaluate a system's ability to track changing inputs and to study steady-state tracking error. Applications include:

- Tracking performance analysis
- Guidance Systems
- Motion control
- Slowly increasing loads

## The Pulse Signal
A pulse signal applies a temporary input to the system for a finite duration (i.e from $t_{start}$ to $t_{end}$) before returning to zero. Such signal can be denoted as:

$$
u(t) =
\begin{cases}
0 \quad t < t_{start} \\
A \quad t_{start} \le t \le t_{end} \\
0 \quad t > t_{end}
\end{cases}
$$

This type of signal is useful for studying transient effects, distrubances, and the natural response of a system after external forcing is removed. Short pulse can also approximate impulse-like excitations. Applications include:

- Disturbance rejection studies
- Impact and shock loading
- Transient analysis
- Impulse-response approximations

# The Transfer Function
Besides Dynamical systems and oscillators, this project also covers transfer functions which describes the relationship between a system's input and output within an $s$-plane, found by transforming its given differential equation into an algebraic equation using a Laplace transform. By doing such transformation, transfer functions provide a convenient way to analyze and design dynamic systems.

Transfer functions serve as the basis of control system analysis as instead of having to solve directly a bunch of differential equations that govern a dynamical system, transfer functions simplify said differential equations into simple algebraic equations, which makes analyzing the stability, the frequency response, the feedback control, and the interconnections of the system, easier.

Within this project, a transfer function is represented by the `TransferFunction` class, and is defined as:

$$
G(s) = \frac{N(s)}{D(s)}
$$

in which within the class, $N(s)$, the numerator, and $D(s)$, the denominator are represented by two vectors.

Within the `TransferFunction` class, there are private helper functions that evaluates the polynomials $N(s)$ and $D(s)$ at a specified value $s$, evaluates the degree of the polynomials, as well as perform several operations including adding, subtracting, dividing, and taking the derivative of the polynomials.

## Zeros and Poles
In a transfer function, the terms **poles** and **zeros** refer to the roots of the denominator polynomial and numerator polynomial of the transfer function respectively. On one hand, poles represent the frequencies or conditions for where the system's output theoretically approaches infinity, and act as *attractors* for signals. On the other hand, zeros represent frequencies or conditions where the output is perfectly zero, and act as *repellors* for signals.

Poles are important as they determine the stability of the system (See Stability section for more detail), whereas zeros shape the transient response (e.g how fast a system reacts) and the frequency response.

For this project, the `TransferFunction` class include functions that calculate the poles and zeros of a transfer function by simply calculating the roots of polynomial, using a private helper.

Additionally, this project also allows for the graphing of poles and zeros, as through python's matplotlib graphing capabilities, a transfer functions poles and zeros can be graphed on a **pole-zero map**, in which poles are represented with an 'x', while zeros are represented with a circle. See the plotting files for an example.

## Stability of a Transfer Function
Within the study of transfer functions, the stability of said functions are critical as stability dictates whether a system's output remains bounded in response to an input. If a system is deemed *unstable*, the said system can produce outputs that grow exponentially, leading to unpredictable behavior in the control system.

The stability of transfer functions are determined by the system's poles, or in other words the roots of the denominator polynomial $D(s)$. By setting $D(s) = 0$, we get the **characteristic equation** of the transfer function, and by plotting it out on a **pole-zero map**, which sits on a complex $s$-plane, we can determine the following stabilities:

- If all poles of the system have stricly negative real parts (i.e they lay on the **Left-Half Plane** for $\text{Re}(s) < 0$>), that means the output decays over time and that the system is **stable**.
- If at least one pole has one positive real part (i.e there's a pole graphed on the **Right-Half Plane** for $\text{Re}(s) > 0$, then output will grow exponentially, deeming the system as **unstable**).
- If poles are situatied on the imaginary axis (i.e $\text{Re}(s) = 0$), then oscillations are sustained, and the system is **marginally stable**.

### Routh-Hurwitz Stability Criterion and Routh Tables
Whilst this project can calculate the roots $n^{th}$ order polynomials using the Durand-Kerner method, another way that the stability of a transfer function can be determined is via the **Routh-Hurwitz stability criterion**. Instead of calculating roots, this method uses a structured array called the **Routh table** based on the coefficients of the characteristic equation.

A Routh table is built in the following order:
- First the coefficients of the characteristic equations are arranged in descending powers of $s$ from $s^n$ to $s^0$.
- Next, the first two rows are populated with the coefficients in an alternating pattern.
- For all subsequent rows, they're calcualted by using a cross-multiplication determinant formula (divide by the leading term of the row directly above) until the table is complete.

#### Example Routh Table

Given the characteristic polynomial

$$
P\(s\) \= s\^3 \+ 6s\^2 \+ 11s \+ 6
$$

the corresponding Routh table is:

| Power of $s$ | Column 1 | Column 2 |
|----------------|----------|----------|
| $s^3$ | 1 | 11 |
| $s^2$ | 6 | 6 |
| $s^1$ | 10 | 0 |
| $s^0$ | 6 | 0 |

The first column is:

$$
1\,\\\;6\,\\\;10\,\\\;6
$$

Since there are no sign changes in the first column, the system is **stable**.

Once the table is filled, the stability is determined based only on the **first column** of the array:
- A system is stable if and only if every element in the first column is positive
- If there are changes in the sign of the elements in the first column, then the system is unstable. Furthermore, the exact number of sign changes equals the number of unstable poles that are located in the right half plane of the complex $s$-plane.
- If there exists a row of zeros within the table, then it signals that the system has roots on the imaginary axis and therefore the system is marginally stable.

In this project, Routh Tables have their own separate class, in which the table itself is built on a vector of vectors of double type. This class can:
- Construct Routh Tables from given characteristic polynomial coefficients.
- Classfy the systems based on the aforementioned classifications.
- Detect sign changes in the first column of the Routh table to determine the number of right-half-plane poles
- Handle zero first-colum elements using the epsilon substitution method.
- Handle rows of zeros using the auxiliary polynomial method.
- Print out a completed Routh table in a way that is readable to humans.

# How Systems are Represented
Within control system theory, there are two main ways of representing a control system, a block diagram and a signal flow graph.

A block diagram uses functional blocks, summing junctions and take-off points to visualize the flow of signals through subsystems. Looking more in detail:

- Blocks: Represent system components or operations.
- Summing Points: Circles where signals are either added or subtracted.
- Take-off Points: Locations where a signal branches off to multiple destinations.

A signal flow graph on the otherhand is more streamlined, consisting of only nodes that represent a signal/variable, and directional branches that represents the "branch gains" of the system. What makes flow graphs more advantageous compared to block diagrams is that using a flow graph allows engineers and mathematicians to compute the system's overall transfer function using something called **Mason's gain formula**, which is defined as:

$$
T = \frac{\sum_{i} P_i \Delta_{i}}{\Delta}
$$

in which three components are calculated:
- $P_i$ represents the $i$ number of forward paths, or the continuous, unidirectional paths from the input node to the output node
- $\Delta$ represents the determinant of the graph, which is calculated using all the loops in the signal flow graph, with the equation being: $\Delta = 1 - \sum (\text{Individual loop gains}) + \sum (\text{Gain products of all possible two non-touching loops}) - \sum (\text{Gain products of all possible three non-touching loops}) \ldots$
- $\Delta_{i}$ represents cofactor of the $i^{th}$ path of $\Delta$ for the portion of the graph that does **not touch** the $i^{th}$ forward path. If all loops touch the $i^{th}$ forward path, then $\Delta_{i} = 1$.

*Footnote: A loop gain (L) is the product of all branch gains that form from a loop (a closed path that begins and ends at the same node). While a loop is considered to be non-touching if the loop does not share any common nodes.*

In this project, Signal Flow Graphs are represented by the `SignalFlowGraph` class, with functions being able to add Nodes and Branches, find Forward Paths using Depth-First Search, and calculate all parts needed for Mason's Gain Formula.

# Feedback Systems
A **feedback system** is a type of control system, in which a process where the output of an action or system is circled back and used as a new input, to regulate, correct, or enhance future performance.

## Components of a Feedback System
Within a standard feedback system, the following components are featured:
- **Reference Input**: The target value or state the system needs to reach.
- **Controller**: The "brain" of the system that calculates the corrective action based on the error.
- **Actuator**: The physical mechanism that drives the system or process.
- **Plant**: The dynamic system or process that's being controlled (i.e a motor, heater, or engine).
- **Sensor**: The elements used to measure the actual input, closing the loop

## Types of Feedback
The way that the measured signal is applied back to the input defines the type of feedback
- **Negative Feedback**: Used in most control systems, this reduces the difference between the reference and the measured output, improving stability and reduces the system sensitivity to parameter variations. The transfer function for a closed-loop negative feedback system is defined as: $T(s) = \frac{G(s)}{1 + G(s)H(s)}$ For $G(s)$ is the open-loop plant gain, and $H(s)$ is the feedback path gain.
- **Positive Feedback**: the feedback signal is *added* to the reference, amplifying the signal in-phase and increasing the overall system gain.

## Implementation in this Project
In this project, Feedback Systems are represented by the `FeedbackSystem` class, in which the forward path (or the main path of the system), as well as the feedback path (the path in which the output is fed back into the input), are represented by objects of the `TransferFunction` class. Additionally, there's another object of the `TransferFunction` class that represents the desired transfer function of the system, which simply represents the transfer function of the system in desired conditions. This `desired_transfer_function` plays importance in calculating the **error** of the system, or the difference between the aforementioned desired function and the actual transfer function representing the system, a job taken care of by the `GetTransferError()` function.

Other functions besides basic accessor functions include `GetLoopTransferFunction()`, which calculates multiplying $G(s)$ and $H(s)$ together; `GetClosedLoopTransferFunction()`, which calculates the main transfer function for the feedback system; and `EvaluateErrorConstant()` function that evaluates the error constant, something that will be discussed in the next section. 

# System Types, Error Constants, and Sensitivity

## System Type Definition
In control system theory, a **system type** is a metric that describes a closed-loop's ability to track standard input signals. In a technical sense, if an open-loop transfer function of a system is defined/written as:

$$
G(s)H(s) = \frac{K \prod_{i=1}^{m}(s + z_i)}{s^l \prod_{i=1}^{n} (s + p_i)}
$$

then here, $l$ represents the system type, for which using the definition of a transfer function, that means there are $l$ open-loop poles at the origin $(s = 0)$.

System types are important in control systems theory as they serve a purpose of determining the **steady-state error**, or in other words the difference between the desired input, and the actual output after the system's transient response has died out.

## Error Constants
This leads into the concept of **error constants**, in which there are three types of error constants: **position** $(K_p)$, **velocity** $(K_v)$, and **acceleration** $(K_p)$. These constants define the system's steady-state error $(e_{ss})$ when tracking standard inputs (step, ramp, and parabolic respectively). The magnitude of these constants - and the resulting error - depends entirely on the system type.

### Position Error Constants
The **position error constant** $K_p$ for an type *stable* $l$ system is defined as:

$$
K_P \equiv \lim_{s \to 0} G(s) = \lim_{s \to 0} \frac{K B_1(s)}{s^l B_2(s)} =
\begin{cases}
\frac{K B_1(0)}{B_2(0)}, l = 0 \\
\infty, l > 0
\end{cases}
$$

The steady state error for a *stable* type $l$ system when the input is the unit-step function is

$$
e_{ss} = \lim_{t \to \infty} e_{ss} = \frac{1}{1 + K_p}
$$

### Velocity Error Constants
The **velocity error constant** $K_v$ for a *stable* type $l$ system is defined as:

$$
K_v \equiv \lim_{s \to 0} sG(s) = \lim_{s \to 0} \frac{K B_1(s)}{s^{l-1}B_2(s)} =
\begin{cases}
0 \quad l = 0 \\
\frac{K B_1(0)}{B_2(0)} \quad l = 1 \\
\infty \quad l > 1
\end{cases}
$$

The steady-state error for a *stable* type $l$ system when the input is the unit-ramp function is

$$
e_{ss} = \frac{1}{K_v}
$$

### Acceleration Error Constants
The **acceleration error constant** $K_a$ of type $l$ system is defined as:

$$
K_a \equiv \lim_{s \to 0} s^2 G(s) = \lim_{s \to 0} \frac{K B_1(s)}{s^{l-2} B_2(s)} =
\begin{cases}
0 \quad l = 0,1 \\
\frac{K B_1(0)}{B_2(0)} \quad l = 2 \\
\infty \quad l > 2
\end{cases}
$$

The steady-state error of a *stable* type $l$ system when the input is a unit-parabolic function is:

$$
e_{ss} = \frac{1}{K_a}
$$

### Error Constants in General Systems
For the aforementioned error constants, they're only applicable for *stable unity-feedback systems*, but that doesn't mean that they can be extended to general stable systems. For a system that contains the transfer function of a desired system $T_d$, and the transfer function of the actual system $C/R$ (an approximation of $T_d$):

The **step error constant** $K_s$ is defined as: 

$$
K_s \equiv \frac{1}{\lim_{s \to 0} \[T_d - C/R \]}
$$ 

with the steady-state error for the general system when the input is a *unit-step* function being: 

$$
e_{ss} = \frac{1}{K_s}
$$

The **ramp error constant** $K_r$ is defined as: 

$$K_r \equiv \frac{1}{\lim_{s \to 0} \frac{1}{s} \[T_d - C/R \]}
$$ 

with the steady state for the general system when the input is a *unit-ramp* function being:

$$
e_{ss} = \frac{1}{K_r}
$$

The **parabolic error constant** $K_{pa}$ is defined as:

$$
K_{pa} = \frac{1}{\lim_{s \to 0} \frac{1}{s^2}\[T_d - C/R \]}
$$

with the steady state for the general system when the input is a *unit-parabolic* function being:

$$
e_{ss} = \frac{1}{K_{pa}}
$$

### Error Constants in this Project
In this project, Error Constants are represented by a enum class called `ErrorConstantType`, which tracks the three main error constants, previously mentioned.

These error constants are then used to determine the steady state of the feedback system using the function `EvaluateErrorConstant()`, which when an object of `ErrorConstantType` is passed in, the function then evaluates which type of limit to evaluate based on the object passed in, before returning $1 / \text{limit}$.

## Sensitivity Analysis
In control systems, **sensitivity** is the measure of how variations in the plant parameters affected the closed-loop transfer function, or the frequency-response function, which is in itself, the transfer function in respect to $j\omega$.

Mathematically, consider two transfer functions for a system, one function that represents the **nominal** or the ideal transfer function, and the other representing the actual transfer function of the system. Then in this case, the *sensitivity* of the system is the measure of the amount by which the actual transfer function differs from the nominal transfer function.

In this project, there are three aspects of sensitivity that are considered in sensitivity analysis: the sensitivity of a function, the sensitivity of the magnitude of a function, and the sensitivity of the phase angle. All of which are represented in the class `SensitivityAnalysis`. 

To understand these aspects mathematically, consider the mathematical model $T(k)$, written in polar form as

$$
T(k) = \lVert T(k) \rVert e^{j\Phi_T}
$$

for $k$ is a parameter upon which $T(k)$, and $\phi_T$ depend on $k$, which in itself can be some real or complex quantity.

The **sensitivity of T(k) with respect to the parameter k** is defined by

$$
S_k^{T(k)} \equiv \frac{d \ln(T(k))}{d \ln(k)} = \frac{d T(k)/T(k)}{dk/k} = \frac{dT(k)}{dk} \cdot \frac{k}{T(k)}
$$

The **sensitivity of tha magnitude of T(k)** is defined by

$$
S_k^{\lVert T(k) \rVert} \equiv \frac{d \ln(\lVert T(k) \rVert)}{d \ln(k)} = \frac{d \lVert T(k) \rVert / \lVert T(k) \rVert}{dk / k} = \frac{d \lVert T(k) \rVert}{dk} \cdot \frac{k}{\lVert T(k) \rVert}
$$

And the **sensitivity of the phase angle** $\mathbf{\Phi_T}$ is defined by

$$
S_k^{\Phi_T} = \frac{d \ln(\phi_T)}{d \ln(k)} = \frac{d \phi_T / \phi_T}{dk / k} = \frac{d\phi_T}{dk} \cdot \frac{k}{\phi_T} 
$$

With these aspects, they're all related with this expression:

$$
S_k^{T(k)} = S_k^{\lVert T(k) \rVert} + j\phi_T S_k^{\phi_T}
$$

### Sensitivity Analysis in this Project
Whilst sensitivity of a control system can be calculated directly from the four equations above, this project in particular uses a different approach. It uses a special type of transfer functions in the form of:

$$
T = \frac{A_1 + kA_2}{A_3 + kA_4}
$$

where $k$ is a parameter, and $A_1, \cdots , A_4$ are polynomials in $s$. For a transfer function in this form, we can calculate the sensitivity of $T$ with respect to $k$ by

$$
S_k^T \equiv \frac{dT}{dk} \cdot \frac{k}{T} = \frac{k(A_2A_3 - A_1A_4)}{(A_3 + kA_4)(A_1 + kA_2)}
$$

This is how the project calculates sensitivity within the class `SensitivityAnalysis`, where the function `GetNominalTransferFunction()` calculates $T$, and `GetTransferFunctionSensitivity()` calculates $S_k^T$.

# An Overview of Analyzing and Designing Feedback Control Systems
Moving from the basics, mathematical concepts, and properties from of feedback control systems, this is where focus shifts to designing and analyzing feedback control systems. Whilst the rest of the sections that pertain to the Control System part of the project will focus on specific techniques for designing/analyzing a feedback control system, it is this section that goes over the objectives and methods that motivate the said techniques.

It is also said that all methods that are to be showcased and made in this project are all approximations, if not representations of linear models. Whilst the previous sections evaluate linear models and by extension linear mathematics, in actuality all physical systems are *nonlinear* to some extent, and in fact there's no such thing as a linear model. However as mentioned previously, all methods to analyzing/designing can be represented by linear models over a limited operating range, with most operating within a *linear range*.

## The Objectives and Methods for Analysis
In terms of the objectives, there's three main objectives for control system analysis; with all three being the determination of the following system characteristics:

1. The degree or extent of system stability
2. The steady-state performance
3. The transient response

In terms of the first system characteristic, knowing a system is stable or not is insufficient information for most purposes. Rather, knowing the system's *relative stability*, or how close a system is to being stable. And for the other two characteristics, recall that the complete solution of the differential equations describing a system can be represented into two parts, the *steady-state solution*, or the solution that does not approach zero as time approaches infinity. And the other part is the *transient response*, or the part of the complete solution that does approach zero (or decays) as time approaches infinity.

In terms of methods, the general procedure for analyzing a control system is the following:

1. Determine the equations or transfer function for each component
2. Choose a model for representing the system (block diagrams or signal flow graphs)
3. Formulate the system model by appropriately connecting the components (blocks, or nodes/branches)
4. Determine the system characteristics

One way to for analyzing feedback control systems is to find the direct solution of the system's differential equation, which can be good to find the steady-state and transient responses needed. But at the same time, this approach is cumbersome for for $n^{\text{th}}$ order differential equations (for $n > 2$). Instead, four graphical methods are used instead, which are more easier and direct to use:

1. The Root-Locus Method
2. Bode-Plot Representations
3. Nyquist Diagrams
4. Nichols Charts

## The Objectives and Methods for Designing
In terms of objectives, the basic goal of control system design is meeting *performance specifications*. They are the constraints that are put on mathematical functions describing system characteristics. Generally, they take on two forms:

1. Frequency-domain specifications (pertinent quantities expressed as functions of frequency)
2. Time-domain specifications (in terms of time-response)

The desired system characteristics may be prescribed in either or both of the above forms. And in general, they specify three important properties of dynamic systems:

1. Speed of response
2. Relative stability
3. System accuracy or allowable error

For meeting these performance specifications, there is a need for appropriate compensation networks to be introduced into the feedback control system. These networks can either consist of either passive or active elements within the system, and can be introduced into the forward path (cascade compensation), or on the feedback path, or even on the minor feedback loops.

And in terms of the actual design scheme, those same methods mentioned in analysis can also be used in designing control systems via design-by-analysis.

# Nyquist Analysis and Design
Moving onto the actual methods for designing and analyzing feedback control systems, this is the first method that we will be diving into, and that is the method of Nyquist analysis/design. This method is a graphical procedure for finding absolute and relative stability of closed-loop systems, using a parametric plot of systems transfer function $GH(S)$, for $s = j\omega$, or in other words, the transfer function is a frequency response function. Once a feedback system is in canonical form, the Nyquist method tends to be the more reliable method compared to the other methods that were previously mentioned.

## Plotting Complex Functions of a Complex Variable
Before getting into the actual method, we need to understand what a Nyquist plot is, and before that a polar plot, and even before that, how can a complex function related to a complex variable can be graphed. For a complex function of a comple variable (i.e: $P(s)$, for $s = \sigma + j\omega$), this function cannot be plotted on a single set of coordinates, unlike a real function of a real variable. Instead, it depends on two parts: the real part of $s$, and the imaginary part of $s$.

To account for this, $P(s)$ needs to be plotted onto *two* graphs; the first is a graph of $j\omega$ versus $\sigma$ called the $s$-plane, and the second is between the imaginary part of $P(s)$, versus the real part of $P(s)$, which describes the $P(s)$-plane. Between the two graphs, there exists a correspondence between points plotted, in which one point from one plane can be transformed or mapped into points of the other plane by the function $P$. For the purposes of the Nyquist method, only a very specific locus of points plotted in the $s$-plane are mapped into the $P(s)$-plane, with this locus being called a **Nyquist Path**.

For the case when $\sigma = 0$, and $s =j\omega$, the $s$-plane degenerates into a line and $P(j\omega)$ can be represented in a likelise named $P(j\omega)$-plane, with $\omega$ acting as a parameter. From here, *polar plots* can be constructed from this line in the $s$-plane (more on polar plots in a bit).

### Terms and Definitions Related to Nyquist Method
The following are terms that will be used for the rest of this main section.

If the derivative of $P$ at a $s_0$, defined by the limit definition:

$$
\frac{dP}{dS} \equiv \lim_{s \to s_0}
\left(
\frac{P(s) - P(s_0)}{s - s_0}
\right)
$$

exists at all points in a region of the $s$-plane, then $P$ is considered **analytic** in that region. In this case, all practical physical systems are analytic in the finite $s$-plane, except at the poles of $P(s)$.

If there exists a point at which $P(s)$ isn't analytic, then that point is considered a **singular point** or is the **singularity** of $P(s)$. For instance, the aforementioned poles of $P(s)$ are considered the singularity of $P(s)$.

A **closed contour** in a complex plane is a continuous curve that begins and ends at the same point. Using that definition of a closed contour, all points to the right of said contour, depending on the prescribed direction, are said to be *enclosed* by said contour. And speaking of prescribed directions, a contour can either follow a *clockwise (CW)* direction - which in other words a positive direction - or a *counter-clockwise (CCW)* direction - which is a negative direction.

Using where the contour is going, we can say that the contour in the $P(s)$-plane makes $n$ **positive encirclements** through the origin if there exists a line drawn from the origin to a point on the curve that rotates in a clockwise direction through $360n$ degrees going around the closed path. In an inverse way of thinking, if the path is traversed in a counter-clockwise direction, a **negative encirclement** is obtained. In total, **the total number of encirclements** $\mathbf{N_0}$ is equal to $\text{CW} - \text{CCW}$ encirclements.

# The RLC Circuit
So far, the only part of this project that is related to the Electromagnetic section and that is the RLC Circuit.

An series RLC circuit is a fundamental electrical engineering system that is consists of a resistor $R$, an inductor $L$, and a capacitor $C$; and is governed by this differential equation:

$$
L\frac{\mathrm{d}^2q}{\mathrm{d}t^2} + R\frac{\mathrm{d}q}{\mathrm{d}t} + \frac{1}{C}q = V(t)
$$

for $q(t)$ is the electrical charge stored on the capacitor, $\frac{\mathrm{d}q}{\mathrm{d}t}$ is the circuit current, and $V(t)$ is the applied input voltage.

Here, It is similar to the mechanical oscillator implemented via the forced oscillator in this project. So therefore with the existing numerical framework, the simulator can generate the circuit's step response and phase portrait the same way as a mechanical oscillator can be generated via both Euler's and RK4 Integration.

# The Future of this Project
This project is mean't to be a part of a set of other engineering simulations/modeling projects, including a thermodynamics calculator/modeling project, a vector mechanics project, and an electromagentic fields and waves project, just to name a few. As such stay tuned to these developments.
