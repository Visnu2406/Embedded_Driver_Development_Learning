/**
 ******************************************************************************
 * @file           : main.c
 * @author         : Visnu Muthuraman
 * @brief          : Main program body
 ******************************************************************************
 * @attention
 *
 * Copyright (c) 2026 STMicroelectronics.
 * All rights reserved.
 *
 * This software is licensed under terms that can be found in the LICENSE file
 * in the root directory of this software component.
 * If no LICENSE file comes with this software, it is provided AS-IS.
 *
 ******************************************************************************
 */

#include <stdint.h>

//Macros: In practice I don't need to do all of this, but was in the groove


//RCC
#define RCC_BASE_ADDR				0x40023800UL

#define RCC_CR_OFFSET				0x00UL

#define RCC_CR						(RCC_BASE_ADDR + RCC_CR_OFFSET)

#define RCC_CFGR_OFFSET				0x08UL

#define RCC_CFGR					(RCC_BASE_ADDR + RCC_CFGR_OFFSET)

#define RCC_AHB1ENR_OFFSET			0x30UL

#define RCC_AHB1ENR					(RCC_BASE_ADDR + RCC_AHB1ENR_OFFSET)


// GPIOA
#define GPIOA_BASE_ADDR     		0x40020000UL

#define GPIOA_MODER_OFFSET			0x00UL

#define GPIOA_MODER					(GPIOA_BASE_ADDR  + GPIOA_MODER_OFFSET)

#define GPIOA_AFRH_OFFSET			0x24UL

#define GPIOA_AFRH					(GPIOA_BASE_ADDR + GPIOA_AFRH_OFFSET)






int main(void)
{


	uint32_t *pRccCr = (uint32_t*) 	RCC_CR;
	uint32_t *pRccCfgr = (uint32_t*) RCC_CFGR;

	//1. Since NUCLEO board does not have crystal, we bypass the oscillator with external clock

	*pRccCr &= ~(1 << 18);		// clear
	*pRccCr |= (1 << 18);		// set


	//2. Configure RCC_CR register to turn on HSE External Oscillator (clock)

	*pRccCr &=  ~(1 << 16);		// clear
	*pRccCr |= (1 << 16);		// set

	// Optional step, our MCU does not have crystal but still good in practice to wait until HSE clock stabilizes (no harm) -> enable HSERDY: HSE clock ready flag
	while(!(*pRccCr & (1 << 17)));


	//3. Switch the system clock to HSE, Bits 1:0 SW[1:0]:  System Clock switch (RM0390 page 133)

	*pRccCfgr &= ~(0x3 << 0);	// clear
	*pRccCfgr |= (1 << 0);		// set


	//4. Configure the RCC_CFGR MCO1 bit fields to select HSE as clock source [22:21]

	*pRccCfgr &= ~(0x3 << 21);	// clear
	*pRccCfgr |= (1 << 22);		// set


	// Optional, but doing it for testing: setting a pre-scalar for the external clock by 4 (8 Mhz / 4 = 2 MHz)
	// bits 26:24 MCO1PRE: MCO1 pre-scaler. divide by: 110
	
	//*pRccCfgr &= ~(0x7 << 24);
	//*pRccCfgr |= (1 << 25);
	//*pRccCfgr |= (1 << 26);





	//5. Configure PA8 to AF0 mode to behave as MCO1 signal


	//5a. Enable the peripheral clock for GPIOA peripheral

	uint32_t *pRCCAhb1Enr = (uint32_t*) RCC_AHB1ENR;    // pointer variable to store address of RCC_AHB1ENR

	*pRCCAhb1Enr |= (1 << 0);	// Enable GPIOA peripheral clock


	//5b. Configure the mode of GPIOA pin 8 as alternate function mode

	uint32_t *pGPIOAModeReg = (uint32_t*) GPIOA_MODER;    // pointer variable to store address of GPIOA_MODER

	*pGPIOAModeReg &= ~(0x3 << 16);	// clear bits [17:16] for MODER8 (since we are using PA8)

	*pGPIOAModeReg |= (0x2 << 16);	// set bits [17:16] to 10 -> Alternate Function Mode


	//5c. Configure the alternate function register to set the mode 0 for PA8

	uint32_t *pGPIOAAltFuncHighReg = (uint32_t*) GPIOA_AFRH;	// pointer variable to store address of GPIOA_AFRH (GPIO alternate function high register)

	*pGPIOAAltFuncHighReg &= ~(0xF << 0);



    /* Loop forever */
	for(;;);
}
