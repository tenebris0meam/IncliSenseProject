/**
 * @file pwr.h
 * @brief Заголовочный файл функций периферийного модуля управления питанием
 */
#ifndef PWR_H_
#define PWR_H_

#include <stdbool.h>

/**
 * @brief Инициализировать модуль управления питанием
 * @details 
 * - включает тактирование модуля PWR
 * - устанавливает voltage scale на уровень 1 (LL_PWR_REGU_VOLTAGE_SCALE1)
 * @retval true всегда
 */
bool pwr_init (void);

#endif /* PWR_H_ */
