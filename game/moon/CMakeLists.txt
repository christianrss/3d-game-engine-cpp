add_executable(moon_ops
    main.cpp
    moon_game.cpp
    scene_setup.cpp
)

target_link_libraries(moon_ops PRIVATE lunar_engine)

add_custom_command(TARGET moon_ops POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/scripts"
        "$<TARGET_FILE_DIR:moon_ops>/scripts"
    COMMENT "Copiando scripts Lua"
)

add_custom_command(TARGET moon_ops POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_SOURCE_DIR}/assets"
        "$<TARGET_FILE_DIR:moon_ops>/assets"
    COMMENT "Copiando assets Moon Ops"
)

if(WIN32)
    set(_vcpkg_bin "${CMAKE_BINARY_DIR}/vcpkg_installed/${VCPKG_TARGET_TRIPLET}/bin")
    if(EXISTS "${_vcpkg_bin}")
        add_custom_command(TARGET moon_ops POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_directory
                "${_vcpkg_bin}"
                "$<TARGET_FILE_DIR:moon_ops>"
            COMMENT "Copiando DLLs do vcpkg para moon_ops"
        )
    endif()
endif()
