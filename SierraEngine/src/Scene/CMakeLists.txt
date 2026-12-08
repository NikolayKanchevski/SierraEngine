SierraAddVendorLibrary(NAME EnTT DIRECTORY ../../vendor/entt TARGETS EnTT INCLUDE_DIRECTORIES single_include CONSUMER SierraEngine PUBLIC)

# Configure EnTT for every target that includes it, so precompiled and regular includes agree
target_compile_definitions(SierraEngine PUBLIC "ENTT_ID_TYPE=std::uint32_t")

target_sources(SierraEngine PRIVATE
    Component.cpp
    Component.h
    Components.h
    EntityID.h
    Scene.cpp
    Scene.h
)

add_subdirectory(Components)