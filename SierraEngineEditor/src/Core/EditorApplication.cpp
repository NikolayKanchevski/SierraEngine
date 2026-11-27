//
// Created by Nikolay Kanchevski on 13.05.24.
//

#include "EditorApplication.h"

#include "../Assets/Shaders/Compilers/SlangShaderCompiler.h"
#include "../Assets/Shaders/Importers/AutoShaderImporter.h"
#include "../Assets/Shaders/Serializers/YAMLShaderSerializer.h"
#include "../Rendering/Renderers/DeferredRenderer.h"
#include "../Rendering/Renderers/TriangleRenderer.h"

namespace SierraEngine
{

    namespace
    {
        constexpr std::string_view APPLICATION_NAME = "Sierra Editor";
        const Sierra::Version APPLICATION_VERSION = Sierra::Version({ 1, 0, 0 });

        constexpr uint32 VIEWPORT_COUNT = 4;
        constexpr std::array<RenderDebugView, VIEWPORT_COUNT> VIEWPORT_DEBUG_VIEWS = { RenderDebugView::None, RenderDebugView::Normal, RenderDebugView::Position, RenderDebugView::Depth };

        constexpr float32 LIGHT_RIG_ROTATION_SPEED = 45.0f; // Degrees per second

        struct GraphicsShaders
        {
            const Sierra::Shader& vertexShader;
            const Sierra::Shader& fragmentShader;
        };

