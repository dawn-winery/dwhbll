function(copy_mingw_runtime target)
    if (MINGW AND CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
        cmake_path(GET CMAKE_CXX_COMPILER PARENT_PATH mingw_bin)
        file(GLOB runtime_dlls
            "${mingw_bin}/libstdc++-6.dll"
            "${mingw_bin}/libgcc_s_*.dll"
            "${mingw_bin}/libwinpthread-1.dll"
        )
        if (runtime_dlls)
            add_custom_command(TARGET ${target} POST_BUILD
                COMMAND "${CMAKE_COMMAND}" -E copy_if_different
                    ${runtime_dlls} "$<TARGET_FILE_DIR:${target}>"
                VERBATIM
            )
        endif()
    endif()
endfunction()
