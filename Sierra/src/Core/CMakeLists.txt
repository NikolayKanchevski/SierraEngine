target_sources(Sierra PRIVATE
    Application.cpp
    Application.h
    Base.h
    Errors.cpp
    Errors.h
    Handle.hpp
    HandleManager.hpp
    Types.h
    Version.cpp
    Version.h
)

if (SIERRA_ENABLE_LOGGING)
    target_sources(Sierra PRIVATE
        Logger.cpp
        Logger.h
    )
endif()

# Link glm
set(GLM_DIRECTORY_PATH ../../vendor/glm)
add_subdirectory(${GLM_DIRECTORY_PATH} ${GLM_DIRECTORY_PATH})
target_link_libraries(Sierra PUBLIC glm)
target_include_directories(Sierra PUBLIC ${GLM_DIRECTORY_PATH})

# Configure glm for every target that includes it, so precompiled and regular includes agree
target_compile_definitions(Sierra PUBLIC
    GLM_FORCE_RADIANS
    GLM_FORCE_RIGHT_HANDED
    GLM_ENABLE_EXPERIMENTAL
    GLM_FORCE_SIZE_T_LENGTH
    GLM_FORCE_DEPTH_ZERO_TO_ONE
)

# Link fmt
set(FMT_PEDANTIC ON)
set(FMT_DOC OFF)
set(FMT_INSTALL OFF)
set(FMT_TEST OFF)
set(FMT_OS OFF)
set(FMT_DIRECTORY_PATH ../../vendor/fmt)
add_subdirectory(${FMT_DIRECTORY_PATH} ${FMT_DIRECTORY_PATH})
if(SIERRA_BUILD_SHARED_LIBRARY AND SIERRA_PLATFORM_LINUX)
    set_target_properties(fmt PROPERTIES COMPILE_FLAGS "-fPIC" LINK_FLAGS "-fPIC")
endif()
target_link_libraries(Sierra PUBLIC fmt)
target_include_directories(Sierra PUBLIC ${FMT_DIRECTORY_PATH}/include)

# Link spdlog
if(SIERRA_ENABLE_LOGGING)
    set(SPDLOG_DIRECTORY_PATH ../../vendor/spdlog)
    set(SPDLOG_ENABLE_PCH ON)
    set(SPDLOG_FMT_EXTERNAL ON)
    set(CMAKE_POLICY_DEFAULT_CMP0077 NEW)
    add_subdirectory(${SPDLOG_DIRECTORY_PATH} ${SPDLOG_DIRECTORY_PATH})
    if(SIERRA_BUILD_SHARED_LIBRARY AND SIERRA_PLATFORM_LINUX)
        set_target_properties(spdlog PROPERTIES COMPILE_FLAGS "-fPIC" LINK_FLAGS "-fPIC")
    endif()
    target_link_libraries(Sierra PUBLIC spdlog)
    target_include_directories(Sierra PRIVATE ${SPDLOG_DIRECTORY_PATH}/include)
endif()