# STM32G4 Development & Expansion Board Platform


This project includes two custom-designed boards:

* MCU Core Board: Houses the STM32 microcontroller, programmed strictly in bare-metal C using STM32CubeIDE.
  
* Expansion Board: Integrates various sensors and actuators (LEDs, buttons, motor driver, etc.) to interact directly with the physical world.

---

## 1. MCU Core Board Overview
The core board houses the microcontroller along with the necessary supporting circuitry required for operation, programming, and communication:

* Microcontroller: STM32G431CBT6 (Arm® Cortex®-M4).
* Clock Source: External crystal oscillator providing a precise reference clock for the core and PLL.
* Communication: On-board CAN-bus physical layer transceiver (transmitter/receiver) with ESD/TVS line protection.
* Power Management: USB-C power input with an on-board low-dropout linear regulator (LDO) providing a stable 3.3V rail.
* Programming & Debugging: Dedicated SWD (Serial Wire Debug) header for flashing and real-time debugging.
* I/O Breakout: Dual-row female pin headers breaking out programmable GPIO pins and peripheral buses to external circuits.
### PCB Design & Stackup
* **Layer Count:** 4-Layer Stackup designed for signal integrity and low-impedance power delivery:
  * **Layer 1 (Top):** High-speed signals, CAN traces, and test breakouts.
  * **Layer 2 (Inner 1):** Solid uninterrupted Ground plane (GND).
  * **Layer 3 (Inner 2):** Power pours (+3.3V, +5V, analog rail) with localized secondary signal routing.
  * **Layer 4 (Bottom):** Low-speed signals and auxiliary return paths.


<div align="center">

| KiCad Schematic | Assembled Hardware |
| :---: | :---: |
|<img  src="https://github.com/user-attachments/assets/3e71d9a8-7b60-43b0-9a5b-f29d78dd3d18" width="450" alt="Core Board Schematic" />|<img  alt="1796498860404-e2eb4d0b-1217-4f80-bba1-ea8793aa44b9-17964987620663355218267236988821" src="https://github.com/user-attachments/assets/ee2353ba-7625-4f43-acd7-59888447ba22" width="300" alt="Assembled Core Board" />|


</div>


---

###  Firmware

