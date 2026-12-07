//
// Created by Nikolay Kanchevski on 28.10.24.
//

#include "PropertiesPanel.h"

#include <SierraEngine/src/Scene/Components.h>

#include "../Widgets/ImGuiWidgets.h"

namespace SierraEngine
{

    namespace
    {
        template<ComponentType Component>
        void DrawComponentProperties(Component&, const PropertiesPanelDrawInfo&) { }

        template<> void DrawComponentProperties(Camera& camera, const PropertiesPanelDrawInfo&)
        {
            ImGuiWidgets::BeginProperty("Projection Type");
            {
                constexpr std::array<ImGuiDropdownOption, 2> PROJECTION_TYPE_OPTIONS
                {
                    ImGuiDropdownOption { .text = "Perspective" },
                    ImGuiDropdownOption { .text = "Orthographic" }
                };

                if (uint32 modifiedProjectionType = static_cast<uint32>(camera.GetProjectionType()); ImGuiWidgets::Dropdown("##ProjectionTypeDropdown", modifiedProjectionType, { .options = PROJECTION_TYPE_OPTIONS }))
                {
                    camera.SetProjectionType(static_cast<ProjectionType>(modifiedProjectionType));
                }
            }
            ImGuiWidgets::EndProperty();

            ImGuiWidgets::BeginProperty("Near Clip");
            {
                float32 modifiedNearClip = camera.GetNearClip();
                if (ImGuiWidgets::NumericInput("##NearClip", modifiedNearClip, 0.01f, camera.GetFarClip())) camera.SetNearClip(modifiedNearClip);
            }
            ImGuiWidgets::EndProperty();

            ImGuiWidgets::BeginProperty("Far Clip");
            {
                float32 modifiedFarClip = camera.GetFarClip();
                if (ImGuiWidgets::NumericInput("##FarClipInput", modifiedFarClip, camera.GetNearClip())) camera.SetFarClip(modifiedFarClip);
            }
            ImGuiWidgets::EndProperty();

            ImGuiWidgets::BeginProperty("Field of View");
            {
                float32 modifiedFieldOfView = camera.GetFieldOfView();
                if (ImGuiWidgets::NumericInput("##FieldOfViewInput", modifiedFieldOfView, 0.0f, 110.0f)) camera.SetFieldOfView(modifiedFieldOfView);
            }
            ImGuiWidgets::EndProperty();
        }

        template<> void DrawComponentProperties(PointLight& pointLight, const PropertiesPanelDrawInfo&)
        {
            ImGuiWidgets::BeginProperty("Color");
            {
                ColorRGB modifiedColor = pointLight.GetColor();
                if (ImGuiWidgets::ColorInput("##ColorInput", modifiedColor)) pointLight.SetColor(modifiedColor);
            }
            ImGuiWidgets::EndProperty();

            ImGuiWidgets::BeginProperty("Intensity");
            {
                float32 modifiedIntensity = pointLight.GetIntensity();
                if (ImGuiWidgets::NumericInput("##IntensityInput", modifiedIntensity, 0.0f, std::numeric_limits<float32>::max(), 0.1f)) pointLight.SetIntensity(modifiedIntensity);
            }
            ImGuiWidgets::EndProperty();

            ImGuiWidgets::BeginProperty("Radius");
            {
                float32 modifiedRadius = pointLight.GetRadius();
                if (ImGuiWidgets::NumericInput("##RadiusInput", modifiedRadius, 0.0f, std::numeric_limits<float32>::max(), 0.1f)) pointLight.SetRadius(modifiedRadius);
            }
            ImGuiWidgets::EndProperty();
        }

        template<> void DrawComponentProperties(DirectionalLight& directionalLight, const PropertiesPanelDrawInfo&)
        {
            ImGuiWidgets::BeginProperty("Color");
            {
                ColorRGB modifiedColor = directionalLight.GetColor();
                if (ImGuiWidgets::ColorInput("##ColorInput", modifiedColor)) directionalLight.SetColor(modifiedColor);
            }
            ImGuiWidgets::EndProperty();

            ImGuiWidgets::BeginProperty("Intensity");
            {
                float32 modifiedIntensity = directionalLight.GetIntensity();
                if (ImGuiWidgets::NumericInput("##IntensityInput", modifiedIntensity, 0.0f, std::numeric_limits<float32>::max(), 0.1f)) directionalLight.SetIntensity(modifiedIntensity);
            }
            ImGuiWidgets::EndProperty();
        }

        // Picks a project asset of given type by name, optionally allowing none
        bool AssetDropdown(const std::string_view label, std::optional<AssetID>& value, const AssetType type, const EditorAssetManager& assetManager, const bool allowNone)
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
            if (ImGui::BeginCombo(label.data(), preview.c_str()))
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

