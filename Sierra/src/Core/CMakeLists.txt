target_sources(Sierra PRIVATE
    Application.cpp
    Application.h
    Base.h
    Errors.cpp
    Errors.h
    Handle.hpp
    HandleManager.hpp
    Types.h
    Version.h
)

if (SIERRA_ENABLE_LOGGING)
    target_sources(Sierra PRIVATE
        Logger.cpp
        Logger.h
    )
endif()

# Link glm
SierraAddVendorLibrary(NAME glm DIRECTORY ../../vendor/glm TARGETS glm CONSUMER Sierra PUBLIC)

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
SierraAddVendorLibrary(NAME fmt DIRECTORY ../../vendor/fmt TARGETS fmt CONSUMER Sierra PUBLIC)

# Link spdlog, which reports its own errors instead of throwing
if(SIERRA_ENABLE_LOGGING)
    set(SPDLOG_ENABLE_PCH ON)
    set(SPDLOG_FMT_EXTERNAL ON)
    set(SPDLOG_NO_EXCEPTIONS ON)
    set(CMAKE_POLICY_DEFAULT_CMP0077 NEW)
    SierraAddVendorLibrary(NAME spdlog DIRECTORY ../../vendor/spdlog TARGETS spdlog CONSUMER Sierra PUBLIC)
endif()