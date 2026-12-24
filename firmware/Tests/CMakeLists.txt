# SPDX-FileCopyrightText: 2026 Vadym Zakovinko
# SPDX-License-Identifier: BSD-3-Clause

cmake_minimum_required(VERSION 3.20)

# Host unit tests for the firmware modules. Built with the host compiler, separate from the SDCC firmware project.
project(putikeeg_cw_trainer_host_tests LANGUAGES C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

enable_testing()

set(FIRMWARE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/..")
include("${FIRMWARE_DIR}/cmake/firmware_version.cmake")

add_compile_options(-Wall -Wextra -Wpedantic -Werror -g -fsanitize=address,undefined -fno-sanitize-recover=all
                    -fno-omit-frame-pointer)
add_link_options(-fsanitize=address,undefined)

# The fakes directory comes first, so its board/lcd_pins.h replaces the target header.
set(HOST_INCLUDE_DIRS
    "${CMAKE_CURRENT_SOURCE_DIR}/fakes"
    "${FIRMWARE_DIR}/inc"
    "${CMAKE_CURRENT_SOURCE_DIR}/support"
    "${CMAKE_CURRENT_SOURCE_DIR}")

set(LCD_SOURCES
    "${FIRMWARE_DIR}/src/lcd/lcd.c"
    "${FIRMWARE_DIR}/src/lcd/lcd_fb.c"
    "${FIRMWARE_DIR}/src/lcd/lcd_spi.c")

add_library(lcd_test_support STATIC
    fakes/fake_lcd_pins.c
    fakes/fake_delay.c
    support/lcd_protocol_decoder.c
    support/lcd_controller_model.c)
target_include_directories(lcd_test_support PUBLIC ${HOST_INCLUDE_DIRS})

# Every test runs against each flush chunk size the configuration allows.
set(LCD_CHUNK_SIZES 32 64 128)

foreach(chunk IN LISTS LCD_CHUNK_SIZES)
  add_library(lcd_chunk${chunk} STATIC ${LCD_SOURCES})
  target_include_directories(lcd_chunk${chunk} PUBLIC ${HOST_INCLUDE_DIRS})
  target_compile_definitions(lcd_chunk${chunk} PUBLIC LCD_FLUSH_CHUNK_COLUMNS=${chunk})
endforeach()

# test_tick* and test_delay* (QA: test_qa_tick*, test_qa_delay*) test the tick and delay modules once each.
# The module groups below link their own sources. All other test_*.c files are LCD tests and run against
# every chunk size.
file(GLOB TEST_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/test_*.c")
set(TICK_TEST_PATTERN "^test_(qa_)?tick")
set(DELAY_TEST_PATTERN "^test_(qa_)?delay")

add_library(tick_real STATIC "${FIRMWARE_DIR}/src/tick/tick.c")
target_include_directories(tick_real PUBLIC ${HOST_INCLUDE_DIRS} "${FIRMWARE_DIR}/src/tick")

add_library(delay_on_fake_tick STATIC "${FIRMWARE_DIR}/src/delay/delay.c" fakes/fake_tick.c)
target_include_directories(delay_on_fake_tick PUBLIC ${HOST_INCLUDE_DIRS})

# Module test groups: a test_<group>*.c or test_qa_<group>*.c file links the sources of its group, once.
set(GFX_TEST_PATTERN "^test_(qa_)?gfx")
set(GFX_SOURCES
    "${FIRMWARE_DIR}/src/gfx/font_u8g2.c"
    "${FIRMWARE_DIR}/src/gfx/fonts.c"
    "${FIRMWARE_DIR}/src/gfx/gfx.c"
    "${FIRMWARE_DIR}/src/lcd/lcd_fb.c")
add_library(gfx_group STATIC ${GFX_SOURCES})
target_include_directories(gfx_group PUBLIC ${HOST_INCLUDE_DIRS} "${FIRMWARE_DIR}/src/gfx")

# The firmware build gets these values from CMake; host tests use the default target configuration.
set(TARGET_DEFINITIONS MCU_CLOCK_HZ=24000000UL FLASH_CODE_SIZE=61440UL)

set(EEPROM_TEST_PATTERN "^test_(qa_)?eeprom")
set(EEPROM_SOURCES "${FIRMWARE_DIR}/src/eeprom/eeprom.c" fakes/fake_iap.c)
add_library(eeprom_group STATIC ${EEPROM_SOURCES})
target_include_directories(eeprom_group PUBLIC ${HOST_INCLUDE_DIRS})
target_compile_definitions(eeprom_group PUBLIC ${TARGET_DEFINITIONS})

set(SETTINGS_TEST_PATTERN "^test_(qa_)?settings")
add_library(settings_group STATIC
    "${FIRMWARE_DIR}/src/settings/settings.c"
    "${FIRMWARE_DIR}/src/util/crc8.c"
    ${EEPROM_SOURCES})
target_include_directories(settings_group PUBLIC ${HOST_INCLUDE_DIRS} "${FIRMWARE_DIR}/src/settings")
target_compile_definitions(settings_group PUBLIC ${TARGET_DEFINITIONS})

# fake_delay.c records the LCD pin event count, so it needs fake_lcd_pins.c.
set(BUTTONS_TEST_PATTERN "^test_(qa_)?buttons")
add_library(buttons_group STATIC
    "${FIRMWARE_DIR}/src/buttons/buttons.c"
    fakes/fake_tick.c
    fakes/fake_delay.c
    fakes/fake_lcd_pins.c
    fakes/fake_button_pins.c)
target_include_directories(buttons_group PUBLIC ${HOST_INCLUDE_DIRS})

set(BACKLIGHT_TEST_PATTERN "^test_(qa_)?backlight")
add_library(backlight_group STATIC "${FIRMWARE_DIR}/src/backlight/backlight.c" fakes/fake_backlight_pwm.c)
target_include_directories(backlight_group PUBLIC ${HOST_INCLUDE_DIRS})
target_compile_definitions(backlight_group PUBLIC ${TARGET_DEFINITIONS})

# The sidetone group links the settings module, so the tests can check the tone range against settings_min/max.
set(SIDETONE_TEST_PATTERN "^test_(qa_)?sidetone")
add_library(sidetone_group STATIC
    "${FIRMWARE_DIR}/src/sidetone/sidetone.c"
    fakes/fake_sidetone_pwm.c
    fakes/fake_tick.c
    "${FIRMWARE_DIR}/src/settings/settings.c"
    "${FIRMWARE_DIR}/src/util/crc8.c"
    ${EEPROM_SOURCES})
target_include_directories(sidetone_group PUBLIC ${HOST_INCLUDE_DIRS} "${FIRMWARE_DIR}/src/settings")
target_compile_definitions(sidetone_group PUBLIC ${TARGET_DEFINITIONS})

# The keyer tests include cw/keyer_service.h and run the real sidetone for the envelope integration tests.
set(KEYER_TEST_PATTERN "^test_(qa_)?keyer")
add_library(keyer_group STATIC
    "${FIRMWARE_DIR}/src/cw/keyer.c"
    "${FIRMWARE_DIR}/src/cw/timing.c"
    fakes/fake_paddle_pins.c
    "${FIRMWARE_DIR}/src/sidetone/sidetone.c"
    fakes/fake_sidetone_pwm.c
    fakes/fake_tick.c
    "${FIRMWARE_DIR}/src/settings/settings.c"
    "${FIRMWARE_DIR}/src/util/crc8.c"
    ${EEPROM_SOURCES})
target_include_directories(keyer_group PUBLIC ${HOST_INCLUDE_DIRS} "${FIRMWARE_DIR}/src/settings")
target_compile_definitions(keyer_group PUBLIC ${TARGET_DEFINITIONS})

set(TIMING_TEST_PATTERN "^test_(qa_)?timing")
add_library(timing_group STATIC "${FIRMWARE_DIR}/src/cw/timing.c")
target_include_directories(timing_group PUBLIC ${HOST_INCLUDE_DIRS})
target_compile_definitions(timing_group PUBLIC ${TARGET_DEFINITIONS})

set(RNG_TEST_PATTERN "^test_(qa_)?rng")
add_library(rng_group STATIC "${FIRMWARE_DIR}/src/util/rng.c")
target_include_directories(rng_group PUBLIC ${HOST_INCLUDE_DIRS})

# The player tests include cw/player_service.h and run the real sidetone for the envelope tests.
set(PLAYER_TEST_PATTERN "^test_(qa_)?player")
add_library(player_group STATIC
    "${FIRMWARE_DIR}/src/cw/player.c"
    "${FIRMWARE_DIR}/src/cw/timing.c"
    "${FIRMWARE_DIR}/src/cw/morse.c"
    "${FIRMWARE_DIR}/src/sidetone/sidetone.c"
    fakes/fake_sidetone_pwm.c
    fakes/fake_tick.c
    "${FIRMWARE_DIR}/src/settings/settings.c"
    "${FIRMWARE_DIR}/src/util/crc8.c"
    ${EEPROM_SOURCES})
target_include_directories(player_group PUBLIC ${HOST_INCLUDE_DIRS})
target_compile_definitions(player_group PUBLIC ${TARGET_DEFINITIONS})

set(MORSE_TEST_PATTERN "^test_(qa_)?morse")
add_library(morse_group STATIC "${FIRMWARE_DIR}/src/cw/morse.c")
target_include_directories(morse_group PUBLIC ${HOST_INCLUDE_DIRS})

# The app tests drive the real screens with button events. The keyer and the player are fakes.
set(APP_TEST_PATTERN "^test_app")
file(GLOB APP_SOURCES CONFIGURE_DEPENDS "${FIRMWARE_DIR}/src/app/*.c")
add_library(app_group STATIC
    ${APP_SOURCES}
    "${FIRMWARE_DIR}/src/cw/morse.c"
    "${FIRMWARE_DIR}/src/cw/timing.c"
    "${FIRMWARE_DIR}/src/util/rng.c"
    "${FIRMWARE_DIR}/src/util/crc8.c"
    "${FIRMWARE_DIR}/src/settings/settings.c"
    "${FIRMWARE_DIR}/src/buttons/buttons.c"
    ${GFX_SOURCES}
    ${EEPROM_SOURCES}
    fakes/fake_keyer.c
    fakes/fake_player.c
    fakes/fake_sidetone.c
    fakes/fake_paddle_pins.c
    fakes/fake_lcd_contrast.c
    fakes/fake_backlight.c
    fakes/fake_tick_elapsed.c
    fakes/fake_tick.c
    fakes/fake_delay.c
    fakes/fake_lcd_pins.c
    fakes/fake_button_pins.c)
target_include_directories(app_group PUBLIC
    ${HOST_INCLUDE_DIRS} "${FIRMWARE_DIR}/src/app" "${FIRMWARE_DIR}/src/gfx" "${FIRMWARE_DIR}/src/settings"
    "${FIRMWARE_VERSION_INCLUDE_DIR}")
target_compile_definitions(app_group PUBLIC ${TARGET_DEFINITIONS})

set(MODULE_TEST_PATTERNS
    APP_TEST_PATTERN
    GFX_TEST_PATTERN EEPROM_TEST_PATTERN SETTINGS_TEST_PATTERN BUTTONS_TEST_PATTERN BACKLIGHT_TEST_PATTERN
    SIDETONE_TEST_PATTERN KEYER_TEST_PATTERN MORSE_TEST_PATTERN
    TIMING_TEST_PATTERN RNG_TEST_PATTERN
    PLAYER_TEST_PATTERN)
set(APP_TEST_PATTERN_LIBRARIES app_group)
set(KEYER_TEST_PATTERN_LIBRARIES keyer_group)
set(TIMING_TEST_PATTERN_LIBRARIES timing_group)
set(RNG_TEST_PATTERN_LIBRARIES rng_group)
set(PLAYER_TEST_PATTERN_LIBRARIES player_group)
set(MORSE_TEST_PATTERN_LIBRARIES morse_group)
set(SIDETONE_TEST_PATTERN_LIBRARIES sidetone_group)
set(BACKLIGHT_TEST_PATTERN_LIBRARIES backlight_group)
set(BUTTONS_TEST_PATTERN_LIBRARIES buttons_group)
set(SETTINGS_TEST_PATTERN_LIBRARIES settings_group)
set(GFX_TEST_PATTERN_LIBRARIES gfx_group)
set(EEPROM_TEST_PATTERN_LIBRARIES eeprom_group)

foreach(test_source IN LISTS TEST_SOURCES)
  get_filename_component(test_name "${test_source}" NAME_WE)
  set(module_libraries "")
  foreach(pattern_name IN LISTS MODULE_TEST_PATTERNS)
    if(test_name MATCHES "${${pattern_name}}")
      set(module_libraries ${${pattern_name}_LIBRARIES})
      break()
    endif()
  endforeach()
  if(module_libraries)
    add_executable(${test_name} "${test_source}")
    target_link_libraries(${test_name} PRIVATE ${module_libraries})
    add_test(NAME ${test_name} COMMAND ${test_name})
  elseif(test_name MATCHES "${TICK_TEST_PATTERN}")
    add_executable(${test_name} "${test_source}")
    target_link_libraries(${test_name} PRIVATE tick_real)
    add_test(NAME ${test_name} COMMAND ${test_name})
  elseif(test_name MATCHES "${DELAY_TEST_PATTERN}")
    add_executable(${test_name} "${test_source}")
    target_link_libraries(${test_name} PRIVATE delay_on_fake_tick)
    add_test(NAME ${test_name} COMMAND ${test_name})
  else()
    foreach(chunk IN LISTS LCD_CHUNK_SIZES)
      set(target_name "${test_name}_chunk${chunk}")
      add_executable(${target_name} "${test_source}")
      target_link_libraries(${target_name} PRIVATE lcd_chunk${chunk} lcd_test_support)
      add_test(NAME ${target_name} COMMAND ${target_name})
    endforeach()
  endif()
endforeach()
