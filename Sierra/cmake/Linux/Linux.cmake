function(BuildLinuxExecutable SOURCE_FILES)
    # Have a folder for all temporary resources
    set(RESOURCES_DIRECTORY_PATH "${CMAKE_CURRENT_BINARY_DIR}/Resources")

    # Copy icon to resources folder
    set(ICON_OUTPUT_PATH "${RESOURCES_DIRECTORY_PATH}/${SIERRA_APPLICATION_NAME}Icon.ico")
    configure_file(${SIERRA_APPLICATION_ICON_ICO} ${ICON_OUTPUT_PATH} COPYONLY)

    # Define desktop file data (its version is that of the desktop entry specification, not of the application)
    string(CONCAT DESKTOP_FILE_DATA
        "[Desktop Entry]\n"
        "Version=1.5\n"
        "Type=Application\n"
        "Terminal=false\n"
        "Exec=${CMAKE_CURRENT_BINARY_DIR}/${SIERRA_APPLICATION_NAME}\n"
        "Name=${SIERRA_APPLICATION_NAME}\n"
        "Icon=${ICON_OUTPUT_PATH}\n"
    )

    # Create and write to desktop file
    set(DESKTOP_FILE_PATH "$ENV{HOME}/.local/share/applications/${SIERRA_APPLICATION_NAME}.desktop")
    file(WRITE "${DESKTOP_FILE_PATH}" "${DESKTOP_FILE_DATA}")

    # Create executable
    add_executable(${SIERRA_APPLICATION_NAME} ${SOURCE_FILES})

    # Copy resources to resources folder
    set(RESOURCES_DIRECTORY_PATH "${CMAKE_SOURCE_DIR}/resources")
    file(GLOB_RECURSE RESOURCES_DIRECTORY_ITEMS "${RESOURCES_DIRECTORY_PATH}/*.*")
    list(LENGTH RESOURCES_DIRECTORY_ITEMS RESOURCES_DIRECTORY_ITEMS_LENGTH)
    if(RESOURCES_DIRECTORY_ITEMS_LENGTH GREATER 0)
        add_custom_command(TARGET ${SIERRA_APPLICATION_NAME} PRE_BUILD COMMAND ${CMAKE_COMMAND} -E copy_directory "${RESOURCES_DIRECTORY_PATH}" "${CMAKE_BINARY_DIR}/Resources")
    endif()
endfunction()