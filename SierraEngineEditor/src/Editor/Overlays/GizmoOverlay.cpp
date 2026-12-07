//
// Created by Nikolay Kanchevski on 12.6.26.
//

#include "GizmoOverlay.h"

#include <ImGuizmo.h>

namespace SierraEngine
{

    namespace
    {
        constexpr float32 TRANSLATION_SNAP = 0.5f;
        constexpr float32 ROTATION_SNAP = 45.0f;
        constexpr float32 SCALE_SNAP = 0.5f;

        constexpr float32 VIEW_CUBE_SIZE = 96.0f;
        constexpr ImU32 VIEW_CUBE_BACKGROUND_COLOR = IM_COL32(0, 0, 0, 0);
        constexpr float32 VIEW_CUBE_HOVER_LIGHTEN = 0.15f; // How far faces go towards white while cube is hovered
        constexpr float32 VIEW_CUBE_DRAG_SPEED = 0.573f; // Degrees per pixel dragged, same as ImGuizmo's 0.01 radians
        constexpr float32 MAX_PITCH = 89.0f; // Same as camera controllers, short of straight up or down, where view flips
        constexpr float32 MIN_HEADING_LENGTH = 0.0087f; // Horizontal length of forward half a degree from straight up or down

        enum class GizmoType : uint8
        {
            None,
            Translation,
            Rotation,
            Scale
        };

        [[nodiscard]] ImGuizmo::OPERATION GizmoOperationToImGuizmoOperation(const GizmoOperation operation) noexcept
        {
            switch (operation)
            {
                case GizmoOperation::Translate:  return ImGuizmo::TRANSLATE;
                case GizmoOperation::Rotate:     return ImGuizmo::ROTATE;
                case GizmoOperation::Scale:      return ImGuizmo::SCALE;
                case GizmoOperation::Universal:  return ImGuizmo::UNIVERSAL;
            }
            return ImGuizmo::TRANSLATE;
        }

        [[nodiscard]] GizmoType GetGizmoHandle(const ImGuizmo::MOVETYPE type) noexcept
        {
            if (type >= ImGuizmo::MT_MOVE_X && type <= ImGuizmo::MT_MOVE_SCREEN) return GizmoType::Translation;
            if (type >= ImGuizmo::MT_ROTATE_X && type <= ImGuizmo::MT_ROTATE_SCREEN) return GizmoType::Rotation;
            if (type >= ImGuizmo::MT_SCALE_X && type <= ImGuizmo::MT_SCALE_XYZ) return GizmoType::Scale;
            return GizmoType::None;
        }

        [[nodiscard]] bool IsFinite(const Vector3 value) noexcept
        {
            return !glm::any(glm::isnan(value)) && !glm::any(glm::isinf(value));
        }

        // Split matrix into position, rotation and scale, as Transform composes them
        void DecomposeMatrix(const Matrix4x4& matrix, Vector3& position, Vector3& rotation, Vector3& scale)
        {
            position = matrix[3];

            // Mirrored matrices flip a single axis
            scale = { glm::length(Vector3(matrix[0])), glm::length(Vector3(matrix[1])), glm::length(Vector3(matrix[2])) };
            if (glm::determinant(Matrix3x3(matrix)) < 0.0f) scale.x = -scale.x;

            const Matrix3x3 rotationMatrix = { Vector3(matrix[0]) / scale.x, Vector3(matrix[1]) / scale.y, Vector3(matrix[2]) / scale.z };

            // Orientation is yaw around Y, then pitch around X, then roll around Z, all with negated angles
            float32 yaw = 0.0f, pitch = 0.0f, roll = 0.0f;
            glm::extractEulerAngleYXZ(Matrix4x4(rotationMatrix), yaw, pitch, roll);
            rotation = -glm::degrees(Vector3(yaw, pitch, roll));
        }

        // HACK: Undo ImGuizmo washing view cube faces out, by ORing every channel with 0x80, in vertices drawn from given one on
        void RestoreViewCubeColors(ImDrawList& drawList, const int32 firstVertex)
        {
            const ImGuizmo::Style& style = ImGuizmo::GetStyle();

            ImU32 colors[3], hoveredColors[3], washedColors[3], washedHoveredColors[3];
            for (uint32 axis = 0; axis < 3; axis++)
            {
                const ImVec4 color = style.Colors[ImGuizmo::COLOR::DIRECTION_X + axis];
                colors[axis] = ImGui::ColorConvertFloat4ToU32(color);
                hoveredColors[axis] = ImGui::ColorConvertFloat4ToU32(ImLerp(color, ImVec4(1.0f, 1.0f, 1.0f, color.w), VIEW_CUBE_HOVER_LIGHTEN));

                // Compare without alpha, as anti-aliased fringe has it cleared
                washedColors[axis] = (colors[axis] | IM_COL32(0x80, 0x80, 0x80, 0x80)) & ~IM_COL32_A_MASK;
                washedHoveredColors[axis] = washedColors[axis] | IM_COL32(0x08, 0x08, 0x08, 0);
            }

            for (int32 i = firstVertex; i < drawList.VtxBuffer.Size; i++)
            {
                ImDrawVert& vertex = drawList.VtxBuffer[i];
                const ImU32 rgb = vertex.col & ~IM_COL32_A_MASK;
                for (uint32 axis = 0; axis < 3; axis++)
                {
                    const bool hovered = rgb == washedHoveredColors[axis] && rgb != washedColors[axis];
                    if (!hovered && rgb != washedColors[axis]) continue;

                    // Keep fringe transparent
                    const ImU32 color = hovered ? hoveredColors[axis] : colors[axis];
                    vertex.col = (vertex.col & IM_COL32_A_MASK) != 0 ? color : color & ~IM_COL32_A_MASK;
                    break;
                }
            }
        }

