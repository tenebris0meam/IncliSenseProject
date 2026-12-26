/**
 * @file pwr.c
 * @brief Функции периферийного модуля управления питанием
 */
#include "pwr.h"
#include "stm32f4xx_ll_bus.h"
#include "stm32f4xx_ll_pwr.h"

bool pwr_init (void) {
    // Включаем тактирование периферийного модуля PWR
    LL_APB1_GRP1_EnableClock(LL_APB1_GRP1_PERIPH_PWR);

    // Настраиваем регулятор на диапазон 1
    LL_PWR_SetRegulVoltageScaling(LL_PWR_REGU_VOLTAGE_SCALE1);

    return true;
}
