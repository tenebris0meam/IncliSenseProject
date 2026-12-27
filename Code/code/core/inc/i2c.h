/**
 * @file i2c.h
 * @brief Заголовочный файл периферийного модуля I2C
 */
#ifndef I2C_H_
#define I2C_H_

#include "stm32f411xe.h"
#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

/**
 * @brief Инициализировать периферийный модуль I2C 
 * @param i2c Указатель на структуру регистров I2C. Может принять одно из значений: 
 *            - @arg I2C1
 *            - @arg I2C2
 *            - @arg I2C3
 * @retval true если модуль успешно инициализирован
 * @retval false если модуль не был инициализирован или передан невалидный указатель на I2C
 */
bool i2c_init(I2C_TypeDef *i2c);

/**
 * @brief Отправить данные на шину
 * @param i2c Указатель на структуру регистров I2C. Может принять одно из значений: 
 *            - @arg I2C1
 *            - @arg I2C2
 *            - @arg I2C3
 * @param address адрес устройства, которому передаются данные
 * @param data указатель на буфер с данными
 * @param size размер данных в байтах
 * @retval true если данные успешно отправлены
 * @retval false если данные не были отправлены
 */
bool i2c_write(I2C_TypeDef *i2c, 
               uint8_t address,
               const uint8_t *data,
               size_t size);

/**
 * @brief Получить данные с шины
 * @param i2c Указатель на структуру регистров I2C. Может принять одно из значений: 
 *            - @arg I2C1
 *            - @arg I2C2
 *            - @arg I2C3
 * @param address адрес устройства, с которого считываются данные
 * @param[out] data указатель на буфер для сохранения прочитанных данных
 * @param size размер буфера в байтах
 * @retval true если данные успешно считаны
 * @retval false если данные не были считаны
 */
bool i2c_read(I2C_TypeDef *i2c, 
              uint8_t address,
              uint8_t *data,
              size_t size);

/**
 * @brief Отправить данные в регистр устройства
 * @param i2c Указатель на структуру регистров I2C. Может принять одно из значений: 
 *            - @arg I2C1
 *            - @arg I2C2
 *            - @arg I2C3
 * @param address адрес устройства, которому передаются данные
 * @param reg адрес регистра устройства
 * @param data указатель на буфер с данными
 * @param size размер данных в байтах
 * @retval true если данные успешно отправлены
 * @retval false если данные не были отправлены
 */
bool i2c_mem_write(I2C_TypeDef *i2c, 
                   uint8_t address,
                   uint8_t reg,
                   const uint8_t *data,
                   size_t size);

/**
 * @brief Получить данные из регистра устройства
 * @param i2c Указатель на структуру регистров I2C. Может принять одно из значений: 
 *            - @arg I2C1
 *            - @arg I2C2
 *            - @arg I2C3
 * @param address адрес устройства, с которого считываются данные
 * @param reg адрес регистра устройства
 * @param[out] data указатель на буфер для сохранения прочитанных данных
 * @param size размер буфера в байтах
 * @retval true если данные успешно считаны
 * @retval false если данные не были считаны
 */
bool i2c_mem_read(I2C_TypeDef *i2c, 
                  uint8_t address,
                  uint8_t reg,
                  uint8_t *data,
                  size_t size);

#endif /* I2C_H_ */
