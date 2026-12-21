cmake_language(DEFER DIRECTORY "${CMAKE_SOURCE_DIR}" CALL _setup_strip_project)

function(_setup_strip_project)
    if(CMAKE_SYSTEM_NAME STREQUAL "Linux" OR CMAKE_SYSTEM_NAME STREQUAL "Android")
        add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
            COMMAND "${CMAKE_STRIP}" -d --strip-all
                    "$<TARGET_FILE:${PROJECT_NAME}>"
                    -o "$<TARGET_FILE_DIR:${PROJECT_NAME}>/stripped_$<TARGET_FILE_NAME:${PROJECT_NAME}>"
            COMMENT "Strip release binary"
        )
        add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
            COMMAND "${CMAKE_COMMAND}" -E rename
                    "$<TARGET_FILE:${PROJECT_NAME}>"
                    "$<TARGET_FILE_DIR:${PROJECT_NAME}>/debug_$<TARGET_FILE_NAME:${PROJECT_NAME}>"
        )
        add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
            COMMAND "${CMAKE_COMMAND}" -E rename
                    "$<TARGET_FILE_DIR:${PROJECT_NAME}>/stripped_$<TARGET_FILE_NAME:${PROJECT_NAME}>"
                    "$<TARGET_FILE:${PROJECT_NAME}>"
        )
    endif()
endfunction()
