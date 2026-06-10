add_executable(urban_slice
    main.cpp
    urban_game.cpp
    scene_setup.cpp
)

target_link_libraries(urban_slice PRIVATE lunar_engine)
target_include_directories(urban_slice PRIVATE
    ${CMAKE_SOURCE_DIR}/third_party/imgui
)

add_custom_command(TARGET urban_slice POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_SOURCE_DIR}/assets"
        "$<TARGET_FILE_DIR:urban_slice>/assets"
    COMMENT "Copiando assets Urban Slice"
)

if(WIN32)
    set(_vcpkg_bin "${CMAKE_BINARY_DIR}/vcpkg_installed/${VCPKG_TARGET_TRIPLET}/bin")
    if(EXISTS "${_vcpkg_bin}")
        add_custom_command(TARGET urban_slice POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_directory
                "${_vcpkg_bin}"
                "$<TARGET_FILE_DIR:urban_slice>"
            COMMENT "Copiando DLLs do vcpkg para urban_slice"
        )
    endif()
endif()
