// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_IMGUI_GUI_MESH_RENDER_SETTINGS_FRAME_POINTS_FRAME_H
#define VCL_IMGUI_GUI_MESH_RENDER_SETTINGS_FRAME_POINTS_FRAME_H

#include "generic_mesh_render_settings_frame.h"
#include "render_option_widgets.h"

#include <array>

namespace vcl::imgui {

/**
 * @brief ImGui frame for editing `MeshRenderSettings` point rendering options.
 *
 * This is the ImGui counterpart of `vcl::qt::PointsFrame`.
 */
class PointsFrame : public GenericMeshRenderSettingsFrame
{
public:
    const char* title() const override { return "Points"; }

    bool isCapable(const vcl::MeshRenderSettings& settings) const override
    {
        return settings.canPoints(vcl::MeshRenderInfo::Points::VISIBLE);
    }

    bool isVisible(const vcl::MeshRenderSettings& settings) const override
    {
        return settings.isPoints(vcl::MeshRenderInfo::Points::VISIBLE);
    }

    void setVisible(vcl::MeshRenderSettings& settings, bool visible)
        const override
    {
        settings.setPoints(vcl::MeshRenderInfo::Points::VISIBLE, visible);
    }

    bool draw(
        vcl::MeshRenderSettings& settings,
        const char*              visibilityLabel        = "Visible",
        bool                     showVisibilityCheckbox = true) override
    {
        using enum vcl::MeshRenderInfo::Points;
        constexpr auto P = vcl::MeshRenderInfo::Primitive::POINTS;

        const vcl::MeshRenderSettings before = settings;

        ImGui::BeginDisabled(!settings.canPoints(VISIBLE));

        if (showVisibilityCheckbox) {
            ImGui::Checkbox(
                visibilityLabel,
                [&] { return settings.isPoints(VISIBLE); },
                [&](bool vis) { settings.setPoints(VISIBLE, vis); });
        }

        static constexpr std::array<
            detail::RenderOptionItem<vcl::MeshRenderInfo::Points>,
            2>
            SHAPE_OPTIONS {{
                {"Circle", SHAPE_CIRCLE},
                {"Pixel", SHAPE_PIXEL},
            }};
        detail::drawRadioOptionRow<P>(settings, "Shape:", SHAPE_OPTIONS);

        static constexpr std::array<
            detail::RenderOptionItem<vcl::MeshRenderInfo::Points>,
            2>
            SHADING_OPTIONS {{
                {"Vertex", SHADING_VERT},
                {"None", SHADING_NONE},
            }};
        detail::drawRadioOptionRow<P>(settings, "Shading:", SHADING_OPTIONS);

        static constexpr std::array<
            detail::RenderOptionItem<vcl::MeshRenderInfo::Points>,
            3>
            COLOR_OPTIONS {{
                {"Vertex", COLOR_VERTEX},
                {"Mesh", COLOR_MESH},
                {"User", COLOR_USER},
            }};
        detail::drawColorModeRow<P>(
            settings,
            "##ComboPointColor",
            COLOR_OPTIONS,
            COLOR_USER,
            "##PointColor",
            [&] { return settings.pointUserColor(); },
            [&](vcl::Color c) { settings.setPointsUserColor(c); });

        detail::drawSizeSliderRow(
            "##PointSize",
            [&] { return settings.pointWidth(); },
            [&](float v) { settings.setPointsWidth(v); });

        detail::drawSelectionRow<P>(
            settings,
            SELECTION,
            "##PointSelectionColor",
            [&] { return settings.pointSelectionColor(); },
            [&](vcl::Color c) { settings.setPointSelectionColor(c); });

        ImGui::EndDisabled();

        return settings != before;
    }
};

} // namespace vcl::imgui

#endif // VCL_IMGUI_GUI_MESH_RENDER_SETTINGS_FRAME_POINTS_FRAME_H