        template<> void DrawComponentProperties(MeshRenderer& meshRenderer, const PropertiesPanelDrawInfo& drawInfo)
        {
            ImGuiWidgets::BeginProperty("Mesh");
            {
                // Import picked mesh, so it is drawn right away
                if (std::optional<AssetID> modifiedMesh = meshRenderer.GetMesh().GetValue(); AssetDropdown("##MeshDropdown", modifiedMesh, AssetType::Mesh, drawInfo.assetManager, false))
                {
                    if (drawInfo.assetManager.ImportMesh(MeshID(*modifiedMesh))) meshRenderer.SetMesh(MeshID(*modifiedMesh));
                    else APP_WARNING("Could not import mesh [{0}]", *modifiedMesh);
                }
            }
            ImGuiWidgets::EndProperty();

            ImGuiWidgets::BeginProperty("Material");
            {
                const std::optional<MaterialID> material = meshRenderer.GetMaterial();
                if (std::optional<AssetID> modifiedMaterial = material.has_value() ? std::optional(material->GetValue()) : std::nullopt; AssetDropdown("##MaterialDropdown", modifiedMaterial, AssetType::Material, drawInfo.assetManager, true))
                {
                    if (!modifiedMaterial.has_value()) meshRenderer.SetMaterial(std::nullopt);
                    else if (drawInfo.assetManager.ImportMaterial(MaterialID(*modifiedMaterial))) meshRenderer.SetMaterial(MaterialID(*modifiedMaterial));
                    else APP_WARNING("Could not import material [{0}]", *modifiedMaterial);
                }
            }
            ImGuiWidgets::EndProperty();
        }

        template<> void DrawComponentProperties(Tag& tag, const PropertiesPanelDrawInfo&)
        {
            ImGuiWidgets::BeginProperty("Tag");
            {
                std::string modifiedTag = std::string(tag.GetTag());
                if (ImGuiWidgets::TextInput("##TagInput", modifiedTag)) tag.SetTag(modifiedTag);
            }
            ImGuiWidgets::EndProperty();
        }

        template<> void DrawComponentProperties(Transform& transform, const PropertiesPanelDrawInfo&)
        {
            ImGuiWidgets::BeginProperty("Position");
            {
                Vector3 modifiedPosition = transform.GetPosition();
                if (ImGuiWidgets::VectorInput<Vector3>("##PositionInput", &modifiedPosition)) transform.SetPosition(modifiedPosition);
            }
            ImGuiWidgets::EndProperty();

            ImGuiWidgets::BeginProperty("Rotation");
            {
                Vector3 modifiedRotation = transform.GetRotation();
                if (ImGuiWidgets::VectorInput("##RotationInput", &modifiedRotation)) transform.SetRotation(modifiedRotation);
            }
            ImGuiWidgets::EndProperty();

            ImGuiWidgets::BeginProperty("Scale");
            {
                Vector3 modifiedScale = transform.GetScale();
                if (ImGuiWidgets::VectorInput("##ScaleInput", &modifiedScale, { 1.0f, 1.0f, 1.0f })) transform.SetScale(modifiedScale);
            }
            ImGuiWidgets::EndProperty();
        }

        template<ComponentType Component>
        void DrawComponent(const EntityID entityID, const PropertiesPanelDrawInfo& drawInfo)
        {
            Scene& scene = drawInfo.scene;
            Component* component = scene.GetComponent<Component>(entityID);
            if (component == nullptr) return;

            const ImGuiStyle style = ImGui::GetStyle();
            ImGui::PushID(Component::GetName().data(), Component::GetName().data() + Component::GetName().size());

            ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, { style.FramePadding.x * 1.5f, style.FramePadding.y * 1.5f });
            constexpr ImGuiTreeNodeFlags TREE_FLAGS = ImGuiTreeNodeFlags_DefaultOpen | ImGuiTreeNodeFlags_Framed | ImGuiTreeNodeFlags_SpanAvailWidth | ImGuiTreeNodeFlags_AllowOverlap | ImGuiTreeNodeFlags_FramePadding;
            const bool open = ImGui::TreeNodeEx(Component::GetName().data(), TREE_FLAGS);
            ImGui::PopStyleVar();

            constexpr std::string_view COMPONENT_SETTINGS_ID = "ComponentSettings";
            if (ImGui::IsItemClicked(ImGuiMouseButton_Right)) ImGui::OpenPopup(COMPONENT_SETTINGS_ID.data());

            bool removeComponent = false;
            if (ImGui::BeginPopup(COMPONENT_SETTINGS_ID.data()))
            {
                removeComponent = ImGui::MenuItem("Remove component", nullptr, false, !RequiredComponents::Contains<Component>);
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
                    DrawComponentProperties(*component, drawInfo);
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

        template<ComponentType... Components>
        void DrawComponents(const EntityID entityID, const PropertiesPanelDrawInfo& drawInfo, const ComponentGroup<Components...>)
        {
            ([&]() -> void
            {
                DrawComponent<Components>(entityID, drawInfo);
            }(), ...);
        }
    }

    /* --- POLLING METHODS --- */

    void PropertiesPanel::Draw(const PropertiesPanelDrawInfo& drawInfo)
    {
        if (ImGui::Begin("Properties", nullptr, ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoNav))
        {
            if (drawInfo.selectedEntity.has_value())
            {
                DrawComponents(*drawInfo.selectedEntity, drawInfo, AllComponents());
            }
        }
        ImGui::End();
    }

}