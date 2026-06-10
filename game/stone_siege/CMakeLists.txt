add_executable(stone_siege
    main.cpp
    stone_siege_game.cpp
    scene_setup.cpp
)

target_link_libraries(stone_siege PRIVATE lunar_engine)
target_include_directories(stone_siege PRIVATE
    ${CMAKE_SOURCE_DIR}/third_party/imgui
)

add_custom_command(TARGET stone_siege POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_SOURCE_DIR}/assets"
        "$<TARGET_FILE_DIR:stone_siege>/assets"
    COMMENT "Copiando assets Stone Siege"
)

if(WIN32)
    set(_vcpkg_bin "${CMAKE_BINARY_DIR}/vcpkg_installed/${VCPKG_TARGET_TRIPLET}/bin")
    if(EXISTS "${_vcpkg_bin}")
        add_custom_command(TARGET stone_siege POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_directory
                "${_vcpkg_bin}"
                "$<TARGET_FILE_DIR:stone_siege>"
            COMMENT "Copiando DLLs do vcpkg para stone_siege"
        )
    endif()
endif()
