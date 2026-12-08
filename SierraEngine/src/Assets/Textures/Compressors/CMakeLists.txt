set(BASISU_STATIC ON)
set(BASISU_ZSTD OFF)
set(BASISU_OPENCL OFF)
set(BASISU_EXAMPLES OFF)
SierraAddVendorLibrary(NAME basis_universal DIRECTORY ../../../../vendor/basis_universal TARGETS basisu_encoder INCLUDE_DIRECTORIES . CONSUMER SierraEngine PRIVATE)

target_sources(SierraEngine PRIVATE
    BasisUniversalCompressor.cpp
    BasisUniversalCompressor.h
)