# Минимальная версия для сборки
cmake_minimum_required(VERSION 4.3.0)

project( IncliSense
    VERSION 0.0.1
    LANGUAGES C ASM
)

set( CPU_FLAGS
    -mcpu=cortex-m4
    -mthumb
    -mfpu=fpv4-sp-d16
    -mfloat-abi=hard
)

set( SECTIONS_FLAGS
    -ffunction-sections
    -fdata-sections
    -Wl,--gc-sections
)

add_compile_options( ${CPU_FLAGS} )

# --- Добавление библиотек ---
# Создаём библиотеку libcmsis
set( LIBCMSIS_DIR ${CMAKE_SOURCE_DIR}/../../STM32CubeF4/Drivers/CMSIS )
add_library( cmsis STATIC 
    ${LIBCMSIS_DIR}/Device/ST/STM32F4xx/Source/Templates/system_stm32f4xx.c
    ${LIBCMSIS_DIR}/Device/ST/STM32F4xx/Source/Templates/gcc/startup_stm32f411xe.s
)
target_include_directories( cmsis
    PUBLIC 
        ${LIBCMSIS_DIR}/Include
        ${LIBCMSIS_DIR}/Device/ST/STM32F4xx/Include
)
target_compile_definitions( cmsis 
    PUBLIC 
        STM32F4
        STM32F411xE
        HSE_VALUE=16000000
)

# Создаём библиотеку libll
set( LIBLL_DIR ${CMAKE_SOURCE_DIR}/../../STM32CubeF4/Drivers/STM32F4xx_HAL_Driver )
file( GLOB_RECURSE LIBLL_SRCS "${LIBLL_DIR}/Src/*_ll_*.c" )
list( FILTER LIBLL_SRCS EXCLUDE REGEX "(fmc|fsmc|sdmmc|usb)" )
add_library( ll STATIC )
target_link_libraries( ll 
    PUBLIC 
        cmsis
)
target_sources( ll PRIVATE ${LIBLL_SRCS} )
target_include_directories( ll 
    PUBLIC 
        ${LIBLL_DIR}/Inc
        ${CMAKE_SOURCE_DIR}/code/core/inc
)

# Создаём интерфейсную библиотеку freertos_config
add_library( freertos_config INTERFACE )
target_include_directories( freertos_config SYSTEM
    INTERFACE
        ${CMAKE_CURRENT_LIST_DIR}/code/core/inc
)
target_compile_definitions( freertos_config
    INTERFACE
        projCOVERAGE_TEST=0
)

# Добавляем FreeRTOS-Kernel
set( FREERTOS_HEAP "4" CACHE STRING "" FORCE)
set( FREERTOS_PORT "GCC_ARM_CM4F" CACHE STRING "" FORCE)
add_subdirectory( ${CMAKE_CURRENT_LIST_DIR}/../../FreeRTOS ${CMAKE_CURRENT_BINARY_DIR}/freertos )
target_link_libraries( freertos_kernel
    INTERFACE
        freertos_config
)

# --- Добавление исходников ---
# Создаём исполняемый файл
add_executable( ${PROJECT_NAME} )

target_link_libraries( ${PROJECT_NAME} 
    PRIVATE
        cmsis 
        ll
        freertos_kernel
)

# Добавляем исходные файлы
target_sources( ${PROJECT_NAME}
    PRIVATE
        ${CMAKE_SOURCE_DIR}/code/core/src/main.c
        ${CMAKE_SOURCE_DIR}/code/core/src/syscalls.c
        ${CMAKE_SOURCE_DIR}/code/core/src/rcc.c
        ${CMAKE_SOURCE_DIR}/code/core/src/pwr.c
        # src/your_file.cpp
        # src/startup.s
)

# Пути для поиска заголовочных файлов
target_include_directories( ${PROJECT_NAME}
    PRIVATE
        ${CMAKE_SOURCE_DIR}/code/core/inc
)

# --- Линковка ---
# Путь к скрипту линковщика (обязательно для микроконтроллеров)
set( LINKER_SCRIPT "${CMAKE_SOURCE_DIR}/STM32F411CE_FLASH.ld" )
target_link_options( ${PROJECT_NAME} 
    PRIVATE 
        --specs=nosys.specs
        --specs=nano.specs
        -T ${LINKER_SCRIPT} 
        ${CPU_FLAGS}
        ${SECTIONS_FLAGS}
)

# --- Генерация .bin файла (опционально) ---
add_custom_command( TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_OBJCOPY} -O binary $<TARGET_FILE:${PROJECT_NAME}> ${PROJECT_NAME}.bin
    COMMENT "Creating ${PROJECT_NAME}.bin"
)

add_custom_command( TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_SIZE} $<TARGET_FILE:${PROJECT_NAME}>
    COMMENT "Size of a ${PROJECT_NAME}:"
)

add_custom_command( TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND cp ${CMAKE_CURRENT_BINARY_DIR}/compile_commands.json ${CMAKE_SOURCE_DIR}
    COMMENT "Copying compile_commands.json"
)