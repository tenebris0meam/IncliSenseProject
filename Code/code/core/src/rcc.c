/**
 * @file rcc.c
 * @brief Функции периферийного модуля RCC
 */
#include "rcc.h"
#include "stm32f4xx_ll_rcc.h"
#include "stm32f4xx_ll_system.h"
#include "system_stm32f4xx.h"

bool rcc_init (void) {
    // Таблица 5, стр.45 refman, при Vcc=2.7..3.6V
    LL_FLASH_SetLatency(LL_FLASH_LATENCY_3);

    // Тактирование от внешнего кварца
    LL_RCC_HSE_Enable();

    // Ждём стабилизации кварца
    uint32_t max_delay = UINT32_MAX;
    while (!LL_RCC_HSE_IsReady()) {
        if (max_delay) {
            max_delay--;
        } else {
            return false;
        }
    }
    
    // Настраиваем тактирование SYS и 48MHz
    // Источник: HSE
    // PLLM: /16
    // PLLN: *192
    // PLLP: /2
    // SYS = 16/16*192/2=96MHz
    // PLLQ: /4
    // 48MHz: 16/16*192/4=48MHz
    LL_RCC_PLL_ConfigDomain_SYS(LL_RCC_PLLSOURCE_HSE, 
                                LL_RCC_PLLM_DIV_16, 
                                192, 
                                LL_RCC_PLLP_DIV_2);
    LL_RCC_PLL_ConfigDomain_48M(LL_RCC_PLLSOURCE_HSE, 
                                LL_RCC_PLLM_DIV_16, 
                                192, 
                                LL_RCC_PLLQ_DIV_4);
    
    // Включаем PLL
    LL_RCC_PLL_Enable();

    // Ждём стабилизации PLL
    max_delay = UINT32_MAX;
    while (!LL_RCC_PLL_IsReady()) {
        if (max_delay) {
            max_delay--;
        } else {
            return false;
        }
    }

    // Устанавливаем делители частоты основных шин периферии
    // AHB: /1
    // APB1: /2
    // APB2: /1
    LL_RCC_SetAHBPrescaler(LL_RCC_SYSCLK_DIV_1);
    LL_RCC_SetAPB1Prescaler(LL_RCC_APB1_DIV_2);
    LL_RCC_SetAPB2Prescaler(LL_RCC_APB2_DIV_1);

    // Переключаем SYS на PLL
    LL_RCC_SetSysClkSource(LL_RCC_SYS_CLKSOURCE_PLL);

    // Проверяем, что SYS действительно переключился на PLL
    max_delay = UINT32_MAX;
    while (LL_RCC_GetSysClkSource() != LL_RCC_SYS_CLKSOURCE_STATUS_PLL) {
        if (max_delay) {
            max_delay--;
        } else {
            return false;
        }
    }

    // Обновляем переменную SystemCoreClock и проверяем её
    SystemCoreClockUpdate();
    return (SystemCoreClock == WANTED_HCLK_FREQ_Hz);
}
