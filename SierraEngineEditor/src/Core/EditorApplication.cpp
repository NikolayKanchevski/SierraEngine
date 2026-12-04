//
// Created by Nikolay Kanchevski on 13.05.24.
//

#include "EditorApplication.h"

#include "../Assets/Models/Loaders/glTFModelLoader.h"
#include "../Assets/Shaders/Compilers/SlangShaderCompiler.h"
#include "../Assets/Shaders/Importers/AutoShaderImporter.h"
#include "../Assets/Shaders/Serializers/YAMLShaderSerializer.h"
#include "../Rendering/Renderers/SceneRenderer.h"
#include "../Rendering/Renderers/TriangleRenderer.h"
#include "../Rendering/Primitives/PrimitiveGenerator.h"

namespace SierraEngine
{

    namespace
    {
        constexpr std::string_view APPLICATION_NAME = "Sierra Editor";
        const Sierra::Version APPLICATION_VERSION = Sierra::Version({ 1, 0, 0 });

        constexpr uint32 VIEWPORT_COUNT = 4;
        constexpr float32 LIGHT_RIG_ROTATION_SPEED = 45.0f; // Degrees per second

        // Shaders may have just one of the entry points, as stages shared between passes (such as the fullscreen triangle) live in shaders of their own
        struct GraphicsShaders
        {
            const Sierra::Shader* vertexShader = nullptr;
            const Sierra::Shader* fragmentShader = nullptr;
        };

        [[nodiscard]] GraphicsShaders LoadRendererShaders(EditorAssetManager& assetManager, const SlangShaderCompiler& compiler, const Sierra::FileManager& fileManager, const Sierra::RenderingBackendType backendType, const std::string_view name)
        {
            const Sierra::Path sourceFilePath = Sierra::Path(SRE_EDITOR_SHADERS_DIRECTORY_PATH) / Sierra::Path(SR_FORMAT("{0}.slang", name));

            std::unique_ptr<Sierra::FileStream> sourceFileStream = nullptr;
            APP_THROW_IF(fileManager.OpenFileStream({ .filePath = sourceFilePath, .access = Sierra::StreamAccess::ReadOnly }, sourceFileStream) != Sierra::PathResult::Success, Sierra::InvalidOperationError(SR_FORMAT("Cannot load renderer shader [{0}], as its source [{1}] could not be opened", name, sourceFilePath.GetString())));

            const std::optional<CompiledShader> compiledShader = compiler.Compile({ .fileStream = *sourceFileStream, .fileManager = fileManager });
            APP_THROW_IF(!compiledShader.has_value(), Sierra::InvalidOperationError(SR_FORMAT("Cannot load renderer shader [{0}], as it could not be compiled", name)));

            ShaderID ID = { };
            const std::optional<SerializedShader> serializedShader = YAMLShaderSerializer().Serialize({ .metadata = { .name = std::string(name) }, .entryPoints = compiledShader->entryPoints, .buffer = compiledShader->buffer }, ID);
            APP_THROW_IF(!serializedShader.has_value(), Sierra::InvalidOperationError(SR_FORMAT("Cannot load renderer shader [{0}], as it could not be serialized", name)));

            std::optional<ImportedShader> importedShader = AutoShaderImporter::Import({ .serializedShader = *serializedShader, .backendType = backendType });
            APP_THROW_IF(!importedShader.has_value() || !assetManager.ImportShader(std::move(*importedShader)), Sierra::InvalidOperationError(SR_FORMAT("Cannot load renderer shader [{0}], as it could not be imported", name)));

            const Sierra::Shader* vertexShader = assetManager.GetShader(ID, Sierra::ShaderType::Vertex);
            const Sierra::Shader* fragmentShader = assetManager.GetShader(ID, Sierra::ShaderType::Fragment);
            APP_THROW_IF(vertexShader == nullptr && fragmentShader == nullptr, Sierra::InvalidOperationError(SR_FORMAT("Cannot load renderer shader [{0}], as it has neither a vertex, nor a fragment entry point", name)));

            return { .vertexShader = vertexShader, .fragmentShader = fragmentShader };
        }
    }

    /* --- CONSTRUCTORS --- */

