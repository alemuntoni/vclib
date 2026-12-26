// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_IMGUI_GUI_MESH_RENDER_SETTINGS_FRAME_EDGES_FRAME_H
#define VCL_IMGUI_GUI_MESH_RENDER_SETTINGS_FRAME_EDGES_FRAME_H

#include "generic_mesh_render_settings_frame.h"

#include "../../imgui_helpers.h"

#include <imgui/imgui.h>

#include <algorithm>
#include <array>
#include <iterator>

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

    bool draw(
        vcl::MeshRenderSettings& settings,
        const char*              visibilityLabel = "Visible") override
    {
        return drawSettings(settings, visibilityLabel);
    }

    /**
     * @brief Draws the Edges render settings controls for @p settings.
     *
     * @param[in,out] settings: Settings instance to inspect and mutate.
     * @param[in] visibilityLabel: Label for the visibility checkbox.
     * @return `true` if any setting in @p settings was modified.
     */
    static bool drawSettings(
        vcl::MeshRenderSettings& settings,
        const char*              visibilityLabel = "Visible")
    {
        using enum vcl::MeshRenderInfo::Edges;

        const vcl::MeshRenderSettings before = settings;

        ImGui::BeginDisabled(!settings.canEdges(VISIBLE));

        ImGui::Checkbox(
            visibilityLabel,
            [&] { return settings.isEdges(VISIBLE); },
            [&](bool v) { settings.setEdges(VISIBLE, v); });

        ImGui::RowLabel("Shading:");
        ImGui::BeginDisabled(!settings.canEdges(SHADING_SMOOTH));
        ImGui::RadioButton(
            "Smooth",
            [&] { return settings.isEdges(SHADING_SMOOTH); },
            [&](bool v) {
                if (v)
                    settings.setEdges(SHADING_SMOOTH);
            });
        ImGui::EndDisabled();
        ImGui::SameLine();
        ImGui::BeginDisabled(!settings.canEdges(SHADING_FLAT));
        ImGui::RadioButton(
            "Flat",
            [&] { return settings.isEdges(SHADING_FLAT); },
            [&](bool v) {
                if (v)
                    settings.setEdges(SHADING_FLAT);
            });
        ImGui::EndDisabled();
        ImGui::SameLine();
        ImGui::BeginDisabled(!settings.canEdges(SHADING_NONE));
        ImGui::RadioButton(
            "None",
            [&] { return settings.isEdges(SHADING_NONE); },
            [&](bool vis) {
                if (vis)
                    settings.setEdges(SHADING_NONE);
            });
        ImGui::EndDisabled();

        ImGui::RowLabel("Color:");
        constexpr const char* edgeColorNames[] = {
            "Vertex", "Edge", "Mesh", "User"};
        const std::array<bool, 4> colorSelected = {
            settings.isEdges(COLOR_VERTEX),
            settings.isEdges(COLOR_EDGE),
            settings.isEdges(COLOR_MESH),
            settings.isEdges(COLOR_USER)};

        const auto it =
            std::find(colorSelected.begin(), colorSelected.end(), true);
        const int idx = (it != colorSelected.end()) ?
                            static_cast<int>(
                                std::distance(colorSelected.begin(), it)) :
                            -1;
        const char* preview = (idx >= 0 && idx < 4) ? edgeColorNames[idx] : "";

        ImGui::SetNextItemWidth(-scaled(40.0f));
        if (ImGui::BeginCombo("##ComboEdgeColor", preview)) {
            for (int n = 0; n < IM_ARRAYSIZE(edgeColorNames); ++n) {
                const bool selected = (n == idx);
                switch (n) {
                case 0:
                    ImGui::BeginDisabled(!settings.canEdges(COLOR_VERTEX));
                    if (ImGui::Selectable(edgeColorNames[n], selected))
                        settings.setEdges(COLOR_VERTEX);
                    ImGui::EndDisabled();
                    break;
                case 1:
                    ImGui::BeginDisabled(!settings.canEdges(COLOR_EDGE));
                    if (ImGui::Selectable(edgeColorNames[n], selected))
                        settings.setEdges(COLOR_EDGE);
                    ImGui::EndDisabled();
                    break;
                case 2:
                    ImGui::BeginDisabled(!settings.canEdges(COLOR_MESH));
                    if (ImGui::Selectable(edgeColorNames[n], selected))
                        settings.setEdges(COLOR_MESH);
                    ImGui::EndDisabled();
                    break;
                case 3:
                    if (ImGui::Selectable(edgeColorNames[n], selected))
                        settings.setEdges(COLOR_USER);
                    break;
                default: break;
                }
                if (selected)
                    ImGui::SetItemDefaultFocus();
            }
            ImGui::EndCombo();
        }

        ImGui::SameLine();
        ImGui::BeginDisabled(!settings.isEdges(COLOR_USER));
        ImGui::ColorEdit4(
            "##EdgeUserColor",
            [&] { return settings.edgesUserColor(); },
            [&](vcl::Color c) { settings.setEdgesUserColor(c); },
            ImGuiColorEditFlags_NoInputs);
        ImGui::EndDisabled();

        ImGui::RowLabel("Size:");
        ImGui::SetNextItemWidth(-scaled(10.0f));
        ImGui::SliderFloat(
            "##EdgeSize",
            [&] { return settings.edgesWidth(); },
            [&](float v) { settings.setEdgesWidth(v); },
            1.0f,
            32.0f);

        ImGui::EndDisabled();

        return settings != before;
    }
};

} // namespace vcl::imgui

#endif // VCL_IMGUI_GUI_MESH_RENDER_SETTINGS_FRAME_EDGES_FRAME_H
