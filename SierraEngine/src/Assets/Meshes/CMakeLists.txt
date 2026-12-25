set(MESHOPT_INSTALL OFF)
SierraAddVendorLibrary(NAME meshoptimizer DIRECTORY ../../../vendor/meshoptimizer TARGETS meshoptimizer CONSUMER SierraEngine PRIVATE)

target_sources(SierraEngine PRIVATE
    MeshImporter.cpp
    MeshImporter.h
    MeshOptimizer.h
    MeshSerializer.cpp
    MeshSerializer.h
    TangentGenerator.cpp
    TangentGenerator.h
)
