// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_IMGUI_GUI_MESH_RENDER_SETTINGS_FRAME_WIREFRAME_FRAME_H
#define VCL_IMGUI_GUI_MESH_RENDER_SETTINGS_FRAME_WIREFRAME_FRAME_H

#include "generic_mesh_render_settings_frame.h"

#include "../../imgui_helpers.h"

#include <imgui/imgui.h>

#include <algorithm>
#include <array>
#include <iterator>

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

    bool draw(
        vcl::MeshRenderSettings& settings,
        const char*              visibilityLabel = "Visible") override
    {
        return drawSettings(settings, visibilityLabel);
    }

    /**
     * @brief Draws the Wireframe render settings controls for @p settings.
     *
     * @param[in,out] settings: Settings instance to inspect and mutate.
     * @param[in] visibilityLabel: Label for the visibility checkbox.
     * @return `true` if any setting in @p settings was modified.
     */
    static bool drawSettings(
        vcl::MeshRenderSettings& settings,
        const char*              visibilityLabel = "Visible")
    {
        using enum vcl::MeshRenderInfo::Wireframe;

        const vcl::MeshRenderSettings before = settings;

        ImGui::BeginDisabled(!settings.canWireframe(VISIBLE));

        ImGui::Checkbox(
            visibilityLabel,
            [&] { return settings.isWireframe(VISIBLE); },
            [&](bool v) { settings.setWireframe(VISIBLE, v); });

        ImGui::RowLabel("Shading:");
        ImGui::BeginDisabled(!settings.canWireframe(SHADING_VERT));
        ImGui::RadioButton(
            "Vertex",
            [&] { return settings.isWireframe(SHADING_VERT); },
            [&](bool vis) {
                if (vis)
                    settings.setWireframe(SHADING_VERT);
            });
        ImGui::EndDisabled();
        ImGui::SameLine();
        ImGui::RadioButton(
            "None",
            [&] { return settings.isWireframe(SHADING_NONE); },
            [&](bool vis) {
                if (vis)
                    settings.setWireframe(SHADING_NONE);
            });

        ImGui::RowLabel("Color:");
        constexpr const char*     wireColorNames[] = {"Vertex", "Mesh", "User"};
        const std::array<bool, 3> colorSelected    = {
            settings.isWireframe(COLOR_VERTEX),
            settings.isWireframe(COLOR_MESH),
            settings.isWireframe(COLOR_USER)};

        const auto it =
            std::find(colorSelected.begin(), colorSelected.end(), true);
        const int idx = (it != colorSelected.end()) ?
                            static_cast<int>(
                                std::distance(colorSelected.begin(), it)) :
                            -1;
        const char* preview = (idx >= 0 && idx < 3) ? wireColorNames[idx] : "";

        ImGui::SetNextItemWidth(-scaled(40.0f));
        if (ImGui::BeginCombo("##ComboWireColor", preview)) {
            for (int n = 0; n < IM_ARRAYSIZE(wireColorNames); ++n) {
                const bool selected = (n == idx);
                switch (n) {
                case 0:
                    ImGui::BeginDisabled(!settings.canWireframe(COLOR_VERTEX));
                    if (ImGui::Selectable(wireColorNames[n], selected))
                        settings.setWireframe(COLOR_VERTEX);
                    ImGui::EndDisabled();
                    break;
                case 1:
                    ImGui::BeginDisabled(!settings.canWireframe(COLOR_MESH));
                    if (ImGui::Selectable(wireColorNames[n], selected))
                        settings.setWireframe(COLOR_MESH);
                    ImGui::EndDisabled();
                    break;
                case 2:
                    if (ImGui::Selectable(wireColorNames[n], selected))
                        settings.setWireframe(COLOR_USER);
                    break;
                default: break;
                }
                if (selected)
                    ImGui::SetItemDefaultFocus();
            }
            ImGui::EndCombo();
        }

        ImGui::SameLine();
        ImGui::BeginDisabled(!settings.isWireframe(COLOR_USER));
        ImGui::ColorEdit4(
            "##WireUserColor",
            [&] { return settings.wireframeUserColor(); },
            [&](vcl::Color c) { settings.setWireframeUserColor(c); },
            ImGuiColorEditFlags_NoInputs);
        ImGui::EndDisabled();

        ImGui::RowLabel("Size:");
        ImGui::SetNextItemWidth(-scaled(10.0f));
        ImGui::SliderFloat(
            "##WireframeSize",
            [&] { return settings.wireframeWidth(); },
            [&](float v) { settings.setWireframeWidth(v); },
            1.0f,
            32.0f);

        ImGui::EndDisabled();

        return settings != before;
    }
};

} // namespace vcl::imgui

#endif // VCL_IMGUI_GUI_MESH_RENDER_SETTINGS_FRAME_WIREFRAME_FRAME_H
