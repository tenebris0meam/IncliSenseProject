# Минимальная версия для сборки
cmake_minimum_required(VERSION 4.3.0)

project( IncliSense
    VERSION 0.0.1
    LANGUAGES C ASM
)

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

# --- Добавление исходников ---
# Создаём исполняемый файл
add_executable( ${PROJECT_NAME} )

target_link_libraries( ${PROJECT_NAME} 
    PRIVATE
        cmsis 
        ll
)

# Добавляем исходные файлы
target_sources( ${PROJECT_NAME}
    PRIVATE
        ${CMAKE_SOURCE_DIR}/code/core/src/main.c
        ${CMAKE_SOURCE_DIR}/code/core/src/syscalls.c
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
)

# --- Генерация .bin файла (опционально) ---
add_custom_command( TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_OBJCOPY} -O binary $<TARGET_FILE:${PROJECT_NAME}> ${PROJECT_NAME}.bin
    COMMENT "Creating ${PROJECT_NAME}.bin"
)

add_custom_command( TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND cp ${CMAKE_CURRENT_BINARY_DIR}/compile_commands.json ${CMAKE_SOURCE_DIR}
    COMMENT "Copying compile_commands.json"
)