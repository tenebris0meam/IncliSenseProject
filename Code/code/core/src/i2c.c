/**
 * @file i2c.c
 * @brief Функции периферийного модуля I2C
 */
#include "i2c.h"
#include "stm32f4xx_ll_i2c.h"
#include "stm32f4xx_ll_bus.h"
#include "system_stm32f4xx.h"

#define I2C_TIMEOUT_MS (10U) ///< Таймаут ожидания флага, 10 мс

/**
 * @brief Создать из адреса устройства сигнатуру записи данных на устройства
 * @param addr Адрес устройства
 * @return Сигнатура записи: адрес сдвинут влево на один бит, и нулевой бит сброшен
 */
#define I2C_WRITE(addr) ((addr << 1) & 0xFE)

/**
 * @brief Создать из адреса устройства сигнатуру чтения данных с устройства
 * @param addr Адрес устройства
 * @return Сигнатура чтения: адрес сдвинут влево на один бит, и нулевой бит установлен
 */
#define I2C_READ(addr) ((addr << 1) | 0x01)

bool i2c_init (I2C_TypeDef *i2c) {
    if (i2c == I2C1) {
        LL_APB1_GRP1_EnableClock(LL_APB1_GRP1_PERIPH_I2C1);
    } else if (i2c == I2C2) {
        LL_APB1_GRP1_EnableClock(LL_APB1_GRP1_PERIPH_I2C2);
    } else if (i2c == I2C3) {
        LL_APB1_GRP1_EnableClock(LL_APB1_GRP1_PERIPH_I2C3);
    } else {
        return false;
    }
    
    LL_I2C_InitTypeDef I2C_InitStruct = { 0 };
    I2C_InitStruct.PeripheralMode = LL_I2C_MODE_I2C;
    I2C_InitStruct.TypeAcknowledge = LL_I2C_ACK;
    I2C_InitStruct.ClockSpeed = 100000;
    I2C_InitStruct.OwnAddrSize = LL_I2C_OWNADDRESS1_7BIT;
    I2C_InitStruct.OwnAddress1 = 0;
    I2C_InitStruct.DutyCycle = LL_I2C_DUTYCYCLE_2;
    if (LL_I2C_Init(i2c, &I2C_InitStruct) != SUCCESS) {
        return false;
    }

    LL_I2C_Enable(i2c);
    return true;
}

/**
 * @brief Есть ли ошибки I2C
 * @param i2c Указатель на структуру регистров I2C. Может принять одно из значений: 
 *            - @arg I2C1
 *            - @arg I2C2
 *            - @arg I2C3
 * @retval true если одна из ошибок:
 *              - Acknowledge Failed (AF)
 *              - Bus ERRor (BERR)
 *              - ARbitration LOst (ARLO)
 *              - OVerRun (OVR)
 *         была обнаружена
 * @retval false если ошибок нет
 */
static inline bool i2c_has_error (I2C_TypeDef *i2c) {
    return (LL_I2C_IsActiveFlag_AF(i2c) || 
            LL_I2C_IsActiveFlag_BERR(i2c) || 
            LL_I2C_IsActiveFlag_ARLO(i2c) || 
            LL_I2C_IsActiveFlag_OVR(i2c));
}

/**
 * @brief Подождать флага I2C с таймаутом
 * @param i2c Указатель на структуру регистров I2C. Может принять одно из значений: 
 *            - @arg I2C1
 *            - @arg I2C2
 *            - @arg I2C3
 * @param flag_check Указатель на функцию; может приять одно их значений: 
 *                   @arg LL_I2C_IsActiveFlag_TXE
 *                   @arg LL_I2C_IsActiveFlag_BTF
 *                   @arg LL_I2C_IsActiveFlag_RXNE
 *                   @arg LL_I2C_IsActiveFlag_SB
 *                   @arg LL_I2C_IsActiveFlag_ADDR
 *                   @arg LL_I2C_IsActiveFlag_ADD10
 *                   @arg LL_I2C_IsActiveFlag_AF
 *                   @arg LL_I2C_IsActiveFlag_STOP
 *                   @arg LL_I2C_IsActiveFlag_BERR
 *                   @arg LL_I2C_IsActiveFlag_ARLO
 *                   @arg LL_I2C_IsActiveFlag_OVR
 *                   @arg LL_I2C_IsActiveFlag_BUSY
 *                   @arg LL_I2C_IsActiveFlag_DUAL
 *                   @arg LL_I2C_IsActiveFlag_GENCALL
 *                   @arg LL_I2C_IsActiveFlag_MSL
 * @param expected_value Состояние флага, которое нужно подождать: 
 *                       @arg 0 флаг сброшен
 *                       @arg 1 флаг установлен
 * @param timeout Таймаут ожидания, мс
 * @retval true если флаг перешёл в ожидаемое состояние раньше истечения таймаута
 * @retval false если истёк таймаут и флаг не перешёл в ожидаемое состояние
 */
