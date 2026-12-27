# HSI Clock Measurement (project: `HSI_Measurement`)

Configures the STM32F446RE's **MCO1** (Microcontroller Clock Output 1) to route
the internal HSI oscillator out onto pin **PA8**, so it can be observed
directly on a logic analyzer (Digilent Analog Discovery 3 / WaveForms) instead
of just trusting the datasheet that the clock is running.

Built as an empty STM32CubeIDE project named `HSI_Measurement`. `Src/main.c` is
hand-written; `Startup/`, the linker scripts (`STM32F446RETX_FLASH.ld`,
`STM32F446RETX_RAM.ld`), and the `.launch` debug config are IDE-generated
(identical across every project here, since they're generated per-microcontroller,
not per-application) and included for completeness. The `Debug/` build output
itself is not tracked.

**Project setting:** FPU is configured for **software implementation**
(not hardware) in this project.

## What the code does

1. **`RCC_CFGR` MCO1 bits [22:21]** — cleared to `00`, which selects **HSI** as
   the MCO1 clock source (the reset/default option, set explicitly here for
   clarity).
2. **`RCC_AHB1ENR` bit 0** — enables the peripheral clock for **GPIOA**.
   Nothing on GPIOA can be configured or do anything until this bit is set —
   the peripheral is otherwise completely unpowered.
3. **`GPIOA_MODER` bits [17:16]** — set to `10`, which puts pin **PA8** into
   **Alternate Function** mode (instead of plain input/output), since MCO1
   isn't a regular GPIO signal.
4. **`GPIOA_AFRH`** — the alternate-function selector for PA8 is cleared to
   **AF0**, which is the alternate function that maps to MCO1 on this pin.

After that, the code just sits in an infinite loop so the clock keeps toggling
out on PA8 indefinitely for the logic analyzer to capture.

## Why this exercise mattered

This was the first time verifying chip behavior with an external instrument
rather than just trusting that the register writes "should" work — actually
seeing a clean, steady HSI waveform on PA8 on the logic analyzer confirmed the
RCC mux, the GPIO alternate-function wiring, and the AF-number lookup were all
correct.

![HSI clock captured on PA8 via logic analyzer, measured at ~16.58 MHz](./images/waveforms_capture.jpg)

Captured with Digilent WaveForms on a Digilent Analog Discovery 3: a clean,
steady square wave on PA8, measuring ~16.58 MHz &mdash; within the HSI's
typical datasheet tolerance of its nominal 16 MHz.

## Note

One thing worth being precise about: SWD (used for normal debugging in
STM32CubeIDE) uses separate physical pins (PA13/PA14) from PA8, so debugging
and this clock-output capture don't electrically conflict — the only
practical caveat is making sure the program is actually *running* (resumed
past any breakpoint, not halted) while capturing, since a halted core won't
necessarily keep toggling the output.

## What I learned: MCO1 vs. actually enabling HSI

Something I had to get straight: selecting HSI as the MCO1 output and
*enabling* HSI are two completely different things.

- **HSION (`RCC_CR` bit 0)** is the literal on/off switch for the HSI
  oscillator circuit itself — the thing that actually generates the 16 MHz
  signal inside the chip. Without it set, there's no 16 MHz signal anywhere
  on the chip, not even internally.
- **MCO1 select (`RCC_CFGR` bits 21-22)** doesn't generate anything. It's
  just a multiplexer that picks an *already-running* clock and routes it out
  to pin PA8 so it can be seen externally — like a security-camera selector
  switch: flipping it to "Camera 3" doesn't turn Camera 3 on, it just decides
  which already-recording feed shows on the monitor.

My code never touches HSION directly, and it still works, because **HSI is
already enabled by default** the moment the chip powers on or resets — it's
the fallback clock the chip boots up on automatically, before any of my code
even runs. All my MCO1 bits do is say "show me whatever HSI is doing" — HSI
was already alive and running the whole time, courtesy of the reset
defaults.

The one case I'd actually need to touch HSION myself: if HSI had been
previously switched off (say, after switching to HSE or a PLL and disabling
HSI to save power). Then MCO1 would just be routing a dead signal, and I'd
see a flat line on the logic analyzer instead of a clock.