Current Firmware Implementation: The most comprehensive bare-metal routine developed for the board so far, featuring timer-driven interrupts and non-blocking input state-machine logic.
```c
#define RCC_APB1EN1 (*(volatile unsigned int*)(0x40021058)) // Peripheral clock enable for TIM6
#define RCC_AHB2EN   (*(volatile unsigned int*)(0x4002104C)) // Peripheral clock enable for GPIOC

#define GPIOC_MODER  (*(volatile unsigned int*)(0x48000800)) // Port C Mode Register
#define GPIOC_ODR    (*(volatile unsigned int*)(0x48000814)) // Port C Output Data Register
#define GPIOC_PUDR   (*(volatile unsigned int*)(0x4800080C)) // Port C Pull-up/Pull-down Register
#define GPIOC_IDR    (*(volatile unsigned int*)(0x48000810)) // Port C Input Data Register

#define NIVC_ISER1   (*(volatile unsigned int*)(0xE000E104)) // NVIC Interrupt Set-Enable Register 1

#define TIM6_CR1     (*(volatile unsigned int*)(0x40001000)) // TIM6 Control Register 1
#define TIM6_DIER    (*(volatile unsigned int*)(0x4000100C)) // TIM6 DMA/Interrupt Enable Register
#define TIM6_SR      (*(volatile unsigned int*)(0x40001010)) // TIM6 Status Register
#define TIM6_PSC     (*(volatile unsigned int*)(0x40001028)) // TIM6 Prescaler Register
#define TIM6_ARR     (*(volatile unsigned int*)(0x4000102C)) // TIM6 Auto-Reload Register

volatile int pushed = 0;   // Button latch state flag
volatile int led = 0;      // LED blinking mode enable flag
volatile int counter = 0;  // Software prescaler counter for blink frequency

int main(void)
{
    // Enable peripheral clocks for TIM6 and GPIOC
    RCC_APB1EN1 |= (1U << 4);
    RCC_AHB2EN  |= (1U << 2);

    // Configure PC13 as Output and PC14 as Input with Pull-Up
    GPIOC_MODER &= ~(15U << 26); // Clear mode bits for PC13 and PC14
    GPIOC_MODER |=  (1U << 26);  // Set PC13 as general purpose output mode
    GPIOC_PUDR  &= ~(3U << 28);  // Clear pull-up/pull-down bits for PC14
    GPIOC_PUDR  |=  (1U << 28);  // Enable internal pull-up resistor on PC14

    // Configure basic timer TIM6 timebase
    TIM6_DIER   |= (1U << 0);    // Enable Update Interrupt (UIE)
    TIM6_PSC     = 15999;        // Prescaler: divide clock by 16000
    TIM6_ARR     = 20;           // Auto-reload: set overflow period
    TIM6_CR1    |= (1U << 0);    // Enable Counter (CEN)

    // Enable TIM6 global interrupt in NVIC (Position 54 -> Bit 22 in ISER1)
    NIVC_ISER1  |= (1U << 22);

    while(1)
    {
        // Infinite loop: CPU is free, all logic executed in ISR
    }
}

// TIM6 Interrupt Service Routine
void TIM6_DACUNDER_IRQHandler(void)
{
    TIM6_SR = 0; // Clear timer update interrupt flag

    // Extract pin 14 state via bit-masking and handle button debounce logic
    if(((GPIOC_IDR & (1U << 14)) == 0) && (pushed == 0))
    {
        pushed = 1;
        led = !led; // Toggle LED blinking mode
    }
    else if(((GPIOC_IDR & (1U << 14)) != 0) && (pushed == 1))
    {
        pushed = 0; // Reset button latch when released
    }

    // Handle LED output state machine
    if(led)
    {
        counter++;
        if(counter == 15)
        {
            GPIOC_ODR ^= (1U << 13); // Toggle LED on PC13
            counter = 0;
        }
    }
    else
    {
        GPIOC_ODR &= ~(1U << 13); // Force LED off
        counter = 0;
    }
}
```
## 2. Expansion Board (Hardware Design)

The expansion board acts as a modular testbench and peripheral interface for the STM32 core platform. Designed with a **hierarchical schematic structure in KiCad**, the top-level sheet acts as a clean system orchestrator, cleanly routing bus signals and I/O lines into dedicated, decoupled functional sub-sheets.
### Top-Level Schematic Overview
<div align="center">


<img width="3507" height="2480" alt="image" src="https://github.com/user-attachments/assets/1859d6a7-b578-48b7-97cd-cc6c6ed9f126" />




</div>

### GPIO(Outputs)
* **Visual Indicator Array:** 10 discrete LEDs covering distinct wavelengths (Red, Orange, Yellow, Lime, Emerald, Cyan, Blue, Violet, Pink, White).
* **Current Limiting:** Individual SMD series resistors dimensioned for uniform luminous intensity across diverse forward voltage ($V_F$) drops and safe MCU pin current sinking/sourcing within STM32 GPIO budget limits.
* **Application:** Visual status telemetry, binary state decoding, shift-register simulation, and multi-state system machine output indication.
<div align="center">


<img width="343" height="484" alt="image" src="https://github.com/user-attachments/assets/d8d0b777-4fd0-4e49-96b1-e64710479036" />



</div>
### GPIO(Inputs)
* **Dual-Topology Pushbutton Interface:**
    * **Hardware-Debounced Inputs (5 channels):** Parallel shunt capacitors ($C = 100\text{ nF}$) operating in conjunction with the STM32 internal pull-up silicon resistors ($R_{PU} \approx 40\text{ k}\Omega$), forming an asymmetric low-pass RC network ($\tau \approx 4\text{ ms}$). This suppresses contact bounce without additional external resistor BOM overhead
  * **Raw Digital Inputs (5 channels):** Direct connection to MCU GPIOs for benchmarking software debounce state machines, edge-detection algorithms, and timer-polled input filtering.
* **Active-Low Configuration:** Pull-up biased lines ensuring a deterministic logic state during high-impedance (Hi-Z) states.
<div align="center">