static inline bool i2c_wait_flag (I2C_TypeDef *i2c, 
                                  uint32_t (*flag_check) (I2C_TypeDef *), 
                                  uint32_t expected_state, 
                                  uint32_t timeout) {
    uint32_t start_time = DWT->CYCCNT;
    uint32_t timeout_tick = (SystemCoreClock / 1000) * timeout;
    while (flag_check(i2c) != expected_state) {
        if (i2c_has_error(i2c)) {
            return false;
        }
        if ((DWT->CYCCNT - start_time) >= timeout_tick) {
            return false;
        }
    }
    return true;
}

/**
 * @brief Сгенерировать условие старта транзакции с ожиданием флага
 * @param i2c Указатель на структуру регистров I2C. Может принять одно из значений: 
 *            - @arg I2C1
 *            - @arg I2C2
 *            - @arg I2C3
 * @retval true если условие сгенерировано
 * @retval false если истёк таймаут ожидания бита SB
 */
static inline bool i2c_make_start_condition (I2C_TypeDef *i2c) {
    LL_I2C_GenerateStartCondition(i2c);
    return i2c_wait_flag(i2c, 
                         LL_I2C_IsActiveFlag_SB, 
                         1, 
                         I2C_TIMEOUT_MS);
}

/**
 * @brief Передать адрес устройства, к которому мы обращаемся
 * @param i2c Указатель на структуру регистров I2C. Может принять одно из значений: 
 *            - @arg I2C1
 *            - @arg I2C2
 *            - @arg I2C3
 * @param address сигнатура записи или чтения @ref I2C_WRITE() @ref I2C_READ()
 * @retval true если передача успешна
 * @retval false если истёк таймаут ожидания бита ADDR
 */
static inline bool i2c_transmit_address (I2C_TypeDef *i2c, 
                                         const uint8_t address) {
    LL_I2C_TransmitData8(i2c, address);
    return i2c_wait_flag(i2c, 
                         LL_I2C_IsActiveFlag_ADDR, 
                         1, 
                         I2C_TIMEOUT_MS);
}

/**
 * @brief Передать данные на устройство
 * @param i2c Указатель на структуру регистров I2C. Может принять одно из значений: 
 *            - @arg I2C1
 *            - @arg I2C2
 *            - @arg I2C3
 * @param data Данные для передачи
 * @retval true если передача успешна
 * @retval false если истёк таймаут ожидания бита TXE
 */
static inline bool i2c_transmit_data (I2C_TypeDef *i2c, 
                                      const uint8_t data) {
    if (!i2c_wait_flag(i2c,
                       LL_I2C_IsActiveFlag_TXE, 
                       1, 
                       I2C_TIMEOUT_MS)) {
        return false;
    }
    LL_I2C_TransmitData8(i2c, data);
    return true;
}

/**
 * @brief Получить данные с устройства
 * @param i2c Указатель на структуру регистров I2C. Может принять одно из значений: 
 *            - @arg I2C1
 *            - @arg I2C2
 *            - @arg I2C3
 * @param data Указатель на ячейку для сохранения считанных данных
 * @warning Функция не проверяет указатель data на равенство NULL.
 *          Убедиться, что указатель валиден, должна вызывающая сторона
 * @retval true если чтение успешно
 * @retval false если истёк таймаут ожидания бита RXNE
 */
