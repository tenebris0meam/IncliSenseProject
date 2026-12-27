/**
 * @file gpio.c
 * @brief Функции периферийного модуля GPIO
 */
#include "gpio.h"
#include "stm32f4xx_ll_bus.h"

const pin_t led = { .port = GPIOC, .pin = LL_GPIO_PIN_13 };
const pin_t scl = { .port = GPIOB, .pin = LL_GPIO_PIN_6 };
const pin_t sda = { .port = GPIOB, .pin = LL_GPIO_PIN_7 };
const pin_t first_mpu_ad0 = { .port = GPIOA, .pin = LL_GPIO_PIN_0 };
const pin_t second_mpu_ad0 = { .port = GPIOA, .pin = LL_GPIO_PIN_1 };
const pin_t first_mpu_int = { .port = GPIOB, .pin = LL_GPIO_PIN_0 };
const pin_t second_mpu_int = { .port = GPIOB, .pin = LL_GPIO_PIN_1 };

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

    // Включаем тактирование GPIOB
    LL_AHB1_GRP1_EnableClock(LL_AHB1_GRP1_PERIPH_GPIOB);

    GPIO_InitStruct.Pin = scl.pin | sda.pin;
    GPIO_InitStruct.Mode = LL_GPIO_MODE_ALTERNATE;
    GPIO_InitStruct.Alternate = LL_GPIO_AF_4;
    GPIO_InitStruct.OutputType = LL_GPIO_OUTPUT_OPENDRAIN;
    GPIO_InitStruct.Pull = LL_GPIO_PULL_NO;
    GPIO_InitStruct.Speed = LL_GPIO_SPEED_FREQ_LOW;
    if (LL_GPIO_Init(scl.port, &GPIO_InitStruct) != SUCCESS) {
        return false;
    }

    GPIO_InitStruct.Pin = first_mpu_int.pin | second_mpu_int.pin;
    GPIO_InitStruct.Mode = LL_GPIO_MODE_INPUT;
    GPIO_InitStruct.Pull = LL_GPIO_PULL_NO;
    if (LL_GPIO_Init(first_mpu_int.port, &GPIO_InitStruct) != SUCCESS) {
        return false;
    }

    // Включаем тактирование GPIOA
    LL_AHB1_GRP1_EnableClock(LL_AHB1_GRP1_PERIPH_GPIOA);

    GPIO_InitStruct.Pin = first_mpu_ad0.pin | second_mpu_ad0.pin;
    GPIO_InitStruct.Mode = LL_GPIO_MODE_OUTPUT;
    GPIO_InitStruct.OutputType = LL_GPIO_OUTPUT_PUSHPULL;
    GPIO_InitStruct.Pull = LL_GPIO_PULL_NO;
    GPIO_InitStruct.Speed = LL_GPIO_SPEED_FREQ_LOW;
    if (LL_GPIO_Init(first_mpu_ad0.port, &GPIO_InitStruct) != SUCCESS) {
        return false;
    }

    LL_GPIO_ResetOutputPin(first_mpu_ad0.port, first_mpu_ad0.pin);
    LL_GPIO_SetOutputPin(second_mpu_ad0.port, second_mpu_ad0.pin);
    return true;
}
