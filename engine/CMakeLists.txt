add_library(lunar_engine STATIC)

target_include_directories(lunar_engine
    PUBLIC
        ${CMAKE_SOURCE_DIR}
)

file(GLOB_RECURSE ENGINE_SOURCES
    CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/core/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/core/jobs/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/platform/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/math/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/ecs/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/ecs/systems/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/assets/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/physics/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/world/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/vehicles/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/ai/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/save/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/animation/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/audio/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/ui/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/script/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/render/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/render/rhi/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/render/backends/opengl/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/render/backends/vulkan/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/render/passes/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/render/rt/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/render/vfx/*.cpp"
)

if(WIN32)
    file(GLOB D3D12_SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/render/backends/d3d12/*.cpp")
    list(APPEND ENGINE_SOURCES ${D3D12_SOURCES})
endif()

target_sources(lunar_engine PRIVATE ${ENGINE_SOURCES})

find_package(glm CONFIG REQUIRED)
find_package(SDL3 CONFIG REQUIRED)
find_package(spdlog CONFIG REQUIRED)
find_package(glad CONFIG REQUIRED)
find_package(volk CONFIG REQUIRED)

target_link_libraries(lunar_engine
    PUBLIC
        glm::glm
        SDL3::SDL3
        spdlog::spdlog
        glad::glad
        volk::volk
)

if(WIN32)
    target_link_libraries(lunar_engine PUBLIC d3d12 dxgi d3dcompiler)
endif()

target_compile_definitions(lunar_engine
    PUBLIC
        ENGINE_BACKEND_${ENGINE_BACKEND}=1
)

if(ENGINE_ENABLE_TRACY)
    find_package(Tracy CONFIG REQUIRED)
    target_link_libraries(lunar_engine PUBLIC Tracy::TracyClient)
    target_compile_definitions(lunar_engine PUBLIC ENGINE_ENABLE_TRACY=1)
endif()

# Dependências adicionais ligadas conforme subsistemas forem implementados
find_path(TINYGLTF_INCLUDE_DIRS "tiny_gltf.h" REQUIRED)
target_include_directories(lunar_engine PUBLIC ${TINYGLTF_INCLUDE_DIRS})

find_path(MINIAUDIO_INCLUDE_DIRS "miniaudio.h" REQUIRED)
target_include_directories(lunar_engine PUBLIC ${MINIAUDIO_INCLUDE_DIRS})

find_package(Stb REQUIRED)
target_include_directories(lunar_engine PUBLIC ${Stb_INCLUDE_DIR})

find_package(Jolt CONFIG REQUIRED)
target_link_libraries(lunar_engine PUBLIC Jolt::Jolt)

find_package(enkiTS CONFIG REQUIRED)
target_link_libraries(lunar_engine PUBLIC enkiTS::enkiTS)

find_package(imgui CONFIG REQUIRED)
target_link_libraries(lunar_engine PUBLIC imgui::imgui)

find_package(nlohmann_json CONFIG REQUIRED)
target_link_libraries(lunar_engine PUBLIC nlohmann_json::nlohmann_json)

find_package(Lua REQUIRED)
find_path(SOL2_INCLUDE_DIRS "sol/sol.hpp" REQUIRED)
target_include_directories(lunar_engine PUBLIC ${LUA_INCLUDE_DIR} ${SOL2_INCLUDE_DIRS})
target_link_libraries(lunar_engine PUBLIC ${LUA_LIBRARIES})

target_sources(lunar_engine PRIVATE
    ${CMAKE_SOURCE_DIR}/third_party/imgui/backends/imgui_impl_sdl3.cpp
    ${CMAKE_SOURCE_DIR}/third_party/imgui/backends/imgui_impl_opengl3.cpp
)
target_include_directories(lunar_engine PRIVATE
    ${CMAKE_SOURCE_DIR}/third_party/imgui
)
