# HSE Clock Measurement (project: `HSE_Measurement`)

Follow-up to [`HSI_Clock_Measurement`](../HSI_Clock_Measurement): same idea
(route a clock source out onto pin **PA8** via **MCO1** and verify it on a
logic analyzer), but this time using **HSE** (the High-Speed External clock)
instead of the internal HSI oscillator.

Built as an empty STM32CubeIDE project named `HSE_Measurement`. `Src/main.c` is
hand-written; `Startup/`, the linker scripts (`STM32F446RETX_FLASH.ld`,
`STM32F446RETX_RAM.ld`), and the `.launch` debug config are IDE-generated
(identical across every project here, since they're generated per-microcontroller,
not per-application) and included for completeness. The `Debug/` build output
itself is not tracked.

## The Nucleo-specific wrinkle: no crystal on the board

A normal HSE setup drives an external crystal connected to the chip's
OSC_IN/OSC_OUT pins. The NUCLEO-F446RE doesn't have one — there's no crystal
footprint populated on this board. Instead, the board's own ST-LINK
debug-probe chip (a separate STM32F103) generates a fixed **8 MHz** signal and
feeds it directly into the main STM32F446's OSC_IN pin by default.

Because that's a signal being fed in, not a crystal to drive, the code has to
configure **HSE bypass mode** rather than normal crystal mode.

## What the code does

1. **`RCC_CR` bit 18 (`HSEBYP`)** — set to enable **HSE bypass mode**, since
   we're feeding in an external clock signal rather than driving a crystal.
2. **`RCC_CR` bit 16 (`HSEON`)** — turns on the HSE clock input itself.
3. **`RCC_CR` bit 17 (`HSERDY`)** — a wait loop polls this hardware-set,
   read-only status flag before moving on. Not strictly required on this
   board (the signal is already stable, fed by another chip), but it's good
   practice in general, since on a real crystal HSE can take time to
   stabilize.
4. **`RCC_CFGR` bits [1:0] (`SW`)** — switches **SYSCLK** (the main system
   clock) over to HSE.
5. **`RCC_CFGR` bits [22:21] (MCO1 source select)** — selects **HSE** as the
   MCO1 output source.
6. **`RCC_CFGR` bits [26:24] (`MCO1PRE`)** — the MCO1 prescaler. Left
   commented out in the final version, but tested during development: setting
   it to divide-by-4 and confirming the output dropped to a clean 2 MHz was a
   good way to verify the prescaler bits actually work, independent of the
   clock source itself.
7. Same GPIOA/PA8 alternate-function setup (AF0) as the HSI exercise, so MCO1
   can actually reach the physical pin.

## Measured result

Captured with Digilent WaveForms on a Digilent Analog Discovery 3, using the
Cursors tool: placing cursors across **2 full cycles** and dividing
(cycle count) / ΔX gives an exact **8 MHz** — matching the Nucleo's fixed
ST-LINK-sourced HSE signal precisely.

![HSE clock on PA8, measured at exactly 8 MHz across 2 cycles](./images/waveforms_capture.jpg)

**With the MCO1PRE divide-by-4 prescaler enabled** (tested during development,
left commented out in the final code — see step 6 above), the same signal
measured a clean **2 MHz** (8 MHz ÷ 4), confirming the prescaler bits work
correctly on top of the HSE source:

![HSE clock on PA8 with MCO1PRE divide-by-4 prescaler enabled, measured at 2 MHz](./images/waveforms_capture_prescaler_div4.jpg)

## What I learned: the HSERDY wait loop

```c
while(!(*pRccCr & (1 << 17)));
```

Bit 17 (`HSERDY`) is a **read-only status flag** — the code never writes to
it. The hardware itself flips it to 1 once HSE is stable, completely on its
own. This loop just keeps re-reading that bit over and over, as fast as the
CPU can, until the hardware finally sets it — at which point the loop exits
and the code moves on to switching SYSCLK over to HSE. It has to come
*after* turning HSE on (`HSEON`) and *before* the switch to HSE, since the
flag only becomes true once HSE is actually running.

## What I learned: measure across more cycles for a cleaner reading

My first attempt measured across just 1 cycle and got a noisy ~7.7 MHz
instead of a clean 8 MHz. The clock itself wasn't the problem — placing the
cursor isn't perfectly precise, and over a single short cycle that small
placement error is a big chunk of the total. Spreading the same measurement
across more cycles (I used 2) makes that same small error a much smaller
fraction of the total, so the reading comes out far more accurate.

## What I learned: HSEBYP has to be set before HSEON

`HSEBYP` can only be changed while HSE is off. Once `HSEON` turns HSE on, the
chip locks `HSEBYP` and won't let you change it anymore. So the order isn't
optional — it has to be: set `HSEBYP` first, then turn on `HSEON` second.
Doing it the other way around just gets silently ignored by the hardware.
