set(MESHOPT_INSTALL OFF)
SierraAddVendorLibrary(NAME meshoptimizer DIRECTORY ../../../../../SierraEngine/vendor/meshoptimizer TARGETS meshoptimizer CONSUMER SierraEngineEditor PRIVATE)

target_sources(SierraEngineEditor PRIVATE
    ZeuxMeshOptimizer.cpp
    ZeuxMeshOptimizer.h
)