//
// Created by Nikolay Kanchevski on 28.10.24.
//

#include "PropertiesPanel.h"

#include "../Widgets/ImGuiWidgets.h"

namespace SierraEngine
{

    namespace
    {
        template<ComponentType Component>
        void DrawComponentProperties(Component&) { }

        template<> void DrawComponentProperties(Camera& camera)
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

        template<> void DrawComponentProperties(PointLight& pointLight)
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

        template<> void DrawComponentProperties(DirectionalLight& directionalLight)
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

        template<> void DrawComponentProperties(Tag& tag)
        {
            ImGuiWidgets::BeginProperty("Tag");
            {
                std::string modifiedTag = std::string(tag.GetTag());
                if (ImGuiWidgets::TextInput("##TagInput", modifiedTag)) tag.SetTag(modifiedTag);
            }
            ImGuiWidgets::EndProperty();
        }

        template<> void DrawComponentProperties(Transform& transform)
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
        void DrawComponent(const EntityID entityID, Scene& scene)
        {
            Component* component = scene.GetEntityComponent<Component>(entityID);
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
                    DrawComponentProperties(*component);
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
        void DrawComponents(const EntityID entityID, Scene& scene, const ComponentGroup<Components...>)
        {
            ([&]() -> void
            {
                DrawComponent<Components>(entityID, scene);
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
                DrawComponents(*drawInfo.selectedEntity, drawInfo.scene, AllComponents());
            }
        }
        ImGui::End();
    }

}