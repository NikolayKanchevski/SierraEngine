//
// Created by Nikolay Kanchevski on 13.05.24.
//

#pragma once

#include "../../src/srepch.h"
#include <Sierra/Sierra.h>

#include "../../src/Core/FrameLimiter.h"
#include "../../src/Core/ThreadPool.h"

#include "../../src/Rendering/CommandFrame.h"
#include "../../src/Rendering/Renderer.h"
#include "../../src/Rendering/RenderingContext.h"
#include "../../src/Rendering/Graph/RenderTask.h"

#include "../../src/Rendering/Primitives/Mesh.h"
#include "../../src/Rendering/Primitives/MeshView.h"
#include "../../src/Rendering/Primitives/Vertex.h"

#include "../../src/Rendering/Objects/ArenaAllocator.h"
#include "../../src/Rendering/Objects/ArenaBuffer.h"
#include "../../src/Rendering/Objects/RenderScene.h"

#include "../../src/Rendering/Graph/RenderGraph.h"
#include "../../src/Rendering/Graph/RenderGraphExecutionBlackboard.h"
#include "../../src/Rendering/Graph/RenderGraphResourceBlackboard.h"
#include "../../src/Rendering/Graph/RenderGraphLayout.h"
#include "../../src/Rendering/Graph/RenderGraphRenderer.h"
#include "../../src/Rendering/Graph/RenderGraphResources.h"
#include "../../src/Rendering/Graph/RenderGraphTarget.h"
#include "../../src/Rendering/Graph/RenderGraphResources.h"

#include "../../src/Assets/Asset.h"
#include "../../src/Assets/AssetHeader.h"
#include "../../src/Assets/AssetID.h"
#include "../../src/Assets/AssetImporter.h"
#include "../../src/Assets/AssetManager.h"
#include "../../src/Assets/AssetMetadata.h"
#include "../../src/Assets/AssetSerializer.h"
#include "../../src/Assets/TextureAsset.h"

#include "../../src/Assets/Materials/MaterialImporter.h"
#include "../../src/Assets/Materials/MaterialSerializer.h"

#include "../../src/Assets/Models/MeshOptimizer.h"
#include "../../src/Assets/Models/ModelImporter.h"
#include "../../src/Assets/Models/ModelLoader.h"
#include "../../src/Assets/Models/ModelSerializer.h"

#include "../../src/Assets/Scenes/SceneImporter.h"
#include "../../src/Assets/Scenes/SceneSerializer.h"

#include "../../src/Assets/Shaders/ShaderCompiler.h"
#include "../../src/Assets/Shaders/ShaderImporter.h"
#include "../../src/Assets/Shaders/ShaderSerializer.h"

#include "../../src/Assets/Textures/ImageAccessor.h"
#include "../../src/Assets/Textures/ImageCompressor.h"
#include "../../src/Assets/Textures/ImageConverter.h"
#include "../../src/Assets/Textures/ImageLoader.h"
#include "../../src/Assets/Textures/ImageTranscoder.h"
#include "../../src/Assets/Textures/TextureImporter.h"
#include "../../src/Assets/Textures/TextureSerializer.h"

#include "../../src/Assets/Textures/Compressors/BasisUniversalCompressor.h"

#include "../../src/Assets/Textures/Transcoders/BasisUniversalTranscoder.h"

#include "../../src/Scene/Component.h"
#include "../../src/Scene/Components.h"
#include "../../src/Scene/EntityID.h"
#include "../../src/Scene/Scene.h"

#include "../../src/Scene/Components/Camera.h"
#include "../../src/Scene/Components/DirectionalLight.h"
#include "../../src/Scene/Components/MeshRenderer.h"
#include "../../src/Scene/Components/PointLight.h"
#include "../../src/Scene/Components/ShapeRenderer.h"
#include "../../src/Scene/Components/Relationship.h"
#include "../../src/Scene/Components/Tag.h"
#include "../../src/Scene/Components/Transform.h"
#include "../../src/Scene/Components/WorldTransform.h"