        [[nodiscard]] GraphicsShaders LoadRendererShaders(EditorAssetManager& assetManager, const SlangShaderCompiler& compiler, const Sierra::FileManager& fileManager, const Sierra::RenderingBackendType backendType, const std::string_view name)
        {
            const Sierra::Path sourceFilePath = Sierra::Path(SR_EDITOR_RENDERER_SHADER_DIRECTORY_PATH) / Sierra::Path(SR_FORMAT("{0}.slang", name));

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
            APP_THROW_IF(vertexShader == nullptr || fragmentShader == nullptr, Sierra::InvalidOperationError(SR_FORMAT("Cannot load renderer shader [{0}], as it must have both a vertex and a fragment entry point", name)));

            return { .vertexShader = *vertexShader, .fragmentShader = *fragmentShader };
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

        bool b = assetManager.ImportShader(project.GetAssetDirectoryPath() / "Shaders" / "TriangleRenderer.shader");

        const std::unique_ptr<Sierra::CommandBuffer> commandBuffer = queue->CreateCommandBuffer({ .name = "Staging Command Buffer" });
        commandBuffer->Begin();

        const DrawFrame drawFrame = renderingContext.Bind(*commandBuffer);
        surface.emplace(drawFrame, EditorSurfaceCreateInfo { .windowManager = GetWindowManager() });

        const ApplicationFrame applicationFrame = Bind();
        editor.emplace(applicationFrame, EditorCreateInfo { .window = surface->GetWindow(), .device = renderingContext.GetDevice() });

        assetManager.Update(drawFrame);

        const auto UploadMesh = [&](const Mesh& mesh) -> MeshView { return editor->GetScene().GetArenaAllocator().CreateMesh(drawFrame, mesh.vertices, mesh.indices); };
        const MeshView planeMesh = UploadMesh(CreatePlaneMesh({ .width = 20.0f, .length = 20.0f }));
        const MeshView cubeMesh = UploadMesh(CreateCubeMesh());
        const MeshView sphereMesh = UploadMesh(CreateSphereMesh());
        const MeshView cylinderMesh = UploadMesh(CreateCylinderMesh());
        const MeshView torusMesh = UploadMesh(CreateTorusMesh());

        commandBuffer->End();
        queue->SubmitCommandBuffer(*commandBuffer);

        renderer = std::make_shared<TriangleRenderer>(TriangleRendererCreateInfo {
            .device = renderingContext.GetDevice(),
            .vertexShader = *assetManager.GetShader(ShaderID(15556101563151508450UL), Sierra::ShaderType::Vertex),
            .fragmentShader = *assetManager.GetShader(ShaderID(15556101563151508450UL), Sierra::ShaderType::Fragment)
        });

        const SlangShaderCompiler shaderCompiler = { };
        const Sierra::RenderingBackendType backendType = renderingContext.GetDevice().GetBackendType();
        const GraphicsShaders geometryShaders = LoadRendererShaders(assetManager, shaderCompiler, GetFileManager(), backendType, "DeferredGeometry");
        const GraphicsShaders assemblyShaders = LoadRendererShaders(assetManager, shaderCompiler, GetFileManager(), backendType, "DeferredAssembly");

        const std::shared_ptr<Renderer> deferredRenderer = std::make_shared<DeferredRenderer>(DeferredRendererCreateInfo {
            .device = renderingContext.GetDevice(),
            .geometryVertexShader = geometryShaders.vertexShader,
            .geometryFragmentShader = geometryShaders.fragmentShader,
            .assemblyVertexShader = assemblyShaders.vertexShader,
            .assemblyFragmentShader = assemblyShaders.fragmentShader
        });

        for (size i = 0; i < VIEWPORT_COUNT; i++)
        {
            ViewportID viewportID;
            Viewport& viewport = editor->CreateViewport(viewportID, { .renderer = i != (VIEWPORT_COUNT - 1) ? deferredRenderer : renderer });
            viewport.SetDebugView(VIEWPORT_DEBUG_VIEWS[i]);

            viewport.GetTransform().SetPosition({ 0.0f, 3.5f, -3.5f });
            viewport.GetTransform().SetRotation({ 0.0f, -20.0f * 1.5f, 0.0f });
        }

        Scene& scene = editor->GetScene();
        const EntityID Entity1 = scene.CreateEntity("Entity1");
        const EntityID Entity2 = scene.CreateEntity("Entity2");

        const EntityID Entity3 = scene.CreateEntity("Entity3");
            const EntityID Entity31 = scene.CreateEntity("Entity31"); scene.SetEntityParent(Entity31, Entity3);
                const EntityID Entity311 = scene.CreateEntity("Entity311"); scene.SetEntityParent(Entity311, Entity31);
                const EntityID Entity312 = scene.CreateEntity("Entity312"); scene.SetEntityParent(Entity312, Entity31);
            const EntityID Entity32 = scene.CreateEntity("Entity32"); scene.SetEntityParent(Entity32, Entity3);
            const EntityID Entity33 = scene.CreateEntity("Entity33"); scene.SetEntityParent(Entity33, Entity3);
                const EntityID Entity331 = scene.CreateEntity("Entity331"); scene.SetEntityParent(Entity331, Entity33);

        const EntityID Entity4 = scene.CreateEntity("Entity4");
        const EntityID Entity5 = scene.CreateEntity("Entity5");
        const EntityID Entity6 = scene.CreateEntity("Entity6");

        const auto CreateMeshEntity = [&scene](const std::string_view tag, const MeshView& mesh, const Vector3 position, const ColorRGB albedoColor) -> EntityID
        {
            const EntityID entityID = scene.CreateEntity(tag);
            scene.GetEntityComponent<Transform>(entityID)->SetPosition(position);
            scene.AddEntityComponent<MeshRenderer>(entityID, mesh).SetAlbedoColor(albedoColor);
            return entityID;
        };

        const EntityID ground = CreateMeshEntity("Ground", planeMesh, { 0.0f, 0.0f, 2.0f }, { 0.55f, 0.55f, 0.55f });
        scene.GetEntityComponent<MeshRenderer>(ground)->SetSpecularStrength(0.1f);

        CreateMeshEntity("Cube", cubeMesh, { -3.0f, 0.5f, 2.0f }, { 0.80f, 0.20f, 0.15f });
        CreateMeshEntity("Cylinder", cylinderMesh, { 1.0f, 0.5f, 2.0f }, { 0.20f, 0.65f, 0.30f });

        const EntityID sphere = CreateMeshEntity("Sphere", sphereMesh, { -1.0f, 0.5f, 2.0f }, { 0.90f, 0.90f, 0.90f });
        scene.GetEntityComponent<MeshRenderer>(sphere)->SetShininess(128.0f);

        const EntityID moon = CreateMeshEntity("Moon", sphereMesh, { 0.0f, 1.0f, 0.0f }, { 0.25f, 0.40f, 0.85f });
        scene.GetEntityComponent<Transform>(moon)->SetScale(Vector3(0.4f));
        scene.SetEntityParent(moon, sphere);

        const EntityID torus = CreateMeshEntity("Torus", torusMesh, { 3.0f, 0.7f, 2.0f }, { 0.95f, 0.70f, 0.25f });
        scene.GetEntityComponent<Transform>(torus)->SetRotation({ 0.0f, 90.0f, 0.0f });

        const EntityID sun = scene.CreateEntity("Sun");
        scene.GetEntityComponent<Transform>(sun)->SetRotation({ 30.0f, -50.0f, 0.0f });
        DirectionalLight& sunLight = scene.AddEntityComponent<DirectionalLight>(sun);
        sunLight.SetColor({ 1.0f, 0.95f, 0.85f });
        sunLight.SetIntensity(1.0f);

        lightRig = scene.CreateEntity("Light Rig");
        scene.GetEntityComponent<Transform>(lightRig)->SetPosition({ 0.0f, 2.2f, 2.0f });

        constexpr std::array<ColorRGB, 3> POINT_LIGHT_COLORS = { ColorRGB(1.0f, 0.35f, 0.25f), ColorRGB(0.30f, 1.0f, 0.40f), ColorRGB(0.35f, 0.45f, 1.0f) };
        for (size i = 0; i < POINT_LIGHT_COLORS.size(); i++)
        {
            const float32 angle = glm::two_pi<float32>() * static_cast<float32>(i) / static_cast<float32>(POINT_LIGHT_COLORS.size());
            const EntityID pointLightEntity = scene.CreateEntity(SR_FORMAT("Point Light [{0}]", i));
            scene.GetEntityComponent<Transform>(pointLightEntity)->SetPosition({ 2.5f * glm::cos(angle), 0.0f, 2.5f * glm::sin(angle) });
            scene.SetEntityParent(pointLightEntity, lightRig);

            PointLight& pointLight = scene.AddEntityComponent<PointLight>(pointLightEntity);
            pointLight.SetColor(POINT_LIGHT_COLORS[i]);
            pointLight.SetIntensity(8.0f);
            pointLight.SetRadius(6.0f);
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

        Scene& scene = editor->GetScene();
        if (Transform* lightRigTransform = scene.GetEntityComponent<Transform>(lightRig); lightRigTransform != nullptr)
        {
            lightRigTransform->SetRotationX(lightRigTransform->GetRotationX() + LIGHT_RIG_ROTATION_SPEED * applicationFrame.timeStep);
        }
        scene.Update();

        editor->GetScene().GetArenaAllocator().Bind(drawFrame);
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
