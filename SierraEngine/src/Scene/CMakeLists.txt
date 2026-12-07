set(ENTT_DIRECTORY_PATH ../../vendor/entt)
add_subdirectory(${ENTT_DIRECTORY_PATH} ${ENTT_DIRECTORY_PATH})
target_link_libraries(SierraEngine PRIVATE EnTT)
target_include_directories(SierraEngine PUBLIC ${ENTT_DIRECTORY_PATH}/single_include/)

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