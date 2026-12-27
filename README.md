# Embedded Driver Development Learning

A collection of small, focused exercises exploring how specific
microcontroller peripherals and debug features work at the register level —
bare-metal, register-by-register, with no HAL in between.

Each subfolder is one self-contained topic: a short piece of register-level
code plus notes on what it demonstrates and what I actually learned building it.

Board: STM32 NUCLEO-F446RE (STM32F446RE, Cortex-M4)

## Topics so far

- [`HSI_Clock_Measurement`](./HSI_Clock_Measurement) — routing the HSI clock
  out on PA8 via MCO1, and verifying it with a logic analyzer.
- [`HSE_Clock_Measurement`](./HSE_Clock_Measurement) — same idea with HSE
  instead, including the Nucleo-specific HSE bypass-mode wrinkle (no onboard
  crystal) and an MCO1 prescaler experiment.