static inline bool i2c_receive_data (I2C_TypeDef *i2c, 
                                     uint8_t *const data) {
    if (!i2c_wait_flag(i2c,
                       LL_I2C_IsActiveFlag_RXNE, 
                       1, 
                       I2C_TIMEOUT_MS)) {
        return false;
    }
    *data = LL_I2C_ReceiveData8(i2c);
    return true;
}

/**
 * @brief Получить буфер данных с устройства
 * @param i2c Указатель на структуру регистров I2C. Может принять одно из значений: 
 *            - @arg I2C1
 *            - @arg I2C2
 *            - @arg I2C3
 * @param data Указатель на область памяти для сохранения считанных данных
 * @param size Размер области памяти
 * @warning Функция не проверяет указатель data и переменную size на равенство NULL.
 *          Убедиться, что указатель валиден, должна вызывающая сторона
 * @retval true если чтение успешно
 * @retval false если чтение завершилось с ошибкой
 */
static inline bool i2c_receive_buffer (I2C_TypeDef *i2c, 
                                       uint8_t *const data, 
                                       size_t size) {
    if (size == 1) {
        LL_I2C_AcknowledgeNextData(i2c, LL_I2C_NACK);
        LL_I2C_ClearFlag_ADDR(i2c);
        LL_I2C_GenerateStopCondition(i2c);

        if (!i2c_receive_data(i2c, data)) {
            return false;
        }
    } else if (size == 2) {
        LL_I2C_AcknowledgeNextData(i2c, LL_I2C_ACK);
        LL_I2C_EnableBitPOS(i2c);

        LL_I2C_ClearFlag_ADDR(i2c);
        LL_I2C_AcknowledgeNextData(i2c, LL_I2C_NACK);

        if (!i2c_wait_flag(i2c,
                           LL_I2C_IsActiveFlag_BTF, 
                           1, 
                           I2C_TIMEOUT_MS)) {
            return false;
        }

        LL_I2C_GenerateStopCondition(i2c);
        data[0] = LL_I2C_ReceiveData8(i2c);
        data[1] = LL_I2C_ReceiveData8(i2c);
        LL_I2C_DisableBitPOS(i2c);
    } else {
        LL_I2C_AcknowledgeNextData(i2c, LL_I2C_ACK);
        LL_I2C_ClearFlag_ADDR(i2c);
        
        for (uint32_t i = 0; i < size - 3; ++i) {
            if (!i2c_receive_data(i2c, data + i)) {
                return false;
            }
        }
        if (!i2c_wait_flag(i2c, 
                           LL_I2C_IsActiveFlag_BTF, 
                           1, 
                           I2C_TIMEOUT_MS)) {
            return false;
        }
        LL_I2C_AcknowledgeNextData(i2c, LL_I2C_NACK);
        data[size - 3] = LL_I2C_ReceiveData8(i2c);
        LL_I2C_GenerateStopCondition(i2c);
        data[size - 2] = LL_I2C_ReceiveData8(i2c);

        if (!i2c_receive_data(i2c, data + size - 1)) {
            return false;
        }
    }
    return true;
}

/** 
 * @brief Прервать начатую транзакцию 
 * @param i2c Указатель на структуру регистров I2C. Может принять одно из значений: 
 *            - @arg I2C1
 *            - @arg I2C2
 *            - @arg I2C3
 */
static inline void i2c_abort_transaction (I2C_TypeDef *i2c) {
    if (!LL_I2C_IsActiveFlag_ARLO(i2c)) {
        LL_I2C_GenerateStopCondition(i2c);
    }
    LL_I2C_ClearFlag_AF(i2c);
    LL_I2C_ClearFlag_BERR(i2c);
    LL_I2C_ClearFlag_ARLO(i2c);
    LL_I2C_ClearFlag_OVR(i2c);
    return;
}

