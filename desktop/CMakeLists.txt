# VADER desktop: the synth as a VST3 and a VST2 plugin for Windows and Linux (DPF + NanoVG).
#
#   Linux:    cmake -S desktop -B build/desktop -DCMAKE_BUILD_TYPE=Release && cmake --build build/desktop -j
#   Windows:  the same with a MinGW-w64 toolchain (see docs/DESKTOP.md and .github/workflows/desktop.yml)
#
# The engine is the Force build's own src/engine.c (the same sound), compiled as a C library; desktop/view_bus.c stands in
# for src/overlay.c (the screen is drawn by the plugin's window), and tools/gen_desktop.py generates the
# parameter list and the pages (desktop/gen/) from the same sources the Force build uses.
cmake_minimum_required(VERSION 3.15)
project(VADER C CXX)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
set(CMAKE_C_VISIBILITY_PRESET hidden)
set(CMAKE_CXX_VISIBILITY_PRESET hidden)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()
set(CMAKE_C_FLAGS_RELEASE "-O2 -DNDEBUG")
set(CMAKE_CXX_FLAGS_RELEASE "-O3 -DNDEBUG")

get_filename_component(VADER_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/.." ABSOLUTE)
set(DPF_ROOT "${VADER_ROOT}/third_party/DPF")
add_subdirectory("${DPF_ROOT}" dpf)

# ---- the engine (C)
set(ENGINE_SRCS
  ${VADER_ROOT}/src/tables.c ${VADER_ROOT}/src/shape.c ${VADER_ROOT}/src/paths.c ${VADER_ROOT}/src/modes.c ${VADER_ROOT}/src/shapefile.c ${VADER_ROOT}/src/screen.c
  ${VADER_ROOT}/src/fx.c ${VADER_ROOT}/src/pictures.c ${VADER_ROOT}/src/qr.c ${VADER_ROOT}/src/engine.c ${VADER_ROOT}/src/web.c
  ${CMAKE_CURRENT_SOURCE_DIR}/view_bus.c)
# ---- the ZYNTH voices (C) and the Mutable Instruments engines (C++), 0.8
set(M ${VADER_ROOT}/third_party/mutable)
set(L ${VADER_ROOT}/third_party/logue-sdk)   # 0.11.0: PRO WAVES (KORG's wavetables, BSD 3-Clause)
add_library(vader_zynth STATIC
  ${VADER_ROOT}/src/zynth/engines.c ${VADER_ROOT}/src/zynth/eng_osc.c ${VADER_ROOT}/src/zynth/eng_fm.c
  ${VADER_ROOT}/src/zynth/eng_more.c ${VADER_ROOT}/src/zynth/eng_new.c ${VADER_ROOT}/src/zynth/eng_pro.c
  ${L}/websim-dsp/waves-a.c ${L}/websim-dsp/waves-b.c ${L}/websim-dsp/waves-c.c ${L}/websim-dsp/waves-d.c ${L}/websim-dsp/waves-e.c
  ${L}/websim-dsp/waves-f.c ${L}/websim-dsp/bitres_lut.c ${L}/websim-dsp/midi_to_hz_lut.c ${L}/websim-dsp/tanpi_lut.c
  ${VADER_ROOT}/src/zynth/pro_waves.cc
  ${VADER_ROOT}/third_party/lxr02open/Core/DSPAudio/wavetable.c
  ${VADER_ROOT}/src/zynth/mi_bridge.cc
  ${M}/braids/macro_oscillator.cc ${M}/braids/digital_oscillator.cc ${M}/braids/analog_oscillator.cc ${M}/braids/resources.cc
  ${M}/plaits/dsp/engine/wavetable_engine.cc ${M}/plaits/dsp/physical_modelling/modal_voice.cc
  ${M}/plaits/dsp/physical_modelling/resonator.cc ${M}/plaits/dsp/physical_modelling/string.cc
  ${M}/plaits/dsp/physical_modelling/string_voice.cc ${M}/plaits/resources.cc ${M}/stmlib/dsp/units.cc ${M}/stmlib/utils/random.cc)
target_include_directories(vader_zynth PUBLIC ${VADER_ROOT}/src/zynth)
target_include_directories(vader_zynth PRIVATE ${VADER_ROOT}/src/zynth/shim ${VADER_ROOT}/third_party/lxr02open
  ${VADER_ROOT}/third_party/lxr02open/Core ${VADER_ROOT}/third_party/lxr02open/Core/DSPAudio ${M}
  ${L}/prologue-inc ${L}/prologue-inc/utils ${L}/prologue-inc/dsp ${L}/websim-dsp)
target_compile_definitions(vader_zynth PRIVATE TEST=1 _USE_MATH_DEFINES=1)
target_compile_options(vader_zynth PRIVATE -w -O2 -ffp-contract=off $<$<COMPILE_LANGUAGE:CXX>:-fno-exceptions -fno-rtti -fno-threadsafe-statics -std=c++11>)
add_library(vader_engine STATIC ${ENGINE_SRCS})
target_link_libraries(vader_engine PUBLIC vader_zynth)
target_include_directories(vader_engine PUBLIC
  ${VADER_ROOT}/src ${VADER_ROOT}/build ${CMAKE_CURRENT_SOURCE_DIR} ${VADER_ROOT}/third_party/stb ${VADER_ROOT}/third_party/mpc-vst-plugins/wrapper)
target_compile_definitions(vader_engine PRIVATE VADER_DESKTOP=1 _GNU_SOURCE=1)
if(WIN32)
  target_compile_options(vader_engine PRIVATE -include ${CMAKE_CURRENT_SOURCE_DIR}/compat.h)
  target_link_libraries(vader_engine PUBLIC winpthread iphlpapi ws2_32)
else()
  target_link_libraries(vader_engine PUBLIC pthread m)
endif()
target_compile_options(vader_engine PRIVATE -w -O2 -ffp-contract=off)

# ---- the plugin
dpf_add_plugin(VADER
  TARGETS vst2 vst3
  UI_TYPE opengl
  USE_FILE_BROWSER
  FILES_COMMON
    gen/vader_res.cpp
  FILES_DSP
    VaderPlugin.cpp
    paths.cpp
    mirror.cpp
  FILES_UI
    VaderUI.cpp)

target_include_directories(VADER PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
# 0.11.0: the pages' pictures (tools/gen_desktop.py) are read by the assembler
set_source_files_properties(gen/vader_res.cpp PROPERTIES COMPILE_DEFINITIONS "VG_PICS=\"${VADER_ROOT}/build/desktop-gen\"" COMPILE_OPTIONS "-fno-lto")
file(GLOB VG_PIC_FILES ${VADER_ROOT}/build/desktop-gen/*)
set_source_files_properties(gen/vader_res.cpp PROPERTIES OBJECT_DEPENDS "${VG_PIC_FILES}")
target_link_libraries(VADER PUBLIC vader_engine)
if(WIN32)
  target_link_libraries(VADER PUBLIC ws2_32)   # PLUG: the link to the Force
endif()
target_include_directories(VADER-ui PRIVATE ${DPF_ROOT}/dgl/src)