    EditorApplication::EditorApplication(const EditorApplicationCreateInfo& createInfo)
        : Application({ .name = APPLICATION_NAME, .version = APPLICATION_VERSION, .settings = createInfo.settings }),
            frameLimiter({ .maxFrameRate = 60 * SR_PLATFORM_MOBILE }),
            project({ .directoryPath = createInfo.projectDirectoryPath }),
            renderingContext({ .renderingInstance = GetRenderingInstance() }),
            queue(renderingContext.GetDevice().CreateQueue({ .name = "General Queue" })),
            assetManager({ .device = renderingContext.GetDevice(), .fileManager = GetFileManager() })
    {
        SR_PROFILE_SCOPE();

        bool b2 = assetManager.ImportScene(project.GetAssetDirectoryPath() / "Scenes" / "Demo.scene");

        const std::unique_ptr<Sierra::CommandBuffer> commandBuffer = queue->CreateCommandBuffer({ .name = "Staging Command Buffer" });
        commandBuffer->Begin();

        const DrawFrame drawFrame = renderingContext.Bind(*commandBuffer);
        surface.emplace(drawFrame, EditorSurfaceCreateInfo { .windowManager = GetWindowManager() });

        const ApplicationFrame applicationFrame = Bind();
        editor.emplace(applicationFrame, EditorCreateInfo {
            .window = surface->GetWindow(),
            .device = renderingContext.GetDevice(),
            .concurrentFrameCount = surface->GetConcurrentFrameCount(),
            .scene = assetManager.GetScene(SceneID(6164906554641263864))
        });

        assetManager.Update(drawFrame);

        const auto UploadMesh = [&](const Mesh& mesh) -> MeshView { return editor->GetSceneResources().GetArenaAllocator().CreateMesh(drawFrame, mesh.vertices, mesh.indices); };
        const MeshView planeMesh = UploadMesh(PrimitiveGenerator::GeneratePlane({ .width = 20.0f, .length = 20.0f }));
        const MeshView cubeMesh = UploadMesh(PrimitiveGenerator::GenerateCube());
        const MeshView sphereMesh = UploadMesh(PrimitiveGenerator::GenerateSphere());
        const MeshView cylinderMesh = UploadMesh(PrimitiveGenerator::GenerateCylinder());
        const MeshView torusMesh = UploadMesh(PrimitiveGenerator::GenerateTorus());

        commandBuffer->End();
        queue->SubmitCommandBuffer(*commandBuffer);

        const SlangShaderCompiler shaderCompiler = { };
        const Sierra::RenderingBackendType backendType = renderingContext.GetDevice().GetBackendType();
        const GraphicsShaders fullscreenTriangleShaders = LoadRendererShaders(assetManager, shaderCompiler, GetFileManager(), backendType, "FullscreenTriangle");
        const GraphicsShaders earlyDepthShader = LoadRendererShaders(assetManager, shaderCompiler, GetFileManager(), backendType, "EarlyDepth");
        const GraphicsShaders geometryShaders = LoadRendererShaders(assetManager, shaderCompiler, GetFileManager(), backendType, "Geometry");
        const GraphicsShaders lightingShaders = LoadRendererShaders(assetManager, shaderCompiler, GetFileManager(), backendType, "Lighting");
        const GraphicsShaders toneMapShaders = LoadRendererShaders(assetManager, shaderCompiler, GetFileManager(), backendType, "ToneMap");
        const GraphicsShaders fxaaShaders = LoadRendererShaders(assetManager, shaderCompiler, GetFileManager(), backendType, "FXAA");

        const std::shared_ptr<SceneRenderer> sceneRenderer = std::make_shared<SceneRenderer>(SceneRendererCreateInfo {
            .device = renderingContext.GetDevice(),
            .fullscreenTriangleVertexShader = *fullscreenTriangleShaders.vertexShader,
            .earlyDepthVertexShader = *earlyDepthShader.vertexShader,
            .geometryVertexShader = *geometryShaders.vertexShader,
            .geometryFragmentShader = *geometryShaders.fragmentShader,
            .lightingFragmentShader = *lightingShaders.fragmentShader,
            .toneMapFragmentShader = *toneMapShaders.fragmentShader,
            .fxaaFragmentShader = *fxaaShaders.fragmentShader
        });

        for (size i = 0; i < VIEWPORT_COUNT; i++)
        {
            ViewportID viewportID;
            Viewport& viewport = editor->CreateViewport(viewportID, { .renderer = sceneRenderer });
            viewport.GetEditorCamera().eye.SetPosition({ 0.0f, 3.5f, -3.5f });
            viewport.GetEditorCamera().eye.SetRotation({ 0.0f, -20.0f * 1.5f, 0.0f });
        }

        commandBuffers.resize(surface->GetConcurrentFrameCount());
        for (size i = 0; i < commandBuffers.size(); i++)
        {
            commandBuffers[i] = queue->CreateCommandBuffer({ .name = SR_FORMAT("General Command Buffer [{0}]", i) });
        }

        queue->WaitForCommandBuffer(*commandBuffer);
    }

    /* --- POLLING METHODS --- */

    bool EditorApplication::Update()
    {
        Application::Update();
        frameLimiter.BeginFrame();

        Sierra::CommandBuffer& commandBuffer = *commandBuffers[surface->GetCurrentFrameIndex()];
        queue->WaitForCommandBuffer(commandBuffer);

        if (surface->Update()) return true;
        commandBuffer.Begin();

        const ApplicationFrame applicationFrame = Bind();
        const DrawFrame drawFrame = renderingContext.Bind(commandBuffer);

        assetManager.Update(drawFrame);

        Scene& scene = *editor->GetScene();
        if (Transform* lightRigTransform = scene.GetEntityComponent<Transform>(lightRig); lightRigTransform != nullptr)
        {
            lightRigTransform->SetRotationX(lightRigTransform->GetRotationX() + LIGHT_RIG_ROTATION_SPEED * applicationFrame.timeStep);
        }
        scene.Update();
        editor->GetSceneResources().Update(scene);

        editor->GetSceneResources().GetArenaAllocator().Bind(drawFrame);
        surface->Render(applicationFrame, drawFrame, *editor);

        commandBuffer.End();
        queue->SubmitCommandBuffer(commandBuffer);

        surface->Present(drawFrame);
        frameLimiter.EndFrame();

        return false;
    }

    /* --- DESTRUCTOR --- */

    EditorApplication::~EditorApplication() noexcept
    {
        for (const std::unique_ptr<Sierra::CommandBuffer>& commandBuffer : commandBuffers)
        {
            queue->WaitForCommandBuffer(*commandBuffer);
        }
    }

    /* --- PRIVATE METHODS --- */

    ApplicationFrame EditorApplication::Bind()
    {
        const Sierra::TimePoint bindTime = Sierra::TimePoint::Now();
        const Sierra::TimeStep timeStep = bindTime - lastBindTime;

        lastBindTime = bindTime;
        return
        {
            .timeStep = timeStep,
            .project = project,
            .platformContext = GetPlatformContext(),
            .inputManager = surface->GetWindow().GetInputManager(),
            .cursorManager = surface->GetWindow().GetCursorManager(),
            .touchManager = surface->GetWindow().GetTouchManager()
        };
    }

}
