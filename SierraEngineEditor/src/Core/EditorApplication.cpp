//
// Created by Nikolay Kanchevski on 13.05.24.
//

#include "EditorApplication.h"

#include <Sierra/src/Memory/ReadStream.h>
#include <SierraEngine/src/Scene/Components/Transform.h>

#include "../Assets/Shaders/Compilers/SlangShaderCompiler.h"
#include "../Assets/Shaders/Importers/AutoShaderImporter.h"
#include "../Assets/Shaders/Serializers/YAMLShaderSerializer.h"
#include "../Rendering/Renderers/SceneRenderer.h"

namespace SierraEngine
{

    namespace
    {
        constexpr std::string_view APPLICATION_NAME = "Sierra Editor";
        constexpr Sierra::Version APPLICATION_VERSION = Sierra::Version({ 1, 0, 0 });

        constexpr u32 VIEWPORT_COUNT = 4;
        constexpr f32 LIGHT_RIG_ROTATION_SPEED = 45.0f; // Degrees per second

        // Shaders may have just one of the entry points, as stages shared between passes (such as the fullscreen triangle) live in shaders of their own
        struct RendererShaders
        {
            const Sierra::Shader* vertexShader = nullptr;
            const Sierra::Shader* fragmentShader = nullptr;
            const Sierra::Shader* computeShader = nullptr;
        };

        [[nodiscard]] RendererShaders LoadRendererShaders(EditorAssetManager& assetManager, const SlangShaderCompiler& compiler, const Sierra::FileManager& fileManager, const Sierra::RenderingBackendType backendType, const std::string_view name)
        {
            const auto sourceFilePath = Sierra::Path(SRE_EDITOR_SHADERS_DIRECTORY_PATH) / Sierra::Path(SR_FORMAT("{0}.slang", name));

            std::unique_ptr<Sierra::FileStream> sourceFileStream = nullptr;
            APP_THROW_IF(fileManager.OpenFileStream({ .filePath = sourceFilePath, .access = Sierra::StreamAccess::ReadOnly }, sourceFileStream) != Sierra::FileResult::Success, Sierra::InvalidOperationError(SR_FORMAT("Cannot load renderer shader [{0}], as its source [{1}] could not be opened", name, sourceFilePath.GetString())));

            const std::optional<CompiledShader> compiledShader = compiler.Compile({ .fileStream = *sourceFileStream, .fileManager = fileManager });
            APP_THROW_IF(!compiledShader.has_value(), Sierra::InvalidOperationError(SR_FORMAT("Cannot load renderer shader [{0}], as it could not be compiled", name)));

            ShaderID ID = { };
            const std::optional<SerializedShader> serializedShader = YAMLShaderSerializer().Serialize({ .metadata = { .name = std::string(name) }, .entryPoints = compiledShader->entryPoints, .buffer = compiledShader->buffer }, ID);
            APP_THROW_IF(!serializedShader.has_value(), Sierra::InvalidOperationError(SR_FORMAT("Cannot load renderer shader [{0}], as it could not be serialized", name)));

            Sierra::ReadStream blob(serializedShader->blob);
            const AutoShaderImporter importer(serializedShader->data, blob);

            std::optional<ImportedShader> importedShader = importer.Import({ .backendType = backendType });
            APP_THROW_IF(!importedShader.has_value() || !assetManager.ImportShader(std::move(*importedShader)), Sierra::InvalidOperationError(SR_FORMAT("Cannot load renderer shader [{0}], as it could not be imported", name)));

            const Sierra::Shader* vertexShader = assetManager.GetShader(ID)->GetShader(Sierra::ShaderType::Vertex);
            const Sierra::Shader* fragmentShader = assetManager.GetShader(ID)->GetShader(Sierra::ShaderType::Fragment);
            const Sierra::Shader* computeShader = assetManager.GetShader(ID)->GetShader(Sierra::ShaderType::Compute);
            APP_THROW_IF(vertexShader == nullptr && fragmentShader == nullptr && computeShader == nullptr, Sierra::InvalidOperationError(SR_FORMAT("Cannot load renderer shader [{0}], as it has no vertex, fragment, nor compute entry point", name)));

            return { .vertexShader = vertexShader, .fragmentShader = fragmentShader, .computeShader = computeShader };
        }
    }