<img width="225" height="440" alt="image" src="https://github.com/user-attachments/assets/291fe37e-5653-4302-8ce3-1141f30ff211" />



</div>
### ADC
The analog front-end sub-sheet interfaces variable resistive sensors to the internal SAR ADC channels of the STM32G4. It provides a multi-channel hardware testbench for continuous scanning, multi-channel DMA streaming, sampling capacitor settling evaluation, and software linearization.

* **Sensor Topologies & Channel Allocation:**
  * **5x Linear Potentiometers:** Independent ratiometric voltage dividers spanning $0\text{ V}$ to $3.3\text{ V}$. Configured to validate multi-channel ADC sequence scanning, DMA circular buffer transfers, Analog Watchdog (AWD) threshold interrupts, and multi-variable parameter tuning without CPU polling overhead.
  * **1x NTC Thermistor Network:** Passive half-bridge voltage divider paired with a fixed series bias resistor. Implemented as a hardware platform for non-linear temperature acquisition, designed for algorithmic linearization benchmarking (Beta parameter formulation, Look-Up Tables with linear interpolation, or Steinhart-Hart equation).
  * **1x Photoresistor (LDR) Network:** Passive voltage divider with a fixed bias resistor converting ambient light intensity into a variable analog voltage level. Used for dynamic range testing, light-level threshold triggers, and discrete low-pass digital filter validation (e.g., moving-average or single-pole IIR filters).
<div align="center">


<img width="814" height="365" alt="image" src="https://github.com/user-attachments/assets/412c313c-2175-4991-9ab7-e51d4acb8d59" />



</div>
### PWM
The PWM sub-sheet integrates power driver topologies, motion feedback acquisition, and acoustic signaling. It bridges the low-voltage 3.3 V MCU digital domain with external inductive and capacitive loads up to 10.8 V.

* **Dual H-Bridge Motor Driver (TI DRV8833):**
  * **Drive Capabilities:** Dual full-bridge topology capable of driving two independent brushed DC motors (bidirectional with coast/brake modes) or one 4-wire bipolar stepper motor ($V_M = 2.7\text{ V} - 10.8\text{ V}$, up to 1.5 A RMS / 2 A peak per bridge).
  * **Integrated Charge Pump:** External flying capacitor ($C_{12} = 22\text{ nF}$ between `VCP` and `VM`) facilitating gate overdrive voltage above the positive supply rail to fully saturate the internal high-side N-channel power MOSFETs.
  * **Power Decoupling & Supply Architecture:**
    * **Motor Rail Bulk Decoupling:** Low-ESR capacitor ($C_{10} = 10\ \mu\text{F}$) located immediately at the `VM` pin to supply transient stall/switching inrush currents and absorb inductive energy return from motor windings.
    * **Internal Logic Core Decoupling:** $C_{11} = 2.2\ \mu\text{F}$ stabilizer capacitor on the internal LDO regulator output pin (`VINT`).
  * **Hardware Current Regulation (Chopping) & Shunts:**
    * Low-side current-sense resistors ($R_{33}, R_{34} = 0.1\ \Omega$) on lines `AISEN` and `BISEN`.
    * In combination with the internal $200\text{ mV}$ comparator trip threshold ($V_{TRIP}$), hardware automatically limits winding current to:
      $$I_{TRIP} = \frac{V_{TRIP}}{R_{sense}} = \frac{0.2\text{ V}}{0.1\ \Omega} = 2.0\text{ A}$$
    * Shunt nodes act as dedicated low-noise Kelvin test points to directly capture instantaneous winding current waveforms using an oscilloscope.
  * **Diagnostics & Control Interfacing:**
    * **Fault Detection:** Active-low open-drain `nFAULT` output pulled up to 3.3 V via $R_{21} = 10\text{ k}\Omega$, directly driving a red diagnostic LED ($D_{12}$ with $R_{24} = 470\ \Omega$) to signal overcurrent (OCP), thermal shutdown (TSD), or undervoltage lockout (UVLO).
    * **Sleep Control:** Biased via pull-up resistor ($R_{22} = 10\text{ k}\Omega$) on `nSLEEP` to maintain normal operation by default while allowing low-power standby MCU control.

