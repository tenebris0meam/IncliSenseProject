/**
 * @file rcc.h
 * @brief Заголовочный файл функций периферийного модуля RCC
 */
#ifndef RCC_H_
#define RCC_H_

#include <stdbool.h>

/** @brief Ожидаемая частота HCLK после инициализации */
#define WANTED_HCLK_FREQ_Hz (96000000UL)

/**
 * @brief Инициализировать систему тактирования
 * @details 1. устанавливает flash latency на 3 wait states,
 *          2. настраивает: 
 *              - домен SYS на 96 МГц через PLL, 
 *              - AHB - на 96 МГц, 
 *              - APB1 - на 48 МГц, 
 *              - APB2 - на 96 МГц, 
 *              - домен 48 МГц для USB,
 *          3. обновляет и проверяет SystemCoreClock
 * @retval true если система тактирования успешно инициализирована
 * @retval false если:  
 *               - частота кварца не установилась;  
 *               - частота PLL не установилась;  
 *               - SystemCoreClock не стал равным configCPU_CLOCK_HZ.
 */
bool rcc_init (void);

#endif /* RCC_H_ */
