//
// Created by Nikolay Kanchevski on 28.10.24.
//

#include "PropertiesPanel.h"

#include <SierraEngine/src/Scene/Components/Transform.h>
#include <SierraEngine/src/Scene/Components.h>

#include "../Widgets/ImGuiWidgets.h"

namespace SierraEngine
{

    namespace
    {
        template<ComponentType Component>
        struct ComponentDrawInfo
        {
            bool removable = true;
            void(*DrawProperties)(Component&, const PropertiesPanelDrawInfo&) = nullptr;
        };

        void DrawCamera(Camera& camera, const PropertiesPanelDrawInfo&)
        {
            ImGuiWidgets::BeginProperty("Projection Type");
            {
                constexpr std::array PROJECTION_TYPE_OPTIONS
                {
                    ImGuiDropdownOption { .text = "Perspective" },
                    ImGuiDropdownOption { .text = "Orthographic" }
                };

                if (u32 modifiedProjectionType = static_cast<u32>(camera.projectionType); ImGuiWidgets::Dropdown("##ProjectionTypeDropdown", modifiedProjectionType, { .options = PROJECTION_TYPE_OPTIONS }))
                {
                    camera.projectionType = static_cast<ProjectionType>(modifiedProjectionType);
                }
            }
            ImGuiWidgets::EndProperty();

            ImGuiWidgets::BeginProperty("Near Clip");
            {
                ImGuiWidgets::NumericInput("##NearClip", camera.nearClip, 0.01f, camera.farClip);
            }
            ImGuiWidgets::EndProperty();

            ImGuiWidgets::BeginProperty("Far Clip");
            {
                ImGuiWidgets::NumericInput("##FarClipInput", camera.farClip, camera.nearClip);
            }
            ImGuiWidgets::EndProperty();

            ImGuiWidgets::BeginProperty("Field of View");
            {
                ImGuiWidgets::NumericInput("##FieldOfViewInput", camera.fieldOfView, 0.0f, 110.0f);
            }
            ImGuiWidgets::EndProperty();
        }

        void DrawPointLight(PointLight& pointLight, const PropertiesPanelDrawInfo&)
        {
            ImGuiWidgets::BeginProperty("Color");
            {
                ImGuiWidgets::ColorInput("##ColorInput", pointLight.color);
            }
            ImGuiWidgets::EndProperty();

            ImGuiWidgets::BeginProperty("Intensity");
            {
                ImGuiWidgets::NumericInput("##IntensityInput", pointLight.intensity, 0.0f, std::numeric_limits<f32>::max(), 0.1f);
            }
            ImGuiWidgets::EndProperty();

            ImGuiWidgets::BeginProperty("Radius");
            {
                ImGuiWidgets::NumericInput("##RadiusInput", pointLight.radius, 0.0f, std::numeric_limits<f32>::max(), 0.1f);
            }
            ImGuiWidgets::EndProperty();
        }

        void DrawDirectionalLight(DirectionalLight& directionalLight, const PropertiesPanelDrawInfo&)
        {
            ImGuiWidgets::BeginProperty("Color");
            {
                ImGuiWidgets::ColorInput("##ColorInput", directionalLight.color);
            }
            ImGuiWidgets::EndProperty();

            ImGuiWidgets::BeginProperty("Intensity");
            {
                ImGuiWidgets::NumericInput("##IntensityInput", directionalLight.intensity, 0.0f, std::numeric_limits<f32>::max(), 0.1f);
            }
            ImGuiWidgets::EndProperty();
        }

