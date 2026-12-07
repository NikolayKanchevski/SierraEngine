target_sources(SierraEngineEditor PRIVATE
    EditorAssetManager.cpp
    EditorAssetManager.h
)

add_subdirectory(Formats)
add_subdirectory(Importers)
add_subdirectory(Materials)
add_subdirectory(Meshes)
add_subdirectory(Models)
add_subdirectory(Scenes)
add_subdirectory(Serializers)
add_subdirectory(Shaders)
add_subdirectory(Textures)