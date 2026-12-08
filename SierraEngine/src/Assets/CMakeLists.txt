target_sources(SierraEngine PRIVATE
    Asset.h
    AssetHeader.h
    AssetID.h
    AssetImporter.cpp
    AssetImporter.h
    AssetManager.h
    AssetMetadata.h
    AssetSerializer.cpp
    AssetSerializer.h
    MaterialAsset.cpp
    MaterialAsset.h
    MeshAsset.cpp
    MeshAsset.h
    ModelAsset.cpp
    ModelAsset.h
    ShaderAsset.cpp
    ShaderAsset.h
    TextureAsset.cpp
    TextureAsset.h
)

add_subdirectory(Materials)
add_subdirectory(Meshes)
add_subdirectory(Models)
add_subdirectory(Scenes)
add_subdirectory(Shaders)
add_subdirectory(Textures)