* **Quadrature Encoder Interface:**
  * **Dual Hall-Effect Magnetic Latches (TI DRV5033):** Sourced from the +3.3 V rail with local $100\text{ nF}$ decoupling ($C_8, C_9$).
  * **Signal Conditioning:** Dedicated $10\text{ k}\Omega$ pull-up resistors ($R_{14}, R_{15}$) converting the open-drain digital outputs into clean square-wave quadrature channels (`ENC1`, `ENC2`).
  * **Interfacing:** Feeds directly into hardware timer quadrature decoder inputs (`TIMx_SMCR` Encoder Mode) for automatic 4x edge-counting, rotational direction detection, and velocity computation without CPU interrupt polling.

* **Acoustic Transducer & Piezo Driver:**
  * **Low-Side Switching Stage:** Driven by N-channel MOSFET ($Q_1$ BSS138) from timer output `PWM1D`.
  * **Gate Drive Network:**
    * **Gate Pull-Down:** $R_{20} = 10\text{ k}\Omega$ tied to ground, ensuring deterministic cutoff during MCU boot, reset phases, and floating (Hi-Z) states.
    * **Series Gate Resistor:** $R_{19} = 100\ \Omega$ limiting transient inrush charging current from the GPIO pin and damping parasitic trace $LC$ ringing.
  * **Inductive & Capacitive Clamping:**
    * Fast recovery flyback diode ($D_{11}$ 1N4148) shunting inductive turn-off voltage spikes ($V = -L \frac{di}{dt}$) generated by electromagnetic buzzers.
    * Parallel damping resistor ($R_{23} = 1\text{ k}\Omega$) providing a discharge path for piezoelectric capacitive elements, ensuring full peak-to-peak acoustic oscillation symmetry.
<div align="center">


<img width="609" height="444" alt="image" src="https://github.com/user-attachments/assets/8d5aa970-73c6-4e9f-b2da-81fd32c76c61" />



</div>
### DAC
The DAC sub-sheet provides digital-to-analog signal synthesis, analog closed-loop control experimentation, and audio acoustic output directly from the STM32G4 internal 12-bit DAC channels (`DAC1D`, `DAC2D`).

* **Hardware-in-the-Loop (HIL) 2nd-Order Analog Plant:**
  * **Topology:** Cascaded two-stage passive RC low-pass filter linking channel `DAC1D` to channel `ADC8`:
    * Stage 1: $R_{25} = 10\text{ k}\Omega$, $C_{13} = 10\ \mu\text{F}$
    * Stage 2: $R_{28} = 10\text{ k}\Omega$, $C_{19} = 10\ \mu\text{F}$
  * **Control Theory Benchmark:** Models a continuous-time, overdamped second-order plant ($G(s)$) with inter-stage impedance loading effects:
    $$G(s) = \frac{V_{ADC8}(s)}{V_{DAC1D}(s)} = \frac{1}{s^2(R_1 R_2 C_1 C_2) + s(R_1 C_1 + R_2 C_2 + R_1 C_2) + 1}$$
  * **Application:** Used as a physical testbed for MCU-embedded digital PID controller implementation (closed-loop step response profiling, settling time evaluation, and overshoot analysis via real-time oscilloscope acquisition).

* **BTL Audio Power Stage (TI LM4810):**
  * **Bridge-Tied Load (BTL) Architecture:** Drives an external miniature speaker (`LS1`) differentially across `VOUT1` and `VOUT2`.
  * **Dynamic Output Swing:** Operating the two internal amplifiers in anti-phase ($180^\circ$) eliminates the need for bulky DC-blocking electrolytic output coupling capacitors and quadruples acoustic output power ($4\times P$) relative to single-ended loads from a single +3.3 V supply.
  * **AC-Coupled Input Stage:** Ceramic capacitor $C_{17} = 100\text{ nF}$ blocks the static DC bias voltage ($V_{DD}/2 \approx 1.65\text{ V}$) of the DAC, forming a high-pass filter with input resistor $R_{26} = 10\text{ k}\Omega$ ($f_c \approx 159\text{ Hz}$).
  * **Balanced Gain Network:** Precision feedback resistors ($R_{26}, R_{27}, R_{30}, R_{29} = 10\text{ k}\Omega$) configured for symmetrical unity gain ($A_V = -1$).
  * **Half-Rail Reference & Click Suppression:** A $1\ \mu\text{F}$ bypass capacitor ($C_{16}$) on the `BYPASS` pin decouples the internal $V_{DD}/2$ reference voltage divider to optimize Power Supply Rejection Ratio (PSRR) and eliminate "pop-and-click" transients during power cycling.
  * **Supply Decoupling:** Dual-stage decoupling with $C_{15} = 10\ \mu\text{F}$ (audio-band inrush current buffer) in parallel with $C_{14} = 100\text{ nF}$ (high-frequency parasitic damping).