        // Turn eye to face as view does, keeping it orbiting the same target
        void ApplyView(const Matrix4x4& view, const float32 distance, Transform& eye)
        {
            const Matrix4x4 cameraMatrix = glm::inverse(view);
            const Vector3 forward = -glm::normalize(Vector3(cameraMatrix[2]));
            const Vector3 target = Vector3(cameraMatrix[3]) + forward * distance;

            // Keep heading when looking almost straight up or down, as forward then has too little of one to tell
            float32 yaw = eye.GetRotationX();
            const Vector2 heading = { forward.x, forward.z };
            if (glm::length(heading) >= MIN_HEADING_LENGTH) yaw = glm::degrees(glm::atan(-heading.x, heading.y));

            const float32 pitch = glm::clamp(glm::degrees(glm::asin(glm::clamp(forward.y, -1.0f, 1.0f))), -MAX_PITCH, MAX_PITCH);
            eye.SetRotation({ yaw, pitch, eye.GetRotationZ() });
            eye.SetPosition(target - eye.GetForwardDirection() * distance);
        }

        // Turn eye around the same target by mouse movement, stopping short of straight up or down
        void OrbitView(const Vector2 delta, const float32 distance, Transform& eye)
        {
            const Vector3 target = eye.GetPosition() + eye.GetForwardDirection() * distance;

            // Rotations are kept within [0, 360), so pitch is brought back to [-180, 180) before being clamped
            const float32 pitch = eye.GetRotationY() >= 180.0f ? eye.GetRotationY() - 360.0f : eye.GetRotationY();
            eye.SetRotation({ eye.GetRotationX() + delta.x * VIEW_CUBE_DRAG_SPEED, glm::clamp(pitch - delta.y * VIEW_CUBE_DRAG_SPEED, -MAX_PITCH, MAX_PITCH), eye.GetRotationZ() });
            eye.SetPosition(target - eye.GetForwardDirection() * distance);
        }
    }

    /* --- POLLING METHODS --- */

