// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_IMGUI_GUI_MESH_RENDER_SETTINGS_FRAME_EDGES_FRAME_H
#define VCL_IMGUI_GUI_MESH_RENDER_SETTINGS_FRAME_EDGES_FRAME_H

#include "generic_mesh_render_settings_frame.h"
#include "render_option_widgets.h"

#include <array>

namespace vcl::imgui {

/**
 * @brief ImGui frame for editing `MeshRenderSettings` edge rendering options.
 *
 * This is the ImGui counterpart of `vcl::qt::EdgesFrame`.
 */
class EdgesFrame : public GenericMeshRenderSettingsFrame
{
public:
    const char* title() const override { return "Edges"; }

    bool isCapable(const vcl::MeshRenderSettings& settings) const override
    {
        return settings.canEdges(vcl::MeshRenderInfo::Edges::VISIBLE);
    }

    bool isVisible(const vcl::MeshRenderSettings& settings) const override
    {
        return settings.isEdges(vcl::MeshRenderInfo::Edges::VISIBLE);
    }

    void setVisible(vcl::MeshRenderSettings& settings, bool visible)
        const override
    {
        settings.setEdges(vcl::MeshRenderInfo::Edges::VISIBLE, visible);
    }

    bool draw(
        vcl::MeshRenderSettings& settings,
        const char*              visibilityLabel        = "Visible",
        bool                     showVisibilityCheckbox = true) override
    {
        using enum vcl::MeshRenderInfo::Edges;
        constexpr auto P = vcl::MeshRenderInfo::Primitive::EDGES;

        const vcl::MeshRenderSettings before = settings;

        ImGui::BeginDisabled(!settings.canEdges(VISIBLE));

        if (showVisibilityCheckbox) {
            ImGui::Checkbox(
                visibilityLabel,
                [&] { return settings.isEdges(VISIBLE); },
                [&](bool v) { settings.setEdges(VISIBLE, v); });
        }

        static constexpr std::array<
            detail::RenderOptionItem<vcl::MeshRenderInfo::Edges>,
            3>
            SHADING_OPTIONS {{
                {"Smooth", SHADING_SMOOTH},
                {"Flat", SHADING_FLAT},
                {"None", SHADING_NONE},
            }};
        detail::drawRadioOptionRow<P>(settings, "Shading:", SHADING_OPTIONS);

        static constexpr std::array<
            detail::RenderOptionItem<vcl::MeshRenderInfo::Edges>,
            4>
            COLOR_OPTIONS {{
                {"Vertex", COLOR_VERTEX},
                {"Edge", COLOR_EDGE},
                {"Mesh", COLOR_MESH},
                {"User", COLOR_USER},
            }};
        detail::drawColorModeRow<P>(
            settings,
            "##ComboEdgeColor",
            COLOR_OPTIONS,
            COLOR_USER,
            "##EdgeUserColor",
            [&] { return settings.edgesUserColor(); },
            [&](vcl::Color c) { settings.setEdgesUserColor(c); });

        detail::drawSizeSliderRow(
            "##EdgeSize",
            [&] { return static_cast<float>(settings.edgesWidth()); },
            [&](float v) { settings.setEdgesWidth(static_cast<int>(v)); });

        ImGui::EndDisabled();

        return settings != before;
    }
};

} // namespace vcl::imgui

#endif // VCL_IMGUI_GUI_MESH_RENDER_SETTINGS_FRAME_EDGES_FRAME_H
