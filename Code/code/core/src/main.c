/**
 * @file main.c
 * @brief Главный цикл
 */
#include "main.h"
#include "rcc.h"
#include "pwr.h"
#include "gpio.h"
#include "FreeRTOS.h"
#include "stm32f4xx_ll_gpio.h"
#include "task.h"
#include <stdbool.h>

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
    if (!gpio_init()) {
        return false;
    }
    return true;
}

static void HeartbeatTask (void *pvParameters) {
    (void)pvParameters;
    const TickType_t period = pdMS_TO_TICKS(500);
    TickType_t last_wake_time = xTaskGetTickCount();
    while (true) {
        LL_GPIO_TogglePin(led.port, led.pin);
        (void)xTaskDelayUntil(&last_wake_time,
                              period);
    }
}

__attribute__((noreturn)) int main (void) {
    if (!init()) {
        ErrorHandler();
    }

    TaskHandle_t heartbeat = NULL;
    if (xTaskCreate(HeartbeatTask,
                "Heartbeat",
                configMINIMAL_STACK_SIZE,
                NULL,
                tskIDLE_PRIORITY + 1,
                &heartbeat) != pdPASS) {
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
