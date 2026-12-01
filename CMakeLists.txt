cmake_minimum_required(VERSION 3.13)
# initialize pico-sdk from GIT
# (note this can come from environment, CMake cache etc)
set(PICO_SDK_FETCH_FROM_GIT on)

# Route printf/stdio over a USB CDC serial port (tinyusb CDC class).
# Must be set BEFORE pico_sdk_init() - the SDK expands it while initializing.
# pico-sdk ships its own CDC tusb_config.h + descriptors when the app has none.
set(PICO_STDIO_USB ON)

# Pico 2 with RP2350 in the 48-GPIO "B" package (our hardware). The stock
# "pico2" board definition targets the 30-GPIO "A" package, which breaks PIO
# routing for pins 32-47 (the rotary knobs). See src/boards/pico2b.h.
# Must be set BEFORE pico_sdk_init().
set(PICO_BOARD pico2b CACHE STRING "Board type in use" FORCE)
# Let the SDK's board discovery find the project-local board header.
set(PICO_BOARD_HEADER_DIRS ${CMAKE_CURRENT_LIST_DIR}/src/boards)

include(pico_sdk_import.cmake)
include(pico_extras_import.cmake)
project(picodexed)
pico_sdk_init()

# USB MIDI (TinyUSB) support - set to ON to add the USB MIDI device
# (plain set(), not option(), so editing this line always takes effect)
set(USE_USB_MIDI OFF)

add_executable(picodexed)

target_sources(picodexed PUBLIC
    ${CMAKE_CURRENT_LIST_DIR}/src/main.cpp
    ${CMAKE_CURRENT_LIST_DIR}/src/pico_perf.cpp
    ${CMAKE_CURRENT_LIST_DIR}/src/mididevice.cpp
    ${CMAKE_CURRENT_LIST_DIR}/src/picodexed.cpp
    ${CMAKE_CURRENT_LIST_DIR}/src/serialmidi.cpp
    ${CMAKE_CURRENT_LIST_DIR}/src/sounddevice.cpp
    ${CMAKE_CURRENT_LIST_DIR}/src/display.cpp
    ${CMAKE_CURRENT_LIST_DIR}/libs/ssd1306.c
    ${CMAKE_CURRENT_LIST_DIR}/libs/encoder.cpp
    ${CMAKE_CURRENT_LIST_DIR}/libs/knob.cpp
    ${CMAKE_CURRENT_LIST_DIR}/libs/knobs.cpp
    ${CMAKE_CURRENT_LIST_DIR}/libs/cv.cpp
)

if (USE_USB_MIDI)
    target_sources(picodexed PUBLIC
        ${CMAKE_CURRENT_LIST_DIR}/src/usbmidi.cpp
        ${CMAKE_CURRENT_LIST_DIR}/src/usbtask.c
        ${CMAKE_CURRENT_LIST_DIR}/src/usb_descriptors.c
    )
    target_compile_definitions(picodexed PUBLIC USE_USB_MIDI=1)
endif()

add_subdirectory(synth_dexed)

# Make sure TinyUSB can find tusb_config.h
target_include_directories(picodexed PUBLIC
    ${CMAKE_CURRENT_LIST_DIR}/src
    ${CMAKE_CURRENT_LIST_DIR}/libs
    ${CMAKE_CURRENT_LIST_DIR}/synth_dexed/Synth_Dexed/src
    ${CMAKE_CURRENT_LIST_DIR}/synth_dexed
)

# PIO header generation (required by libs/encoder.h for the original encoder)
pico_generate_pio_header(picodexed ${CMAKE_CURRENT_LIST_DIR}/libs/pio_rotary_encoder.pio)

# In addition to pico_stdlib required for common PicoSDK functionality, pico_audio_i2s/pwm provide
# audio output, and (optionally) tinyusb_device/tinyusb_board provide USB MIDI support
target_link_libraries(picodexed PUBLIC synth_dexed pico_stdlib pico_multicore pico_audio_i2s pico_audio_pwm hardware_adc hardware_i2c hardware_pio)

if (USE_USB_MIDI)
    target_link_libraries(picodexed PUBLIC tinyusb_device tinyusb_board)
endif()

target_compile_definitions(picodexed PRIVATE
    PICO_AUDIO_I2S_MONO_OUTPUT=1
    PICO_AUDIO_I2S_MONO_INPUT=1
	USE_AUDIO_I2S=1
    USE_AUDIO_PWM=1
)

# Uncomment this line to enable fix for Errata RP2040-E5 (the fix requires use of GPIO 15)
#target_compile_definitions(picodexed PUBLIC PICO_RP2040_USB_DEVICE_ENUMERATION_FIX=1)

pico_add_extra_outputs(picodexed)
