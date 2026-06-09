# Opções globais da Lunar Engine.
set(ENGINE_BACKEND "VULKAN" CACHE STRING "Graphics backend: D3D12, VULKAN, or OPENGL")
set_property(CACHE ENGINE_BACKEND PROPERTY STRINGS D3D12 VULKAN OPENGL)

if(ENGINE_BACKEND STREQUAL "D3D12" AND NOT WIN32)
    message(FATAL_ERROR "D3D12 backend is only available on Windows.")
endif()

option(ENGINE_BUILD_TESTS "Build unit tests" ON)
option(ENGINE_ENABLE_TRACY "Enable Tracy profiler integration" OFF)

message(STATUS "Lunar Engine backend: ${ENGINE_BACKEND}")
