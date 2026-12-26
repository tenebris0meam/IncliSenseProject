/**
 * @file gpio.h
 * @brief Заголовочный файл периферийного модуля GPIO
 */
#ifndef GPIO_H_
#define GPIO_H_

#include "stm32f411xe.h"
#include "stm32f4xx_ll_gpio.h"
#include <stdbool.h>

/** @brief Тип пина */
typedef struct {
    GPIO_TypeDef *port; ///< Порт пина
    uint32_t pin; ///< Маска пина
} pin_t;

/**
 * @brief Инициализировать периферийный модуль GPIO и все пины
 * @retval true если все пины успешно инициализированы
 * @retval false если хотя бы один пин не инициализировался
 */
bool gpio_init (void);

/**
 * @brief Установить состояние пина
 * @param pin Указатель на структуру пина @ref pin_t
 * @param state false - прижат к земле, true - подтянут к питанию
 */
static inline void gpio_set_state (const pin_t *const pin,
                                   const bool state) {
    return (state) ?
           (LL_GPIO_SetOutputPin(pin->port, pin->pin)) :
           (LL_GPIO_ResetOutputPin(pin->port, pin->pin));
}

/**
 * @brief Прочитать состояние пина
 * @param pin Указатель на структуру пина @ref pin_t
 * @retval true если подтянут к питанию
 * @retval false если прижат к земле
 */
static inline bool gpio_get_state (const pin_t *const pin) {
    return LL_GPIO_IsInputPinSet(pin->port, pin->pin);
}

/** @brief Пин управления светодиодом */
extern const pin_t led;

#endif /* GPIO_H_ */