        // Picks a project asset of given type by name, optionally allowing none
        bool AssetDropdown(const char* const label, std::optional<AssetID>& value, const AssetType type, const EditorAssetManager& assetManager, const bool allowNone)
        {
            constexpr std::string_view NONE_TEXT = "None";

            std::string preview = std::string(NONE_TEXT);
            if (value.has_value())
            {
                const AssetMetadata* metadata = assetManager.GetMetadata(*value);
                preview = metadata != nullptr ? metadata->name : SR_FORMAT("Missing [{0}]", *value);
            }

            bool modified = false;
            ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x);
            if (ImGui::BeginCombo(label, preview.c_str()))
            {
                if (allowNone && ImGui::Selectable(NONE_TEXT.data(), !value.has_value()))
                {
                    modified = value.has_value();
                    value = std::nullopt;
                }

                // Sort by name, then ID, as asset files are indexed in no particular order
                std::vector<std::pair<AssetID, const AssetFile*>> assetFiles;
                for (const auto& [ID, assetFile] : assetManager.GetAssetFiles())
                {
                    if (assetFile.type == type) assetFiles.emplace_back(ID, &assetFile);
                }
                std::ranges::sort(assetFiles, [](const auto& left, const auto& right) -> bool { return std::tie(left.second->metadata.name, left.first) < std::tie(right.second->metadata.name, right.first); });

                for (const auto& [ID, assetFile] : assetFiles)
                {
                    // Assets may share a name, so push a unique ID for each
                    ImGui::PushID(assetFile);

                    const bool selected = value == ID;
                    if (ImGui::Selectable(assetFile->metadata.name.c_str(), selected))
                    {
                        modified = !selected;
                        value = ID;
                    }
                    if (selected) ImGui::SetItemDefaultFocus();
                    ImGui::SetItemTooltip("%s", assetFile->filePath.GetString().c_str());

                    ImGui::PopID();
                }

                ImGui::EndCombo();
            }

            return modified;
        }

        void MaterialProperty(std::optional<MaterialID>& material, EditorAssetManager& assetManager)
        {
            ImGuiWidgets::BeginProperty("Material");
            {
                if (std::optional<AssetID> modifiedMaterial = material.has_value() ? std::optional(std::to_underlying(*material)) : std::nullopt; AssetDropdown("##MaterialDropdown", modifiedMaterial, AssetType::Material, assetManager, true))
                {
                    if (!modifiedMaterial.has_value()) material = std::nullopt;
                    else if (assetManager.ImportMaterial(MaterialID(*modifiedMaterial))) material = MaterialID(*modifiedMaterial);
                    else APP_WARNING("Could not import material [{0}]", *modifiedMaterial);
                }
            }
            ImGuiWidgets::EndProperty();
        }

        void DrawMeshRenderer(MeshRenderer& meshRenderer, const PropertiesPanelDrawInfo& drawInfo)
        {
            ImGuiWidgets::BeginProperty("Mesh");
            {
                // Import picked mesh, so it is drawn right away
                if (std::optional<AssetID> modifiedMesh = std::to_underlying(meshRenderer.mesh); AssetDropdown("##MeshDropdown", modifiedMesh, AssetType::Mesh, drawInfo.assetManager, false))
                {
                    if (drawInfo.assetManager.ImportMesh(MeshID(*modifiedMesh))) meshRenderer.mesh = MeshID(*modifiedMesh);
                    else APP_WARNING("Could not import mesh [{0}]", *modifiedMesh);
                }
            }
            ImGuiWidgets::EndProperty();

            MaterialProperty(meshRenderer.material, drawInfo.assetManager);
        }

        bool ShapeLengthProperty(const std::string_view label, const char* const inputLabel, f32& value)
        {
            constexpr f32 MINIMUM_LENGTH = 0.001f;
            constexpr f32 DRAG_STEP = 0.01f;

            ImGuiWidgets::BeginProperty(label);
            const bool modified = ImGuiWidgets::NumericInput(inputLabel, value, MINIMUM_LENGTH, std::numeric_limits<f32>::max(), DRAG_STEP);
            ImGuiWidgets::EndProperty();

            return modified;
        }

