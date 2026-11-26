# STM32G431CBT6 Custom 4-Layer Development Board & Bare-Metal Firmware

A custom, high-reliability development platform featuring the **STM32G431CBT6** microcontroller (Arm Cortex-M4 with FPU @ 170 MHz). Designed from scratch in **KiCad**, manually assembled, and programmed strictly in **bare-metal C** (direct register manipulation via CMSIS, completely eliminating HAL overhead).

---

## 🛠 Hardware Architecture

### PCB Design & Stackup
- **Layer Count:** 4-Layer Stackup optimized for signal integrity and low-impedance power delivery:
  - `Layer 1 (Top):` High-speed signals & debug traces
  - `Layer 2 (Inner 1):` Solid uninterrupted Ground plane (GND)
  - `Layer 3 (Inner 2):` Power plane (VCC) & distributed power routing
  - `Layer 4 (Bottom):` Low-speed signals & auxiliary return paths
- **EDA Suite:** Designed and routed in **KiCad**.
- **Design for Assembly & Rework (DFA):** 
  - Passive components selected in **0805 (2012 Metric)** packages for high thermal stability, manual inspection, and ease of rework in a laboratory environment.
  - Fully hand-soldered using precision micro-soldering equipment and hot-air rework techniques.

<!-- Placeholder for PCB 3D Render / Hardware Photos -->
*Hardware Photos & Renders:*
*(Insert your board photo / KiCad 3D render here: `![Board Top](docs/board_top.png)`)*

---

## 💻 Microcontroller & Peripherals

The **STM32G431CBT6** is tailored for real-time digital power conversion, motor control, and mixed-signal instrumentation:
- **Core:** Arm® 32-bit Cortex®-M4 with FPU (up to 170 MHz).
- **Memory:** 128 KB Flash, 32 KB SRAM with parity bit.
- **Advanced Analog:** Integrated operational amplifiers, high-speed comparators, and 12-bit ADCs (up to 4 MSPS).
- **Connectivity:** Fast I2C, SPI, USART, and CAN-FD interfaces broken out to 2.54 mm standard pin headers.

---

## ⚡ Firmware: Pure Bare-Metal C (No HAL)

All peripheral drivers and system initialization routines are written **from scratch at the hardware register level**:
- **Philosophy:** No STM32Cube HAL or LL (Low-Layer) libraries. Direct manipulation of memory-mapped peripheral control registers via standard **CMSIS** core headers.
- **Clock Tree Configuration:** Manual PLL setup to drive the MCU at max operating frequency (170 MHz) directly via the `RCC` registers.
- **Deterministic Execution:** Zero abstraction overhead, minimal Flash footprint, and cycle-accurate peripheral management (GPIO, Timers, Interrupts via NVIC).

```c
/* Example: Direct register access for GPIO initialization */
RCC->AHB2ENR |= RCC_AHB2ENR_GPIOAEN;        // Enable GPIOA clock
GPIOA->MODER &= ~(GPIO_MODER_MODE5_Msk);     // Clear mode bits
GPIOA->MODER |= (1U << GPIO_MODER_MODE5_Pos); // General purpose output mode
GPIOA->BSRR   = GPIO_BSRR_BS5;               // Set Pin PA5 HIGH