    void GizmoOverlay::Draw(const GizmoDrawInfo& drawInfo)
    {
        hovered = false;
        if (drawInfo.dimensions.width == 0 || drawInfo.dimensions.height == 0)
            return;

        const float32 width = static_cast<float32>(drawInfo.dimensions.width);
        const float32 height = static_cast<float32>(drawInfo.dimensions.height);

        ImGuizmo::Enable(true);
        ImGuizmo::SetImGuiContext(ImGui::GetCurrentContext());

        ImGuizmo::SetOrthographic(drawInfo.camera.GetProjectionType() == ProjectionType::Orthographic);
        ImGuizmo::SetRect(drawInfo.position.x, drawInfo.position.y, width, height);

        ImDrawList* drawList = ImGui::GetCurrentWindow()->DrawList;
        ImGuizmo::SetDrawlist(drawList);

        // Give each overlay its own ID, so the same entity's gizmo in other viewports is not dragged along
        ImGuizmo::PushID(this);

        ImGuizmo::Style& style = ImGuizmo::GetStyle();
        style.CenterCircleSize = 6.0f;
        style.Colors[ImGuizmo::COLOR::DIRECTION_X] = { 0.80f, 0.10f, 0.15f, 1.00f };
        style.Colors[ImGuizmo::COLOR::DIRECTION_Y] = { 0.20f, 0.70f, 0.20f, 1.00f };
        style.Colors[ImGuizmo::COLOR::DIRECTION_Z] = { 0.10f, 0.25f, 0.80f, 1.00f };
        style.Colors[ImGuizmo::COLOR::ROTATION_USING_BORDER] = { 1.0f, 1.0f, 1.0f, 1.00f };

        const ImGuizmo::OPERATION operation = GizmoOperationToImGuizmoOperation(drawInfo.operation);
        const Matrix4x4 projection = drawInfo.camera.GetProjectionMatrix(width, height);

        // Draw view cube in top-right corner, which turns camera when dragged, or towards a side when clicked
        const ImVec2 cubePosition = { drawInfo.position.x + width - VIEW_CUBE_SIZE, drawInfo.position.y };
        const bool cubeVisible = width >= VIEW_CUBE_SIZE && height >= VIEW_CUBE_SIZE;
        if (cubeVisible)
        {
            const Matrix4x4 view = drawInfo.camera.GetViewMatrix(drawInfo.eye);
            Matrix4x4 modifiedView = view;
            Matrix4x4 cubeMatrix = drawInfo.worldTransform != nullptr ? drawInfo.worldTransform->GetMatrix() : Matrix4x4(1.0f);

            // Cube is held while its button, submitted below, is active
            const bool cubeHeld = ImGui::GetActiveID() == ImGui::GetID("##ViewCube");
            const int32 cubeFirstVertex = drawList->VtxBuffer.Size;
            ImGuizmo::ViewManipulate(glm::value_ptr(modifiedView), glm::value_ptr(projection), operation, ImGuizmo::LOCAL, glm::value_ptr(cubeMatrix), drawInfo.viewDistance, cubePosition, { VIEW_CUBE_SIZE, VIEW_CUBE_SIZE }, VIEW_CUBE_BACKGROUND_COLOR);
            RestoreViewCubeColors(*drawList, cubeFirstVertex);

            // Turn by drag here, as ImGuizmo's drag flips view back and forth once dragged over straight up or down
            if (cubeHeld)
            {
                const ImVec2 mouseDelta = ImGui::GetIO().MouseDelta;
                if (mouseDelta.x != 0.0f || mouseDelta.y != 0.0f) OrbitView({ mouseDelta.x, mouseDelta.y }, drawInfo.viewDistance, drawInfo.eye);
            }
            else if (modifiedView != view)
            {
                ApplyView(modifiedView, drawInfo.viewDistance, drawInfo.eye);
            }
        }

        if (drawInfo.transform != nullptr && drawInfo.worldTransform != nullptr)
        {
            Transform& transform = *drawInfo.transform;

            // View is taken after view cube, which may have turned camera
            const Matrix4x4 view = drawInfo.camera.GetViewMatrix(drawInfo.eye);
            const Matrix4x4 worldMatrix = drawInfo.worldTransform->GetMatrix();
            Matrix4x4 modifiedWorldMatrix = worldMatrix;

            // Snap by whichever handle is being dragged, while Shift is held
            float32 snap = 0.0f;
            if (ImGui::IsKeyDown(ImGuiMod_Shift))
            {
                switch (GetGizmoHandle(ImGuizmo::GetActiveHandleType()))
                {
                    case GizmoType::None:         break;
                    case GizmoType::Translation:  { snap = TRANSLATION_SNAP; break; }
                    case GizmoType::Rotation:     { snap = ROTATION_SNAP;    break; }
                    case GizmoType::Scale:        { snap = SCALE_SNAP;       break; }
                }
            }
            const Vector3 snapping = Vector3(snap);

            // Pop clip rect Manipulate leaves pushed when entity is behind camera
            const int32 clipRectCount = drawList->_ClipRectStack.Size;
            const bool manipulated = ImGuizmo::Manipulate(glm::value_ptr(view), glm::value_ptr(projection), operation, ImGuizmo::LOCAL, glm::value_ptr(modifiedWorldMatrix), nullptr, snap > 0.0f ? glm::value_ptr(snapping) : nullptr);
            while (drawList->_ClipRectStack.Size > clipRectCount) drawList->PopClipRect();
            hovered = ImGuizmo::IsOver(operation);

            if (manipulated)
            {
                // Bring world matrix back into parent's space, which is world matrix with transform undone
                const Matrix4x4 localMatrix = transform.GetTransformationMatrix() * glm::inverse(worldMatrix) * modifiedWorldMatrix;

                Vector3 position, rotation, scale;
                DecomposeMatrix(localMatrix, position, rotation, scale);

                // Only apply what dragged handle changes, so the rest does not pick up floating-point error
                const GizmoType handle = GetGizmoHandle(ImGuizmo::GetActiveHandleType());
                if ((handle == GizmoType::None || handle == GizmoType::Translation) && IsFinite(position)) transform.SetPosition(position);
                if ((handle == GizmoType::None || handle == GizmoType::Rotation) && IsFinite(rotation)) transform.SetRotation(rotation);
                if ((handle == GizmoType::None || handle == GizmoType::Scale) && IsFinite(scale)) transform.SetScale(scale);
            }
        }

        // Claim mouse over view cube, so gizmo handles beneath it are not grabbed too, as ImGuizmo skips clicks while an item was hovered last frame
        if (cubeVisible)
        {
            ImGui::SetCursorScreenPos(cubePosition);
            ImGui::InvisibleButton("##ViewCube", { VIEW_CUBE_SIZE, VIEW_CUBE_SIZE });
        }

        ImGuizmo::PopID();
    }

}
