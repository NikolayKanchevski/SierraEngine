# === PROJECT SETTINGS === #
cmake_minimum_required(VERSION 3.25)
project(SierraEngineEditor)

# === CONFIGURE SIERRA ENGINE === #
set(SIERRA_ENGINE_ENABLE_LOGGING ON)
set(SIERRA_ENGINE_BUILD_SHARED_LIBRARY ON)

# === INCLUDE SIERRA ENGINE === #
include(../SierraEngine/SierraEngine.cmake)

# === BUILD APPLICATION === #
SierraEngineBuildApplication(src/EntryPoint.cpp)

# === LINK SOURCE FILES === #
add_subdirectory(src)

# === SET FLAGS === #
SierraSetTargetOptions(SierraEngineEditor)