    /* --- CONSTRUCTORS --- */

    EditorApplication::EditorApplication(const EditorApplicationCreateInfo& createInfo)
        : Application({ .name = APPLICATION_NAME, .version = APPLICATION_VERSION, .settings = createInfo.settings }),
            frameLimiter({ .maxFrameRate = 60 * SR_PLATFORM_MOBILE }),
            project({ .directoryPath = createInfo.projectDirectoryPath }),
            renderingContext({ .renderingInstance = GetRenderingInstance() }),
            assetManager({ .device = renderingContext.GetDevice(), .fileManager = GetFileManager(), .project = project  })
    {
        SR_PROFILE_SCOPE();

        APP_THROW_IF(renderingContext.GetDevice().CreateQueue({ .name = "General Queue" }, queue) != Sierra::DeviceResult::Success, Sierra::InvalidOperationError("Could not create general queue"));

        std::unique_ptr<Sierra::CommandBuffer> commandBuffer;
        APP_THROW_IF(queue->CreateCommandBuffer({ .name = "Staging Command Buffer" }, commandBuffer) != Sierra::DeviceResult::Success, Sierra::InvalidOperationError("Could not create staging command buffer"));
        APP_THROW_IF(commandBuffer->Begin() != Sierra::CommandResult::Success, Sierra::InvalidOperationError("Could not begin staging command buffer"));

        const CommandFrame commandFrame = renderingContext.Bind(*commandBuffer);

        surface.emplace(commandFrame, EditorSurfaceCreateInfo { .windowManager = GetWindowManager() });
        surface->GetWindow().AddEventListener<Sierra::WindowFocusEvent>([this](const Sierra::WindowFocusEvent& event) -> bool
        {
            if (event.IsFocused()) assetManager.ReloadAssetFiles();
            return false;
        });

        const ApplicationFrame applicationFrame = Bind();
        editor.emplace(applicationFrame, EditorCreateInfo {
            .window = surface->GetWindow(),
            .device = renderingContext.GetDevice(),
            .destructionScheduler = renderingContext.GetDestructionScheduler(),
            .assetManager = assetManager,
            .concurrentFrameCount = surface->GetConcurrentFrameCount(),
            .scene = assetManager.GetScene(SceneID(6164906554641263864))
        });

        // Equirectangular skybox, uploaded with first asset manager update
        constexpr auto skyboxTextureID = TextureID(892107968631867483);
        if (!assetManager.ImportTexture(skyboxTextureID)) APP_WARNING("Could not import skybox texture [{0}]", std::to_underlying(skyboxTextureID));

        constexpr auto modelID = ModelID(12096699373651284834U);
        if (assetManager.ImportModel(modelID))
        {
            if (const std::optional<EntityID> entity = editor->GetScene()->SpawnModel(assetManager, modelID); entity.has_value())
            {
                Transform& transform = *editor->GetScene()->GetComponent<Transform>(*entity);
                transform.position = { 0.0f, 0.0f, 6.0f };
                transform.rotation = WrapDegrees({ 210.0f, 270.0f, 0.0f });
            }
        }
        else
        {
            APP_WARNING("Could not import model");
        }

        assetManager.Update(commandFrame);
        if (const TextureAsset* skyboxTexture = assetManager.GetTexture(skyboxTextureID); skyboxTexture != nullptr)
            editor->GetRenderScene().SetSkyboxImage(skyboxTexture->GetImage());

        APP_THROW_IF(commandBuffer->End() != Sierra::CommandResult::Success, Sierra::InvalidOperationError("Could not record staging command buffer"));
        APP_THROW_IF(queue->SubmitCommandBuffer(*commandBuffer) != Sierra::CommandResult::Success, Sierra::InvalidOperationError("Could not submit staging command buffer"));

        const SlangShaderCompiler shaderCompiler = { };
        const Sierra::RenderingBackendType backendType = renderingContext.GetDevice().GetBackendType();
        const RendererShaders fullscreenTriangleShaders = LoadRendererShaders(assetManager, shaderCompiler, GetFileManager(), backendType, "Drawing/Shaders/FullscreenTriangle");
        const RendererShaders frustumCullShaders = LoadRendererShaders(assetManager, shaderCompiler, GetFileManager(), backendType, "Culling/Shaders/FrustumCullTask");
        const RendererShaders earlyDepthShader = LoadRendererShaders(assetManager, shaderCompiler, GetFileManager(), backendType, "Drawing/Shaders/EarlyDepthTask");
        const RendererShaders geometryShaders = LoadRendererShaders(assetManager, shaderCompiler, GetFileManager(), backendType, "Drawing/Shaders/DeferredGeometry");
        const RendererShaders lightingShaders = LoadRendererShaders(assetManager, shaderCompiler, GetFileManager(), backendType, "Drawing/Shaders/DeferredLighting");
        const RendererShaders toneMapShaders = LoadRendererShaders(assetManager, shaderCompiler, GetFileManager(), backendType, "Post-Processing/Shaders/ToneMapTask");
        const RendererShaders fxaaShaders = LoadRendererShaders(assetManager, shaderCompiler, GetFileManager(), backendType, "Anti-Aliasing/Shaders/FXAATask");

        const auto sceneRenderer = std::make_shared<SceneRenderer>(SceneRendererCreateInfo {
            .device = renderingContext.GetDevice(),
            .renderScene = editor->GetRenderScene(),
            .fullscreenTriangleVertexShader = *fullscreenTriangleShaders.vertexShader,
            .frustumCullShader = *frustumCullShaders.computeShader,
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
            viewport.GetEditorCamera().eye.position = { 0.0f, 5.5f, -3.5f };
            viewport.GetEditorCamera().eye.rotation = { 0.0f, -20.0f * 1.5f, 0.0f };
        }

        commandBuffers.resize(surface->GetConcurrentFrameCount());
        for (size i = 0; i < commandBuffers.size(); i++)
        {
            APP_THROW_IF(queue->CreateCommandBuffer({ .name = SR_FORMAT("General Command Buffer [{0}]", i) }, commandBuffers[i]) != Sierra::DeviceResult::Success, Sierra::InvalidOperationError(SR_FORMAT("Could not create general command buffer [{0}]", i)));
        }

        queue->WaitForCommandBuffer(*commandBuffer);
    }

    /* --- POLLING METHODS --- */

    bool EditorApplication::Update()
    {
        Application::Update();
        frameLimiter.BeginFrame();

        Sierra::CommandBuffer& commandBuffer = *commandBuffers[surface->GetCurrentFrameIndex()];
        if (queue->WaitForCommandBuffer(commandBuffer) != Sierra::CommandResult::Success) return true;
        if (surface->Update()) return true;
        if (commandBuffer.Begin() != Sierra::CommandResult::Success) return true;

        const ApplicationFrame applicationFrame = Bind();
        const CommandFrame commandFrame = renderingContext.Bind(commandBuffer);

        assetManager.Update(commandFrame);

        // Without a scene, editor is still drawn, but leaves its viewports empty
        if (Scene* const scene = editor->GetScene(); scene != nullptr)
        {
            if (Transform* lightRigTransform = scene->GetComponent<Transform>(lightRig); lightRigTransform != nullptr)
            {
                lightRigTransform->rotation.x += LIGHT_RIG_ROTATION_SPEED * applicationFrame.timeStep;
                lightRigTransform->rotation = WrapDegrees(lightRigTransform->rotation);
            }

            scene->Update();
        }

        surface->BeginFrame(applicationFrame, commandFrame);
        editor->Draw(applicationFrame, commandFrame);
        editor->Render(commandFrame);
        surface->Render(commandFrame);

        if (commandBuffer.End() != Sierra::CommandResult::Success) return true;
        if (queue->SubmitCommandBuffer(commandBuffer) != Sierra::CommandResult::Success) return true;
        if (surface->Present(commandFrame)) return true;

        frameLimiter.EndFrame();

        return false;
    }

    /* --- DESTRUCTOR --- */

    EditorApplication::~EditorApplication()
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
            .assetManager = assetManager,
            .platformContext = GetPlatformContext(),
            .inputManager = surface->GetWindow().GetInputManager(),
            .cursorManager = surface->GetWindow().GetCursorManager(),
            .touchManager = surface->GetWindow().GetTouchManager()
        };
    }

}
