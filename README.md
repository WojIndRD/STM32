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


                        <img width="743" height="515" alt="image" src="https://github.com/user-attachments/assets/3e71d9a8-7b60-43b0-9a5b-f29d78dd3d18" />



---

### 🎯 Microcontroller & Hardware Allocation
The **STM32G431CBT6** was selected specifically for its rich analog and motor-control peripheral set:

* **Target Application:** High-speed motion control and CAN-bus telemetry.
* **On-Board Interfaces:** FDCAN interface connected directly to an on-board physical transceiver (`SN65HVD230`) with bidirectional TVS diode protection.
* **I/O Routing:** Motor control timers (PWM), quadrature encoder inputs, mixed-signal analog (ADC/DAC), and serial interfaces (I2C/SPI/USART) routed to 2.54 mm headers for platform modularity.
---

## ⚡ Firmware: Pure Bare-Metal C (No HAL)

All peripheral drivers and system initialization routines are written **from scratch at the hardware register level**:
- **Philosophy:** No STM32Cube HAL or LL (Low-Layer) libraries. Direct manipulation of memory-mapped peripheral control registers via standard **CMSIS** core headers.
- **Clock Tree Configuration:** Manual PLL setup to drive the MCU at max operating frequency (170 MHz) directly via the `RCC` registers.
- **Deterministic Execution:** Zero abstraction overhead, minimal Flash footprint, and cycle-accurate peripheral management (GPIO, Timers, Interrupts via NVIC).

```c
/* Example: Direct register access for GPIO initialization */
#define RCC_APB1EN1 (*(volatile unsigned int*)(0x40021058))//Flash i Timer
#define RCC_AHB2EN  (*(volatile unsigned int*)(0x4002104C))//GPIO

#define GPIOC_MODER (*(volatile unsigned int*)(0x48000800))
#define GPIOC_ODR   (*(volatile unsigned int*)(0x48000814))
#define GPIOC_PUDR  (*(volatile unsigned int*)(0x4800080C))
#define GPIOC_IDR   (*(volatile unsigned int*)(0x48000810))

#define NIVC_ISER1 (*(volatile unsigned int*)(0xE000E104))

#define TIM6_CR1   (*(volatile unsigned int*)(0x40001000))
#define TIM6_DIER  (*(volatile unsigned int*)(0x4000100C))
#define TIM6_SR    (*(volatile unsigned int*)(0x40001010))
#define TIM6_PSC   (*(volatile unsigned int*)(0x40001028))
#define TIM6_ARR   (*(volatile unsigned int*)(0x4000102C))

volatile int pushed = 0;
volatile int led = 0;
volatile int counter = 0;
int main(void)
{
	RCC_APB1EN1 |= (1U << 4);
	RCC_AHB2EN  |= (1U << 2);

	GPIOC_MODER &= ~(15U << 26);
	GPIOC_MODER |=  (1U << 26);
	GPIOC_PUDR  &= ~(3U << 28);
	GPIOC_PUDR  |= (1U << 28);

	TIM6_DIER   |=  (1U << 0);
	TIM6_PSC    =   15999;
	TIM6_ARR    =   20;
	TIM6_CR1    |=  (1U << 0);

	NIVC_ISER1  |= (1U << 22);

   while(1)
   {

   }
}
void TIM6_DACUNDER_IRQHandler(void)
{
	TIM6_SR = 0;
	if(((GPIOC_IDR & (1U << 14)) == 0) && (pushed == 0))
	{
		pushed = 1;
		led = !led;

	}
	else if(((GPIOC_IDR & (1U << 14)) != 0) && (pushed == 1))
	{
		pushed = 0;

	}
	if(led)
	{
		counter++;
		if(counter == 15)
		{
			GPIOC_ODR ^= (1U << 13);
			counter = 0;
		}

	}
	else
	{

		GPIOC_ODR &= ~(1U << 13);
		counter = 0;
	}

}
