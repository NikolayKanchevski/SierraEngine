# Add a vendor library as targets of its own, built under <build>/vendor/<NAME>, so none of our compiler settings reach it
#   NAME                    Name of the library, and of the target created from SOURCES or INCLUDE_DIRECTORIES
#   DIRECTORY               Directory of the library (relative paths resolve against the calling CMakeLists.txt)
#   TARGETS                 Targets the library's own CMake project creates, which DIRECTORY is added with add_subdirectory for
#   SOURCES                 Files built into a static library, for libraries without a CMake project, or implementation files of header-only ones
#   INCLUDE_DIRECTORIES     Directories exposed as system includes, so their warnings never show (relative paths resolve against DIRECTORY)
#   DEFINITIONS             Definitions every target using the library is compiled with
#   LINK_LIBRARIES          Libraries the library itself needs
#   CXX_STANDARD            Standard used where the library does not pick one itself (20 by default)
#   CONSUMER                Target to link the library to, followed by PUBLIC or PRIVATE
function(SierraAddVendorLibrary)
    cmake_parse_arguments(VENDOR "" "NAME;DIRECTORY;CXX_STANDARD" "TARGETS;SOURCES;INCLUDE_DIRECTORIES;DEFINITIONS;LINK_LIBRARIES;CONSUMER" ${ARGN})
    cmake_path(ABSOLUTE_PATH VENDOR_DIRECTORY BASE_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR} NORMALIZE)
    list(GET VENDOR_CONSUMER 0 CONSUMER_TARGET)
    list(GET VENDOR_CONSUMER 1 CONSUMER_VISIBILITY)

    # Resolve paths against the library's directory
    set(INCLUDE_DIRECTORY_PATHS "")
    foreach(INCLUDE_DIRECTORY ${VENDOR_INCLUDE_DIRECTORIES})
        cmake_path(ABSOLUTE_PATH INCLUDE_DIRECTORY BASE_DIRECTORY ${VENDOR_DIRECTORY} NORMALIZE)
        list(APPEND INCLUDE_DIRECTORY_PATHS ${INCLUDE_DIRECTORY})
    endforeach()
    set(SOURCE_FILE_PATHS "")
    foreach(SOURCE_FILE ${VENDOR_SOURCES})
        cmake_path(ABSOLUTE_PATH SOURCE_FILE BASE_DIRECTORY ${VENDOR_DIRECTORY} NORMALIZE)
        list(APPEND SOURCE_FILE_PATHS ${SOURCE_FILE})
    endforeach()

    # Build library with its own settings, as position-independent code, so it can go into shared libraries too
    if(NOT VENDOR_CXX_STANDARD)
        set(VENDOR_CXX_STANDARD 20)
    endif()
    set(CMAKE_CXX_STANDARD ${VENDOR_CXX_STANDARD})
    set(CMAKE_POSITION_INDEPENDENT_CODE ON)
    set(CMAKE_COMPILE_WARNING_AS_ERROR OFF)

    # Let variables set before the call configure the library's options, even in projects requiring a CMake older than 3.13
    set(CMAKE_POLICY_DEFAULT_CMP0077 NEW)

    # Add targets of library's own project, building only those which end up linked
    # NOTE: Only the linked targets are made system ones, as making the whole project so would turn its own includes into -isystem ones, which Apple Clang searches after /usr/local/include (where SDKs install older copies of headers the library bundles)
    if(VENDOR_TARGETS)
        add_subdirectory(${VENDOR_DIRECTORY} ${CMAKE_BINARY_DIR}/vendor/${VENDOR_NAME} EXCLUDE_FROM_ALL)
        foreach(VENDOR_TARGET ${VENDOR_TARGETS})
            get_target_property(VENDOR_ALIASED_TARGET ${VENDOR_TARGET} ALIASED_TARGET)
            if(VENDOR_ALIASED_TARGET)
                set(VENDOR_TARGET ${VENDOR_ALIASED_TARGET})
            endif()
            set_target_properties(${VENDOR_TARGET} PROPERTIES SYSTEM ON)
        endforeach()
    endif()

    # Build loose files as a static library, or expose headers through an interface one
    if(SOURCE_FILE_PATHS)
        add_library(${VENDOR_NAME} STATIC ${SOURCE_FILE_PATHS})
        target_include_directories(${VENDOR_NAME} SYSTEM PUBLIC ${INCLUDE_DIRECTORY_PATHS})
        target_compile_definitions(${VENDOR_NAME} PUBLIC ${VENDOR_DEFINITIONS})
        target_link_libraries(${VENDOR_NAME} PUBLIC ${VENDOR_TARGETS} ${VENDOR_LINK_LIBRARIES})
        target_compile_options(${VENDOR_NAME} PRIVATE $<IF:$<CXX_COMPILER_ID:MSVC>,/w,-w>)
        set_target_properties(${VENDOR_NAME} PROPERTIES ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/vendor/${VENDOR_NAME})
        target_link_libraries(${CONSUMER_TARGET} ${CONSUMER_VISIBILITY} ${VENDOR_NAME})
    elseif(VENDOR_TARGETS)
        target_link_libraries(${CONSUMER_TARGET} ${CONSUMER_VISIBILITY} ${VENDOR_TARGETS})
        target_include_directories(${CONSUMER_TARGET} SYSTEM ${CONSUMER_VISIBILITY} ${INCLUDE_DIRECTORY_PATHS})
        target_compile_definitions(${CONSUMER_TARGET} ${CONSUMER_VISIBILITY} ${VENDOR_DEFINITIONS})
    else()
        add_library(${VENDOR_NAME} INTERFACE)
        target_include_directories(${VENDOR_NAME} SYSTEM INTERFACE ${INCLUDE_DIRECTORY_PATHS})
        target_compile_definitions(${VENDOR_NAME} INTERFACE ${VENDOR_DEFINITIONS})
        target_link_libraries(${VENDOR_NAME} INTERFACE ${VENDOR_LINK_LIBRARIES})
        target_link_libraries(${CONSUMER_TARGET} ${CONSUMER_VISIBILITY} ${VENDOR_NAME})
    endif()