        bool ShapeSegmentCountProperty(const std::string_view label, const char* const inputLabel, u32& value, const u32 minimum)
        {
            constexpr u32 MAXIMUM_SEGMENT_COUNT = 512;

            ImGuiWidgets::BeginProperty(label);
            const bool modified = ImGuiWidgets::NumericInput(inputLabel, value, minimum, MAXIMUM_SEGMENT_COUNT);
            ImGuiWidgets::EndProperty();

            return modified;
        }

        void DrawShapeRenderer(ShapeRenderer& shapeRenderer, const PropertiesPanelDrawInfo& drawInfo)
        {
            ArenaAllocator& arenaAllocator = drawInfo.assetManager.GetArenaAllocator();

            ImGuiWidgets::BeginProperty("Type");
            {
                // Options follow the order of ShapeType, so the index of one is its type
                constexpr std::array TYPE_OPTIONS
                {
                    ImGuiDropdownOption { .text = "Cube" },
                    ImGuiDropdownOption { .text = "Plane" },
                    ImGuiDropdownOption { .text = "Sphere" },
                    ImGuiDropdownOption { .text = "Cylinder" },
                    ImGuiDropdownOption { .text = "Torus" }
                };

                // Settings of one shape mean nothing to another, so a new shape starts from its defaults
                if (u32 modifiedType = static_cast<u32>(shapeRenderer.GetType()); ImGuiWidgets::Dropdown("##TypeDropdown", modifiedType, { .options = TYPE_OPTIONS }))
                {
                    shapeRenderer.SetType(static_cast<ShapeType>(modifiedType), arenaAllocator);
                }
            }
            ImGuiWidgets::EndProperty();

            switch (shapeRenderer.GetType())
            {
                case ShapeType::Sphere:
                {
                    auto generateInfo = std::get<SphereGenerateInfo>(shapeRenderer.GetSettings());
                    if (ShapeSegmentCountProperty("Segments", "##SegmentCountInput", generateInfo.segmentCount, 3) || ShapeSegmentCountProperty("Rings", "##RingCountInput", generateInfo.ringCount, 2))
                        shapeRenderer.SetSettings(generateInfo, arenaAllocator);

                    break;
                }
                case ShapeType::Cylinder:
                {
                    auto generateInfo = std::get<CylinderGenerateInfo>(shapeRenderer.GetSettings());
                    if (ShapeSegmentCountProperty("Segments", "##SegmentCountInput", generateInfo.segmentCount, 3))
                        shapeRenderer.SetSettings(generateInfo, arenaAllocator);

                    break;
                }
                case ShapeType::Torus:
                {
                    auto generateInfo = std::get<TorusGenerateInfo>(shapeRenderer.GetSettings());
                    if (ShapeLengthProperty("Inner Radius", "##MinorRadiusInput", generateInfo.minorRadius) || ShapeSegmentCountProperty("Major Segments", "##MajorSegmentCountInput", generateInfo.majorSegmentCount, 3) || ShapeSegmentCountProperty("Minor Segments", "##MinorSegmentCountInput", generateInfo.minorSegmentCount, 3))
                        shapeRenderer.SetSettings(generateInfo, arenaAllocator);

                    break;
                }
                default:
                {
                    break;
                }
            }

            MaterialProperty(shapeRenderer.material, drawInfo.assetManager);
        }

        void DrawTag(Tag& tag, const PropertiesPanelDrawInfo&)
        {
            ImGuiWidgets::BeginProperty("Tag");
            {
                ImGuiWidgets::TextInput("##TagInput", tag.tag);
            }
            ImGuiWidgets::EndProperty();
        }

        void DrawTransform(Transform& transform, const PropertiesPanelDrawInfo&)
        {
            ImGuiWidgets::BeginProperty("Position");
            {
                ImGuiWidgets::VectorInput<f32x3>("##PositionInput", &transform.position);
            }
            ImGuiWidgets::EndProperty();

            ImGuiWidgets::BeginProperty("Rotation");
            {
                if (ImGuiWidgets::VectorInput("##RotationInput", &transform.rotation)) transform.rotation = WrapDegrees(transform.rotation);
            }
            ImGuiWidgets::EndProperty();

            ImGuiWidgets::BeginProperty("Scale");
            {
                ImGuiWidgets::VectorInput("##ScaleInput", &transform.scale, { 1.0f, 1.0f, 1.0f });
            }
            ImGuiWidgets::EndProperty();
        }

