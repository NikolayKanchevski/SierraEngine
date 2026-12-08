set(FASTGLTF_COMPILE_AS_CPP20 ON)
set(FASTGLTF_USE_STD_MODULE ON)
# Always use the simdjson/simdutf versions fastgltf pins and downloads, as it accepts outdated system-installed ones that lack APIs it needs
set(CMAKE_DISABLE_FIND_PACKAGE_simdjson ON)
set(CMAKE_DISABLE_FIND_PACKAGE_simdutf ON)
SierraAddVendorLibrary(NAME fastgltf DIRECTORY ../../../../vendor/fastgltf TARGETS fastgltf CONSUMER SierraEngineEditor PRIVATE)

target_sources(SierraEngineEditor PRIVATE
    AutoModelLoader.cpp
    AutoModelLoader.h
    glTFModelLoader.cpp
    glTFModelLoader.h
)