/**
 * @file gpio.c
 * @brief Функции периферийного модуля GPIO
 */
#include "gpio.h"
#include "stm32f4xx_ll_bus.h"

const pin_t led = { .port = GPIOC, .pin = LL_GPIO_PIN_13 };

bool gpio_init (void) {
    // Включаем такирование GPIOC
    LL_AHB1_GRP1_EnableClock(LL_AHB1_GRP1_PERIPH_GPIOC);

    LL_GPIO_InitTypeDef GPIO_InitStruct = { 0 };
    GPIO_InitStruct.Pin = led.pin;
    GPIO_InitStruct.Mode = LL_GPIO_MODE_OUTPUT;
    GPIO_InitStruct.OutputType = LL_GPIO_OUTPUT_OPENDRAIN;
    GPIO_InitStruct.Pull = LL_GPIO_PULL_NO;
    GPIO_InitStruct.Speed = LL_GPIO_SPEED_FREQ_LOW;
    if (LL_GPIO_Init(led.port, &GPIO_InitStruct) != SUCCESS) {
        return false;
    }

    LL_GPIO_SetOutputPin(led.port, led.pin);
    return true;
}
