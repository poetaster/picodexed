
add_library(synth_dexed
       ${CMAKE_CURRENT_LIST_DIR}/Synth_Dexed/src/PluginFx.cpp 
       ${CMAKE_CURRENT_LIST_DIR}/Synth_Dexed/src/dexed.cpp
       ${CMAKE_CURRENT_LIST_DIR}/Synth_Dexed/src/dx7note.cpp
       ${CMAKE_CURRENT_LIST_DIR}/Synth_Dexed/src/env.cpp
       ${CMAKE_CURRENT_LIST_DIR}/Synth_Dexed/src/exp2.cpp
       ${CMAKE_CURRENT_LIST_DIR}/Synth_Dexed/src/fm_core.cpp
       ${CMAKE_CURRENT_LIST_DIR}/Synth_Dexed/src/fm_op_kernel.cpp
       ${CMAKE_CURRENT_LIST_DIR}/Synth_Dexed/src/freqlut.cpp
       ${CMAKE_CURRENT_LIST_DIR}/Synth_Dexed/src/lfo.cpp
       ${CMAKE_CURRENT_LIST_DIR}/Synth_Dexed/src/pitchenv.cpp
       ${CMAKE_CURRENT_LIST_DIR}/Synth_Dexed/src/porta.cpp
       ${CMAKE_CURRENT_LIST_DIR}/Synth_Dexed/src/sin.cpp
       ${CMAKE_CURRENT_LIST_DIR}/Synth_Dexed/src/EngineMkI.cpp
       ${CMAKE_CURRENT_LIST_DIR}/Synth_Dexed/src/EngineOpl.cpp
       ${CMAKE_CURRENT_LIST_DIR}/Synth_Dexed/src/EngineMsfa.cpp
       ${CMAKE_CURRENT_LIST_DIR}/arm_math.c
)

target_include_directories(synth_dexed INTERFACE ${CMAKE_CURRENT_LIST_DIR}/Synth_Dexed/src
	PRIVATE ${CMAKE_CURRENT_LIST_DIR}
)

# Pico build: provides boolean/constrain/millis/signed_saturate_rshift (dexed_if_common.h)
# and excludes the Arduino-dependent Compressor class
target_compile_definitions(synth_dexed PUBLIC RASPBERRYPI_PICO=1)

target_link_libraries(synth_dexed PUBLIC pico_stdlib)
