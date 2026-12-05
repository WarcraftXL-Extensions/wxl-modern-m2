# SPDX-License-Identifier: GPL-3.0-or-later
cmake_minimum_required(VERSION 3.20)
project(wxl-modern-m2 LANGUAGES CXX)

find_package(WarcraftXL 1.2 CONFIG REQUIRED)

file(GLOB_RECURSE WXL_MODERN_M2_SRC CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp")

# The readers alone (no client code): linked by the DLL and by the tests.
file(GLOB_RECURSE WXL_MODERN_M2_FORMAT CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/format/*.cpp")
add_library(wxl-modern-m2-format STATIC ${WXL_MODERN_M2_FORMAT})
set_target_properties(wxl-modern-m2-format PROPERTIES
    CXX_STANDARD 20
    CXX_STANDARD_REQUIRED ON
    MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
target_include_directories(wxl-modern-m2-format PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_link_libraries(wxl-modern-m2-format PUBLIC WarcraftXL::sdk)
list(REMOVE_ITEM WXL_MODERN_M2_SRC ${WXL_MODERN_M2_FORMAT})

wxl_add_extension(wxl-modern-m2
    SOURCES ${WXL_MODERN_M2_SRC}
    MANIFEST wxl.json
    SETTINGS src/memory/MemorySettings.hpp
             src/render/RenderSettings.hpp
             src/render/DepthFadeSettings.hpp
             src/render/DiagnosticsSettings.hpp
             src/animate/AnimateSettings.hpp
             src/wind/WindSettings.hpp
             src/physics/PhysicsSettings.hpp
             src/character/CharacterSettings.hpp
             src/lod/LodSettings.hpp
             src/occlusion/OcclusionSettings.hpp
             src/native/NativeSettings.hpp
    LINK WarcraftXL::offsets wxl-modern-m2-format synchronization)
target_include_directories(wxl-modern-m2 PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")

# Our model programs: the HLSL of programs/ embedded as text (ModelFade.hlsl.hpp and the others, constants kModelFadeHlsl
# and the others) and compiled when the extension starts (src/render/ProgramBuild.cpp). Every target that builds that file
# embeds them.
function(wxl_modern_m2_embed_programs target)
    foreach(name ModelFade ModelPixel ParticleVertex ParticlePixel GroundConform)
        wxl_embed_text(${target} "${name}.hlsl.hpp" "k${name}Hlsl" "${PROJECT_SOURCE_DIR}/programs/${name}.hlsl")
    endforeach()
endfunction()
wxl_modern_m2_embed_programs(wxl-modern-m2)

# The native programs (wxl.gxnative, a renderer that draws the client's GX stream itself): shaders/native/<name>.hlsl
# built by DXC to <build>/Extensions/wxl-modern-m2/shaders/<name>.spv, installed beside the DLL; the renderer finds one
# by "wxl-modern-m2/<name>" (render/GroundConform.cpp). Without DXC none is built and the configure step says so.
wxl_add_native_programs(wxl-modern-m2 NAME wxl-modern-m2 DIR "${CMAKE_CURRENT_SOURCE_DIR}/shaders/native")

enable_testing()
wxl_add_load_test(wxl-modern-m2)
add_subdirectory(tests)
