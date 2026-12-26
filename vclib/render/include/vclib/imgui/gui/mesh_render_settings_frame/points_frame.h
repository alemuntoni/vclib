// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_IMGUI_GUI_MESH_RENDER_SETTINGS_FRAME_POINTS_FRAME_H
#define VCL_IMGUI_GUI_MESH_RENDER_SETTINGS_FRAME_POINTS_FRAME_H

#include "generic_mesh_render_settings_frame.h"

#include "../../imgui_helpers.h"

#include <imgui/imgui.h>

#include <algorithm>
#include <array>
#include <iterator>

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

    bool draw(
        vcl::MeshRenderSettings& settings,
        const char*              visibilityLabel = "Visible") override
    {
        return drawSettings(settings, visibilityLabel);
    }

    /**
     * @brief Draws the Points render settings controls for @p settings.
     *
     * @param[in,out] settings: Settings instance to inspect and mutate.
     * @param[in] visibilityLabel: Label for the visibility checkbox.
     * @return `true` if any setting in @p settings was modified.
     */
    static bool drawSettings(
        vcl::MeshRenderSettings& settings,
        const char*              visibilityLabel = "Visible")
    {
        using enum vcl::MeshRenderInfo::Points;

        const vcl::MeshRenderSettings before = settings;

        ImGui::BeginDisabled(!settings.canPoints(VISIBLE));

        ImGui::Checkbox(
            visibilityLabel,
            [&] { return settings.isPoints(VISIBLE); },
            [&](bool vis) { settings.setPoints(VISIBLE, vis); });

        ImGui::RowLabel("Shape:");
        ImGui::RadioButton(
            "Circle",
            [&] { return settings.isPoints(SHAPE_CIRCLE); },
            [&](bool v) {
                if (v)
                    settings.setPoints(SHAPE_CIRCLE);
            });
        ImGui::SameLine();
        ImGui::RadioButton(
            "Pixel",
            [&] { return settings.isPoints(SHAPE_PIXEL); },
            [&](bool v) {
                if (v)
                    settings.setPoints(SHAPE_PIXEL);
            });

        ImGui::RowLabel("Shading:");
        ImGui::BeginDisabled(!settings.canPoints(SHADING_VERT));
        ImGui::RadioButton(
            "Vertex",
            [&] { return settings.isPoints(SHADING_VERT); },
            [&](bool v) {
                if (v)
                    settings.setPoints(SHADING_VERT);
            });
        ImGui::SameLine();
        ImGui::EndDisabled();
        ImGui::RadioButton(
            "None",
            [&] { return settings.isPoints(SHADING_NONE); },
            [&](bool vis) {
                if (vis)
                    settings.setPoints(SHADING_NONE);
            });

        ImGui::RowLabel("Color:");
        constexpr const char*     pointColorNames[] = {"Vertex", "Mesh", "User"};
        const std::array<bool, 3> colorSelected     = {
            settings.isPoints(COLOR_VERTEX),
            settings.isPoints(COLOR_MESH),
            settings.isPoints(COLOR_USER)};

        const auto it =
            std::find(colorSelected.begin(), colorSelected.end(), true);
        const int idx = (it != colorSelected.end()) ?
                            static_cast<int>(
                                std::distance(colorSelected.begin(), it)) :
                            -1;
        const char* preview = (idx >= 0 && idx < 3) ? pointColorNames[idx] : "";

        ImGui::SetNextItemWidth(-scaled(40.0f));
        if (ImGui::BeginCombo("##ComboPointColor", preview)) {
            for (int n = 0; n < IM_ARRAYSIZE(pointColorNames); ++n) {
                const bool selected = (n == idx);
                switch (n) {
                case 0:
                    ImGui::BeginDisabled(!settings.canPoints(COLOR_VERTEX));
                    if (ImGui::Selectable(pointColorNames[n], selected))
                        settings.setPoints(COLOR_VERTEX);
                    ImGui::EndDisabled();
                    break;
                case 1:
                    ImGui::BeginDisabled(!settings.canPoints(COLOR_MESH));
                    if (ImGui::Selectable(pointColorNames[n], selected))
                        settings.setPoints(COLOR_MESH);
                    ImGui::EndDisabled();
                    break;
                case 2:
                    if (ImGui::Selectable(pointColorNames[n], selected))
                        settings.setPoints(COLOR_USER);
                    break;
                default: break;
                }
                if (selected)
                    ImGui::SetItemDefaultFocus();
            }
            ImGui::EndCombo();
        }

        ImGui::SameLine();
        ImGui::BeginDisabled(!settings.isPoints(COLOR_USER));
        ImGui::ColorEdit4(
            "##PointColor",
            [&] { return settings.pointUserColor(); },
            [&](vcl::Color c) { settings.setPointsUserColor(c); },
            ImGuiColorEditFlags_NoInputs);
        ImGui::EndDisabled();

        ImGui::RowLabel("Size:");
        ImGui::SetNextItemWidth(-scaled(10.0f));
        ImGui::SliderFloat(
            "##PointSize",
            [&] { return settings.pointWidth(); },
            [&](float v) { settings.setPointsWidth(v); },
            1.0f,
            32.0f);

        ImGui::Checkbox(
            "Selection",
            [&] { return settings.isPoints(SELECTION); },
            [&](bool vis) { settings.setPoints(SELECTION, vis); });

        ImGui::SameLine();
        ImGui::Text("Selection Color:");
        ImGui::SameLine();
        ImGui::ColorEdit4(
            "##PointSelectionColor",
            [&] { return settings.pointSelectionColor(); },
            [&](vcl::Color c) {
                c.alpha() = 128;
                settings.setPointSelectionColor(c);
            },
            ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_NoAlpha);

        ImGui::EndDisabled();

        return settings != before;
    }
};

} // namespace vcl::imgui

#endif // VCL_IMGUI_GUI_MESH_RENDER_SETTINGS_FRAME_POINTS_FRAME_H
