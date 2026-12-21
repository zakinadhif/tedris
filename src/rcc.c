/*
 * File: src/rcc.c
 * Project: Tetris Handheld STM32F411CEU6 (BlackPill) - Bare-Metal Register
 *
 * Configures SYSCLK = 100 MHz from 25 MHz HSE crystal via PLL:
 *   PLLM = 25  -> 25 MHz / 25 = 1 MHz PLL input
 *   PLLN = 200 -> 1 MHz * 200 = 200 MHz VCO
 *   PLLP = 2   -> 200 MHz / 2 = 100 MHz SYSCLK
 *   AHB  = /1  -> 100 MHz
 *   APB1 = /2  -> 50 MHz (TIM3, TIM4 receive 2 * 50 MHz = 100 MHz)
 *   APB2 = /1  -> 100 MHz (SPI1 receives 100 MHz)
 *   Flash latency = 3 wait states (2.7 - 3.6 V, 100 MHz)
 */

#include "stm32f4xx.h"
#include "rcc.h"

void RCC_Init(void) {
    /* 1. Enable PWR peripheral clock */
    RCC->APB1ENR |= RCC_APB1ENR_PWREN;
    (void)RCC->APB1ENR;

    /* 2. Select Voltage Regulator Scale 1 (VOS[1:0] = 11, required for >84 MHz) */
    PWR->CR |= PWR_CR_VOS;

    /* 3. Enable HSE (25 MHz external crystal) and wait until ready */
    RCC->CR |= RCC_CR_HSEON;
    while ((RCC->CR & RCC_CR_HSERDY) == 0U) {
    }

    /* 4. Configure Flash caches, prefetch, and 3 wait states before raising clock */
    FLASH->ACR = FLASH_ACR_ICEN
               | FLASH_ACR_DCEN
               | FLASH_ACR_PRFTEN
               | FLASH_ACR_LATENCY_3WS;
    while ((FLASH->ACR & FLASH_ACR_LATENCY) != FLASH_ACR_LATENCY_3WS) {
    }

    /* 5. Configure AHB, APB1, and APB2 prescalers */
    RCC->CFGR &= ~(RCC_CFGR_HPRE | RCC_CFGR_PPRE1 | RCC_CFGR_PPRE2);
    RCC->CFGR |= (RCC_CFGR_HPRE_DIV1 | RCC_CFGR_PPRE1_DIV2 | RCC_CFGR_PPRE2_DIV1);

    /* 6. Configure PLL: PLLM = 25, PLLN = 200, PLLP = 2 (00b), PLLSRC = HSE, PLLQ = 4 */
    RCC->PLLCFGR = (25U << RCC_PLLCFGR_PLLM_Pos)
                 | (200U << RCC_PLLCFGR_PLLN_Pos)
                 | (0U << RCC_PLLCFGR_PLLP_Pos)
                 | RCC_PLLCFGR_PLLSRC_HSE
                 | (4U << RCC_PLLCFGR_PLLQ_Pos);

    /* 7. Enable PLL and wait until locked */
    RCC->CR |= RCC_CR_PLLON;
    while ((RCC->CR & RCC_CR_PLLRDY) == 0U) {
    }

    /* 8. Wait until voltage regulator scaling output is ready */
    while ((PWR->CSR & PWR_CSR_VOSRDY) == 0U) {
    }

    /* 9. Switch SYSCLK source to PLL and wait until active */
    RCC->CFGR = (RCC->CFGR & ~RCC_CFGR_SW) | RCC_CFGR_SW_PLL;
    while ((RCC->CFGR & RCC_CFGR_SWS) != RCC_CFGR_SWS_PLL) {
    }

    /* 10. Update CMSIS SystemCoreClock variable */
    SystemCoreClockUpdate();
}
