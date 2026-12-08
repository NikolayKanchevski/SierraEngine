//
// Created by Nikolay Kanchevski on 25.10.24.
//

#pragma once

#include "../Component.h"

#include "Transform.h"

namespace SierraEngine
{

    enum class ProjectionType : bool
    {
        Perspective,
        Orthographic
    };

    class SIERRA_ENGINE_API Camera final : public Component
    {
    public:
        /* --- CONSTRUCTORS --- */
        Camera() noexcept = default;

        /* --- SETTER METHODS --- */
        void SetProjectionType(ProjectionType projectionType);
        void SetNearClip(f32 nearClip);
        void SetFarClip(f32 farClip);
        void SetFieldOfView(f32 fieldOfView);

        /* --- GETTER METHODS --- */
        [[nodiscard]] f32x4x4 GetViewMatrix(const Transform& eye) const noexcept;
        [[nodiscard]] f32x4x4 GetProjectionMatrix(f32 width, f32 height) const noexcept;

        [[nodiscard]] ProjectionType GetProjectionType() const noexcept { return projectionType; }
        [[nodiscard]] f32 GetNearClip() const noexcept { return nearClip; }
        [[nodiscard]] f32 GetFarClip() const noexcept { return farClip; }
        [[nodiscard]] f32 GetFieldOfView() const noexcept { return fieldOfView; }

        /* --- TYPE DATA --- */
        [[nodiscard]] constexpr static std::string_view GetName() { return "Camera"; }

        /* --- COPY SEMANTICS --- */
        Camera(const Camera&) = delete;
        Camera& operator=(const Camera&) = delete;

        /* --- MOVE SEMANTICS --- */
        Camera(Camera&&) noexcept = default;
        Camera& operator=(Camera&&) noexcept = default;

        /* --- DESTRUCTOR --- */
        ~Camera() noexcept = default;

    private:
        ProjectionType projectionType = ProjectionType::Perspective;
        f32 nearClip = 0.01f;
        f32 farClip = 200.0f;
        f32 fieldOfView = 45.0f;

    };

}