bool i2c_write (I2C_TypeDef *i2c, 
                uint8_t address,
                const uint8_t *data,
                size_t size) {
    if (!size || !data || !i2c) {
        return false;
    }

    if (!i2c_wait_flag(i2c,
                       LL_I2C_IsActiveFlag_BUSY, 
                       0, 
                       I2C_TIMEOUT_MS)) {
        return false;
    }

    if (!i2c_make_start_condition(i2c)) {
        return false;
    }

    if (!i2c_transmit_address(i2c, I2C_WRITE(address))) {
        i2c_abort_transaction(i2c);
        return false;
    }
    LL_I2C_ClearFlag_ADDR(i2c);

    for (uint32_t i = 0; i < size; ++i) {
        if (!i2c_transmit_data(i2c, data[i])) {
            i2c_abort_transaction(i2c);
            return false;
        }
    }

    if (!i2c_wait_flag(i2c, 
                       LL_I2C_IsActiveFlag_BTF, 
                       1, 
                       I2C_TIMEOUT_MS)) {
        i2c_abort_transaction(i2c);
        return false;
    }
    LL_I2C_GenerateStopCondition(i2c);
    return true;
}

bool i2c_read (I2C_TypeDef *i2c, 
               uint8_t address,
               uint8_t *data,
               size_t size) {
    if (!size || !data || !i2c) {
        return false;
    }

    if (!i2c_wait_flag(i2c,
                       LL_I2C_IsActiveFlag_BUSY, 
                       0, 
                       I2C_TIMEOUT_MS)) {
        return false;
    }

    if (!i2c_make_start_condition(i2c)) {
        return false;
    }

    if (!i2c_transmit_address(i2c, I2C_READ(address))) {
        i2c_abort_transaction(i2c);
        return false;
    }

    if (i2c_receive_buffer(i2c, data, size)) {
        i2c_abort_transaction(i2c);
        return false;
    }

    return true;
}

bool i2c_mem_write (I2C_TypeDef *i2c, 
                    uint8_t address,
                    uint8_t reg,
                    const uint8_t *data,
                    size_t size) {
    if (!size || !data || !i2c) {
        return false;
    }

    if (!i2c_wait_flag(i2c, 
                       LL_I2C_IsActiveFlag_BUSY, 
                       0, 
                       I2C_TIMEOUT_MS)) {
        return false;
    }

    if (!i2c_make_start_condition(i2c)) {
        return false;
    }

    if (!i2c_transmit_address(i2c, I2C_WRITE(address))) {
        i2c_abort_transaction(i2c);
        return false;
    }
    LL_I2C_ClearFlag_ADDR(i2c);

    if (!i2c_transmit_data(i2c, reg)) {
        i2c_abort_transaction(i2c);
        return false;
    }

    for (uint32_t i = 0; i < size; ++i) {
        if (!i2c_transmit_data(i2c, data[i])) {
            i2c_abort_transaction(i2c);
            return false;
        }
    }

    if (!i2c_wait_flag(i2c,
                       LL_I2C_IsActiveFlag_BTF, 
                       1, 
                       I2C_TIMEOUT_MS)) {
        i2c_abort_transaction(i2c);
        return false;
    }
    LL_I2C_GenerateStopCondition(i2c);
    return true;
}

bool i2c_mem_read (I2C_TypeDef *i2c, 
                   uint8_t address,
                   uint8_t reg,
                   uint8_t *data,
                   size_t size) {
    if (!size || !data || !i2c) {
        return false;
    }

    if (!i2c_wait_flag(i2c,
                       LL_I2C_IsActiveFlag_BUSY, 
                       0, 
                       I2C_TIMEOUT_MS)) {
        return false;
    }

    if (!i2c_make_start_condition(i2c)) {
        return false;
    }

    if (!i2c_transmit_address(i2c, I2C_WRITE(address))) {
        i2c_abort_transaction(i2c);
        return false;
    }
    LL_I2C_ClearFlag_ADDR(i2c);

    if (!i2c_transmit_data(i2c, reg)) {
        i2c_abort_transaction(i2c);
        return false;
    }

    if (!i2c_wait_flag(i2c,
                       LL_I2C_IsActiveFlag_BTF, 
                       1, 
                       I2C_TIMEOUT_MS)) {
        i2c_abort_transaction(i2c);
        return false;
    }

    if (!i2c_make_start_condition(i2c)) {
        i2c_abort_transaction(i2c);
        return false;
    }

    if (!i2c_transmit_address(i2c, I2C_READ(address))) {
        i2c_abort_transaction(i2c);
        return false;
    }

    if (!i2c_receive_buffer(i2c, data, size)) {
        i2c_abort_transaction(i2c);
        return false;
    }

    return true;
}
