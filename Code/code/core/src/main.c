/**
 * @file main.c
 * @brief Главный цикл
 */
#include "main.h"
#include "rcc.h"
#include "pwr.h"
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
    return true;
}

void main (void) {
    if (!init()) {
        ErrorHandler();
    }

    while (true) {
        asm("nop");
    }
}

__attribute__((noreturn)) void ErrorHandler (void) {
    while (true) {
        asm("nop");
    }
}