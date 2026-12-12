cmake_minimum_required(VERSION 3.18)
project(pump_controller C)

# ---- Target settings (Arduino Uno) ----------------------------------------
set(MCU    atmega328p)
set(F_CPU  16000000UL)

# ---- Programmer settings (override with -DAVRDUDE_PORT=... ) ---------------
set(AVRDUDE_PROGRAMMER arduino)                       # Uno/Nano bootloader
set(AVRDUDE_PORT /dev/ttyACM0 CACHE STRING "Serial port of the board")
set(AVRDUDE_BAUD 115200       CACHE STRING "115200 for Uno, 57600 for old Nano")

find_program(AVR_OBJCOPY avr-objcopy REQUIRED)
find_program(AVR_SIZE    avr-size    REQUIRED)
find_program(AVRDUDE     avrdude     REQUIRED)

# ---- Firmware --------------------------------------------------------------
set(TARGET ${PROJECT_NAME})
add_executable(${TARGET}.elf src/main.c)

target_compile_definitions(${TARGET}.elf PRIVATE F_CPU=${F_CPU})
target_compile_options(${TARGET}.elf PRIVATE
    -mmcu=${MCU} -std=gnu11 -Os -Wall -Wextra
    -ffunction-sections -fdata-sections)
target_link_options(${TARGET}.elf PRIVATE
    -mmcu=${MCU} -Wl,--gc-sections)

# ---- ELF -> HEX, print size ------------------------------------------------
set(HEX ${CMAKE_BINARY_DIR}/${TARGET}.hex)
add_custom_command(TARGET ${TARGET}.elf POST_BUILD
    COMMAND ${AVR_OBJCOPY} -O ihex -R .eeprom $<TARGET_FILE:${TARGET}.elf> ${HEX}
    COMMAND ${AVR_SIZE} --mcu=${MCU} -C $<TARGET_FILE:${TARGET}.elf>
    COMMENT "Creating ${TARGET}.hex")

# ---- `make flash` ----------------------------------------------------------
add_custom_target(flash
    COMMAND ${AVRDUDE} -p ${MCU} -c ${AVRDUDE_PROGRAMMER}
            -P ${AVRDUDE_PORT} -b ${AVRDUDE_BAUD}
            -U flash:w:${HEX}:i
    DEPENDS ${TARGET}.elf
    USES_TERMINAL
    COMMENT "Flashing ${TARGET}.hex to ${AVRDUDE_PORT}")
