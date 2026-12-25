# Added by SierraEngine, which generates tangents with it too
target_link_libraries(SierraEngineEditor PRIVATE meshoptimizer)

target_sources(SierraEngineEditor PRIVATE
    ZeuxMeshOptimizer.cpp
    ZeuxMeshOptimizer.h
)