<div align="center">


<img width="613" height="444" alt="image" src="https://github.com/user-attachments/assets/376ca7bd-ad56-4069-af1d-19177a7a748f" />



</div>
### Communication (SPI and I2C)
The communication sub-sheet hosts serial digital bus infrastructure for telemetry, non-volatile storage, and high-resolution graphical human-machine interface (HMI).

* **I2C Bus Peripherals (Fast-Mode Capable, 4.7 kΩ Pull-Ups on SCL/SDA):**
  * **Native FPC OLED Display (Solomon Systech SSD1306, 128x64):**
    * **Direct Tape Integration:** Direct soldering footprint for raw 30-pin FPC ribbon without third-party breakout boards.
    * **Switched-Capacitor Charge Pump:** Dual-stage internal boost converter utilizing external flying capacitors ($C_{22}, C_{23} = 1\ \mu\text{F}$) and an output bulk reservoir ($C_{21} = 2.2\ \mu\text{F}$) to synthesize the matrix excitation bias voltage (~8 V) from the 3.3 V rail.
    * **Hardware Power-On Reset (POR):** Passive delay network ($R_{31} = 10\text{ k}\Omega$, $C_{24} = 100\text{ nF}$, $\tau = 1\text{ ms}$) holding the active-low `RES#` pin low during rail ramp-up, ensuring deterministic controller state initialization.
    * **Hardware Protocol Selection:** Hardwired strapping pins (`BS0 = GND`, `BS1 = 3.3V`, `BS2 = GND`) configuring the internal controller state machine strictly into I2C mode.
    * **Physical Address Configuration:** `D/C#` (address line `SA0`) strapped to GND, fixing the 7-bit I2C device address to `0x3C`.
    * **Current Calibration:** Resistor $R_{32} = 510\text{ k}\Omega$ on `IREF` setting a reference current ($I_{REF} \approx 10\ \mu\text{A}$) to calibrate column drive currents and prevent organic pixel burn-in.
    * **Matrix Decoupling:** High-voltage bypass capacitor $C_{25} = 4.7\ \mu\text{F}$ on `VCOMH` providing display isolation and suppressing deselect ghosting artifacts during frame multiplexing.
    * **CMOS Bus Termination:** Unused parallel data lines (`D2`–`D7`) terminated to GND through $R_{35} = 10\text{ k}\Omega$ pull-down resistor to prevent floating-input shoot-through currents and bus contention.
    * **Independent Rail Decoupling:** High-frequency $100\text{ nF}$ capacitor ($C_{18}$) for digital core logic (`VDD`) alongside a $4.7\ \mu\text{F}$ charge pump reservoir ($C_{20}$) on `VBAT`.
  * **Serial EEPROM (24-Series I2C):** Non-volatile memory for device parameters, calibration curves, and runtime diagnostic logging.

* **SPI Bus Peripheral (High-Speed Serial):**
  * **Environmental Sensor (Bosch BME280):** High-precision barometric pressure, ambient temperature, and relative humidity sensing interfaced over a dedicated 4-wire SPI bus for high-bandwidth sampling.
  * **Hardware State Machine Arbitration Note:** Interface mode is determined via the `CSB` line. Upon detection of the first falling edge, the internal Bosch state machine latches permanently into SPI mode; restoring I2C functionality requires a full hardware Power-On Reset (POR).
<div align="center">


<img width="775" height="491" alt="image" src="https://github.com/user-attachments/assets/5b43f878-997a-4ec7-8581-fa4226a0453f" />



</div>
