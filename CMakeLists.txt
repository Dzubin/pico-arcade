cmake_minimum_required(VERSION 3.13)

# The board is chosen on the command line (-DPICO_BOARD=...) or by the VS Code
# Pico extension. pimoroni_picosystem builds for the PicoSystem; any other
# board (pico, pico2 and so on) builds for the PicoCalc.
# set(PICO_BOARD pimoroni_picosystem CACHE STRING "Board type")

include(pico_sdk_import.cmake)

project(arcade C CXX ASM)
set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)
pico_sdk_init()

set(GAME_LIST
    pop says bricks runner snake whack paint maze catch match blast spell
    pong flap tictac invade hop racer dig bash slide fish count add)

# Leave ARCADE_GAME empty for the whole arcade, or name one game (for example
# -DARCADE_GAME=pong) to build just that game
set(ARCADE_GAME "" CACHE STRING "Build one game on its own")

# PicoCalc only: keep the picture clear of this many rows at the top
set(ARCADE_TOP_SKIP "0" CACHE STRING "PicoCalc rows to leave blank at the top")

# The common library: everything a game needs, and the screens around it
set(LIB_SOURCES
    lib/game.c
    lib/shell.c
    lib/gfx.c
    lib/snd.c
    lib/ui.c
    lib/util.c
    lib/player.c
    lib/sprites.c
    lib/scale.c
    lib/store.c
    lib/scores.c)

if(ARCADE_GAME)
    if(NOT ARCADE_GAME IN_LIST GAME_LIST)
        message(FATAL_ERROR "ARCADE_GAME must be one of: ${GAME_LIST}")
    endif()
    set(APP_NAME arcade_${ARCADE_GAME})
    set(APP_SOURCES single/main.c games/${ARCADE_GAME}.c)
else()
    set(APP_NAME arcade)
    set(APP_SOURCES arcade/main.c)
    foreach(game ${GAME_LIST})
        list(APPEND APP_SOURCES games/${game}.c)
    endforeach()
endif()

add_executable(${APP_NAME} ${LIB_SOURCES} ${APP_SOURCES})

set(OUR_SOURCES ${LIB_SOURCES} ${APP_SOURCES})

target_include_directories(${APP_NAME} PRIVATE
    ${CMAKE_CURRENT_LIST_DIR}
    ${CMAKE_CURRENT_LIST_DIR}/lib)

if(ARCADE_GAME)
    target_compile_definitions(${APP_NAME} PRIVATE
        ONE_GAME=game_${ARCADE_GAME}
        ONE_GAME_HEADER="games/${ARCADE_GAME}.h")
endif()

if(PICO_BOARD STREQUAL "pimoroni_picosystem")
    set(PF_SOURCES platform/picosystem/platform_picosystem.c
                   platform/pico_common/pf_save.c)
    target_include_directories(${APP_NAME} PRIVATE
        ${CMAKE_CURRENT_LIST_DIR}/platform/picosystem
        ${CMAKE_CURRENT_LIST_DIR}/platform/pico_common)
    target_link_libraries(${APP_NAME}
        pico_stdlib
        pico_bootrom
        hardware_spi
        hardware_dma
        hardware_pwm
        hardware_adc
        hardware_gpio
        hardware_clocks
        hardware_flash
        pico_flash)
    set(SYSTEM_NAME picosystem)

    # A second set of games behind Up, Up, Right, Up on the title screen. They
    # drive the PicoSystem's screen, speaker and buttons themselves, so they
    # are part of the whole arcade on this machine only.
    if(NOT ARCADE_GAME)
        set(BONUS ${CMAKE_CURRENT_LIST_DIR}/bonus)
        set(BONUS_SOURCES
            ${BONUS}/bonus_menu.c
            ${BONUS}/rats_and_ravens/rats_and_ravens.c
            ${BONUS}/rats_and_ravens/rr_settings.c
            ${BONUS}/tetris/tetris.c
            ${BONUS}/space_game/space_game.c
            ${BONUS}/space_game/space_game_keys.c
            ${BONUS}/icy_bubble/icy_bubble.c
            ${BONUS}/platform/lcd.c
            ${BONUS}/platform/audio.c
            ${BONUS}/platform/buttons.c
            ${BONUS}/platform/font-8x10.c)
        target_sources(${APP_NAME} PRIVATE ${BONUS_SOURCES})
        target_include_directories(${APP_NAME} PRIVATE
            ${BONUS}
            ${BONUS}/platform
            ${BONUS}/space_game
            ${BONUS}/icy_bubble)
        target_compile_definitions(${APP_NAME} PRIVATE ARCADE_BONUS)
        set_source_files_properties(${BONUS_SOURCES}
            PROPERTIES COMPILE_OPTIONS "-Wall")
    endif()
else()
    set(STARTER ${CMAKE_CURRENT_LIST_DIR}/picocalc-text-starter-main)
    set(PF_SOURCES platform/picocalc/platform_picocalc.c
                   platform/pico_common/pf_save.c)
    target_sources(${APP_NAME} PRIVATE
        ${STARTER}/drivers/audio.c
        ${STARTER}/drivers/lcd.c
        ${STARTER}/drivers/font-8x10.c
        ${STARTER}/drivers/southbridge.c)
    pico_generate_pio_header(${APP_NAME} ${STARTER}/drivers/audio.pio)
    target_include_directories(${APP_NAME} PRIVATE
        ${STARTER}
        ${STARTER}/drivers
        ${CMAKE_CURRENT_LIST_DIR}/platform/picocalc
        ${CMAKE_CURRENT_LIST_DIR}/platform/pico_common)
    target_compile_definitions(${APP_NAME} PRIVATE
        PF_TOP_SKIP=${ARCADE_TOP_SKIP})
    target_link_libraries(${APP_NAME}
        pico_stdlib
        pico_bootrom
        pico_multicore
        pico_rand
        hardware_spi
        hardware_dma
        hardware_i2c
        hardware_pio
        hardware_gpio
        hardware_clocks
        hardware_flash
        pico_flash)
    set(SYSTEM_NAME picocalc)
endif()

# Every .uf2 is named for the machine and the chip it is for
if(PICO_PLATFORM MATCHES "rp2350")
    set(CHIP_NAME RP2350)
else()
    set(CHIP_NAME RP2040)
endif()
set(OUTPUT ${APP_NAME}_${SYSTEM_NAME}-${CHIP_NAME})

target_sources(${APP_NAME} PRIVATE ${PF_SOURCES})

# Warnings for our own files; the drivers are somebody else's
set_source_files_properties(${OUR_SOURCES} ${PF_SOURCES}
    PROPERTIES COMPILE_OPTIONS "-Wall;-Wextra")

set_target_properties(${APP_NAME} PROPERTIES OUTPUT_NAME ${OUTPUT})
pico_enable_stdio_usb(${APP_NAME} 0)
pico_enable_stdio_uart(${APP_NAME} 0)
pico_add_extra_outputs(${APP_NAME})
