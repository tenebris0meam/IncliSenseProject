/**
 * @file main.c
 * @brief Главный цикл
 */
#include "main.h"
#include "rcc.h"
#include "pwr.h"
#include "gpio.h"
#include "i2c.h"
#include "FreeRTOS.h"
#include "stm32f411xe.h"
#include "stm32f4xx_ll_gpio.h"
#include "task.h"
#include <FreeRTOSConfig.h>
#include <stdbool.h>

/** @brief Включить периферийный модуль DWT */
static inline void enable_dwt (void) {
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    DWT->CYCCNT = 0;
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
    return;
}

/**
 * @brief Инициализировать железо
 * @retval true если инициализация успешна
 * @retval false если хотя бы один аппаратный 
 *               компонент не инициализировался
 */
static bool init (void) {
    if (!pwr_init()) {
        return false;
    }
    if (!rcc_init()) {
        return false;
    }
    enable_dwt();
    if (!gpio_init()) {
        return false;
    }
    if (!i2c_init(I2C1)) {
        return false;
    }
    return true;
}

typedef enum {
    SensorStatus_OK,
    SensorStatus_I2CError,
    SensorStatus_InvalidID,
    SensorStatus_Count
} sensor_status_t;

static sensor_status_t sensor_check (uint8_t address) {
    uint8_t whoami = 0;
    const uint8_t whoami_reg_address = 0x75;
    const uint8_t expected_value_whoami = 0x68;
    if (!i2c_mem_read(I2C1, address, whoami_reg_address, &whoami, 1)) {
        return SensorStatus_I2CError;
    }
    if (whoami != expected_value_whoami) {
        return SensorStatus_InvalidID;
    }
    return SensorStatus_OK;
}

static void SensorTask (void *pvParameters) {
    (void)pvParameters;
    const uint8_t sensor_address_0 = 0x68;
    const uint8_t sensor_address_1 = 0x69;
    uint8_t read_value_whoami = 0;
    const TickType_t period = pdMS_TO_TICKS(500);
    TickType_t last_wake_time = xTaskGetTickCount();
    while (true) {
        sensor_status_t status0 = sensor_check(sensor_address_0);
        sensor_status_t status1 = sensor_check(sensor_address_1);

        if ((status0 == SensorStatus_OK) && (status1 == SensorStatus_OK)) {
            LL_GPIO_ResetOutputPin(led.port, led.pin);
        } else if ((status0 != SensorStatus_OK) && (status1 != SensorStatus_OK)) {
            LL_GPIO_SetOutputPin(led.port, led.pin);
        } else if ((status0 != SensorStatus_OK) || (status1 != SensorStatus_OK)) {
            LL_GPIO_TogglePin(led.port, led.pin);
        }
        (void)xTaskDelayUntil(&last_wake_time,
                              period);
    }
}

__attribute__((noreturn)) int main (void) {
    if (!init()) {
        ErrorHandler();
    }

    TaskHandle_t sensor_task = NULL;
    if (xTaskCreate(SensorTask, 
                    "Sensor", 
                    configMINIMAL_STACK_SIZE, 
                    NULL, 
                    tskIDLE_PRIORITY, 
                    &sensor_task) != pdPASS) {
        ErrorHandler();
    }

    vTaskStartScheduler();

    ErrorHandler();
}

__attribute__((noreturn)) void ErrorHandler (void) {
    __disable_irq();
    while (true) {
        asm("nop");
    }
}

void vApplicationStackOverflowHook (TaskHandle_t xTask, char * pcTaskName) {
    /* Check pcTaskName for the name of the offending task,
        * or pxCurrentTCB if pcTaskName has itself been corrupted. */
    ( void ) xTask;
    ( void ) pcTaskName;

    taskDISABLE_INTERRUPTS();

    for (;;) {
        asm volatile ("nop");
    }
}