        template<ComponentType Component>
        void DrawComponent(const EntityID entityID, const char* const name, const ComponentDrawInfo<Component>& componentDrawInfo, const PropertiesPanelDrawInfo& drawInfo)
        {
            Scene& scene = drawInfo.scene;
            if (!scene.EntityHasComponent<Component>(entityID)) return;

            const ImGuiStyle style = ImGui::GetStyle();
            ImGui::PushID(name);

            ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, { style.FramePadding.x * 1.5f, style.FramePadding.y * 1.5f });
            constexpr ImGuiTreeNodeFlags TREE_FLAGS = ImGuiTreeNodeFlags_DefaultOpen | ImGuiTreeNodeFlags_Framed | ImGuiTreeNodeFlags_SpanAvailWidth | ImGuiTreeNodeFlags_AllowOverlap | ImGuiTreeNodeFlags_FramePadding;
            const bool open = ImGui::TreeNodeEx(name, TREE_FLAGS);
            ImGui::PopStyleVar();

            constexpr std::string_view COMPONENT_SETTINGS_ID = "ComponentSettings";
            if (ImGui::IsItemClicked(ImGuiMouseButton_Right)) ImGui::OpenPopup(COMPONENT_SETTINGS_ID.data());

            bool removeComponent = false;
            if (ImGui::BeginPopup(COMPONENT_SETTINGS_ID.data()))
            {
                removeComponent = ImGui::MenuItem("Remove component", nullptr, false, componentDrawInfo.removable);
                ImGui::EndPopup();
            }

            if (removeComponent)
            {
                scene.RemoveEntityComponent<Component>(entityID);
            }
            else if (open)
            {
                ImGui::PushStyleVar(ImGuiStyleVar_CellPadding, style.CellPadding * 2.0f);
                if (ImGuiWidgets::BeginPropertyTable({ .tableFlags = ImGuiTableFlags_SizingFixedFit | ImGuiTableFlags_BordersInner }))
                {
                    if (componentDrawInfo.DrawProperties != nullptr) componentDrawInfo.DrawProperties(*scene.GetComponent<Component>(entityID), drawInfo);
                    ImGuiWidgets::EndPropertyTable();
                }
                ImGui::PopStyleVar();
            }

            if (open)
            {
                ImGui::TreePop();
            }

            ImGui::PopID();
        }
    }

    /* --- POLLING METHODS --- */

    void PropertiesPanel::Draw(const PropertiesPanelDrawInfo& drawInfo)
    {
        if (ImGui::Begin("Properties", nullptr, ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoNav))
        {
            if (drawInfo.selectedEntity.has_value())
            {
                const EntityID entityID = *drawInfo.selectedEntity;
                DrawComponent<Tag>(entityID, "Tag", { .removable = false, .DrawProperties = DrawTag }, drawInfo);
                DrawComponent<Transform>(entityID, "Transform", { .removable = false, .DrawProperties = DrawTransform }, drawInfo);
                DrawComponent<Camera>(entityID, "Camera", { .DrawProperties = DrawCamera }, drawInfo);
                DrawComponent<MeshRenderer>(entityID, "Mesh Renderer", { .DrawProperties = DrawMeshRenderer }, drawInfo);
                DrawComponent<ShapeRenderer>(entityID, "Shape Renderer", { .DrawProperties = DrawShapeRenderer }, drawInfo);
                DrawComponent<DirectionalLight>(entityID, "Directional Light", { .DrawProperties = DrawDirectionalLight }, drawInfo);
                DrawComponent<PointLight>(entityID, "Point Light", { .DrawProperties = DrawPointLight }, drawInfo);
            }
        }
        ImGui::End();
    }

}