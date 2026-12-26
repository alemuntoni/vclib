// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_IMGUI_GUI_MESH_RENDER_SETTINGS_FRAME_WIREFRAME_FRAME_H
#define VCL_IMGUI_GUI_MESH_RENDER_SETTINGS_FRAME_WIREFRAME_FRAME_H

#include "generic_mesh_render_settings_frame.h"
#include "render_option_widgets.h"

#include <array>

namespace vcl::imgui {

/**
 * @brief ImGui frame for editing `MeshRenderSettings` wireframe rendering
 * options.
 *
 * This is the ImGui counterpart of `vcl::qt::WireframeFrame`.
 */
class WireframeFrame : public GenericMeshRenderSettingsFrame
{
public:
    const char* title() const override { return "Wireframe"; }

    bool isCapable(const vcl::MeshRenderSettings& settings) const override
    {
        return settings.canWireframe(vcl::MeshRenderInfo::Wireframe::VISIBLE);
    }

    bool isVisible(const vcl::MeshRenderSettings& settings) const override
    {
        return settings.isWireframe(vcl::MeshRenderInfo::Wireframe::VISIBLE);
    }

    void setVisible(vcl::MeshRenderSettings& settings, bool visible)
        const override
    {
        settings.setWireframe(vcl::MeshRenderInfo::Wireframe::VISIBLE, visible);
    }

    bool draw(
        vcl::MeshRenderSettings& settings,
        const char*              visibilityLabel        = "Visible",
        bool                     showVisibilityCheckbox = true) override
    {
        using enum vcl::MeshRenderInfo::Wireframe;
        constexpr auto P = vcl::MeshRenderInfo::Primitive::WIREFRAME;

        const vcl::MeshRenderSettings before = settings;

        ImGui::BeginDisabled(!settings.canWireframe(VISIBLE));

        if (showVisibilityCheckbox) {
            ImGui::Checkbox(
                visibilityLabel,
                [&] { return settings.isWireframe(VISIBLE); },
                [&](bool v) { settings.setWireframe(VISIBLE, v); });
        }

        static constexpr std::array<
            detail::RenderOptionItem<vcl::MeshRenderInfo::Wireframe>,
            2>
            SHADING_OPTIONS {{
                {"Vertex", SHADING_VERT},
                {"None", SHADING_NONE},
            }};
        detail::drawRadioOptionRow<P>(settings, "Shading:", SHADING_OPTIONS);

        static constexpr std::array<
            detail::RenderOptionItem<vcl::MeshRenderInfo::Wireframe>,
            3>
            COLOR_OPTIONS {{
                {"Vertex", COLOR_VERTEX},
                {"Mesh", COLOR_MESH},
                {"User", COLOR_USER},
            }};
        detail::drawColorModeRow<P>(
            settings,
            "##ComboWireColor",
            COLOR_OPTIONS,
            COLOR_USER,
            "##WireUserColor",
            [&] { return settings.wireframeUserColor(); },
            [&](vcl::Color c) { settings.setWireframeUserColor(c); });

        detail::drawSizeSliderRow(
            "##WireframeSize",
            [&] { return static_cast<float>(settings.wireframeWidth()); },
            [&](float v) { settings.setWireframeWidth(static_cast<int>(v)); });

        ImGui::EndDisabled();

        return settings != before;
    }
};

} // namespace vcl::imgui

#endif // VCL_IMGUI_GUI_MESH_RENDER_SETTINGS_FRAME_WIREFRAME_FRAME_H