endfunction()

# Apply our own compiler settings to one of our targets (vendor libraries never get these)
function(SierraSetTargetOptions TARGET)
    set_target_properties(${TARGET} PROPERTIES
        CXX_STANDARD 23
        CXX_STANDARD_REQUIRED ON
        CXX_EXTENSIONS OFF
        COMPILE_WARNING_AS_ERROR ON
    )

    target_compile_options(${TARGET} PRIVATE
        $<$<COMPILE_LANGUAGE:CXX>:
            # Disable run-time type information
            $<$<CXX_COMPILER_ID:MSVC>:/GR->
            $<$<NOT:$<CXX_COMPILER_ID:MSVC>>:-fno-rtti>

            # Fail when a switch over an enum misses any of its values, so hand-written conversions stay complete
            $<$<CXX_COMPILER_ID:MSVC>:/we4062>
            $<$<NOT:$<CXX_COMPILER_ID:MSVC>>:-Werror=switch>

            # Enable strict warnings, every one of which is an error (except for fields left out of designated initializers, which keep their defaults)
            $<$<CXX_COMPILER_ID:MSVC>:/W4 /permissive->
            $<$<NOT:$<CXX_COMPILER_ID:MSVC>>:-Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wsign-conversion -Wold-style-cast -Wnon-virtual-dtor -Woverloaded-virtual -Wcast-align -Wnull-dereference -Wdouble-promotion -Wformat=2 -Wimplicit-fallthrough -Wmisleading-indentation -Wno-missing-field-initializers>
            $<$<CXX_COMPILER_ID:GNU>:-Wuseless-cast -Wduplicated-cond -Wduplicated-branches -Wlogical-op>

            # Silence MSVC's warnings about inheritance via dominance, and about exported classes holding non-exported members
            $<$<CXX_COMPILER_ID:MSVC>:/wd4250 /wd4251>
        >

        # Objective-C++ classes derive from C++ ones, whose type information C++ files no longer emit, so they must not need it either
        $<$<COMPILE_LANGUAGE:OBJCXX>:-fno-rtti>
    )

    # Check standard library usage (bounds and such) in debug builds, which MSVC already does through its iterator debugging
    target_compile_definitions(${TARGET} PRIVATE
        $<$<AND:$<CONFIG:Debug>,$<NOT:$<CXX_COMPILER_ID:MSVC>>>:_GLIBCXX_ASSERTIONS _LIBCPP_HARDENING_MODE=_LIBCPP_HARDENING_MODE_DEBUG>
    )
endfunction()
