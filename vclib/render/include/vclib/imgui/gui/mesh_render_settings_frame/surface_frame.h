// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_IMGUI_GUI_MESH_RENDER_SETTINGS_FRAME_SURFACE_FRAME_H
#define VCL_IMGUI_GUI_MESH_RENDER_SETTINGS_FRAME_SURFACE_FRAME_H

#include "generic_mesh_render_settings_frame.h"

#include "../../imgui_helpers.h"

#include <imgui/imgui.h>

#include <algorithm>
#include <array>
#include <iterator>

namespace vcl::imgui {

/**
 * @brief ImGui frame for editing `MeshRenderSettings` surface rendering
 * options.
 *
 * This is the ImGui counterpart of `vcl::qt::SurfaceFrame`.
 */
class SurfaceFrame : public GenericMeshRenderSettingsFrame
{
public:
    const char* title() const override { return "Surface"; }

    bool isCapable(const vcl::MeshRenderSettings& settings) const override
    {
        return settings.canSurface(vcl::MeshRenderInfo::Surface::VISIBLE);
    }

    bool draw(
        vcl::MeshRenderSettings& settings,
        const char*              visibilityLabel = "Visible") override
    {
        return drawSettings(settings, visibilityLabel);
    }

    /**
     * @brief Draws the Surface render settings controls for @p settings.
     *
     * @param[in,out] settings: Settings instance to inspect and mutate.
     * @param[in] visibilityLabel: Label for the visibility checkbox.
     * @return `true` if any setting in @p settings was modified.
     */
    static bool drawSettings(
        vcl::MeshRenderSettings& settings,
        const char*              visibilityLabel = "Visible")
    {
        using enum vcl::MeshRenderInfo::Surface;

        const vcl::MeshRenderSettings before = settings;

        ImGui::BeginDisabled(!settings.canSurface(VISIBLE));

        ImGui::Checkbox(
            visibilityLabel,
            [&] { return settings.isSurface(VISIBLE); },
            [&](bool vis) { settings.setSurface(VISIBLE, vis); });

        ImGui::RowLabel("Shading:");
        ImGui::BeginDisabled(!settings.canSurface(SHADING_SMOOTH));
        ImGui::RadioButton(
            "Smooth",
            [&] { return settings.isSurface(SHADING_SMOOTH); },
            [&](bool vis) {
                if (vis)
                    settings.setSurface(SHADING_SMOOTH);
            });
        ImGui::EndDisabled();
        ImGui::SameLine();
        ImGui::BeginDisabled(!settings.canSurface(SHADING_NORMAL_MAP));
        ImGui::RadioButton(
            "Normal Map",
            [&] { return settings.isSurface(SHADING_NORMAL_MAP); },
            [&](bool vis) {
                if (vis)
                    settings.setSurface(SHADING_NORMAL_MAP);
            });
        ImGui::EndDisabled();
        ImGui::SameLine();
        ImGui::BeginDisabled(!settings.canSurface(SHADING_FLAT));
        ImGui::RadioButton(
            "Flat",
            [&] { return settings.isSurface(SHADING_FLAT); },
            [&](bool vis) {
                if (vis)
                    settings.setSurface(SHADING_FLAT);
            });
        ImGui::EndDisabled();
        ImGui::SameLine();
        ImGui::RadioButton(
            "None",
            [&] { return settings.isSurface(SHADING_NONE); },
            [&](bool vis) {
                if (vis)
                    settings.setSurface(SHADING_NONE);
            });

        ImGui::BeginDisabled(!settings.canSurface(SPECULAR));
        ImGui::Checkbox(
            "Specular",
            [&] { return settings.isSurface(SPECULAR); },
            [&](bool vis) { settings.setSurface(SPECULAR, vis); });
        ImGui::EndDisabled();

        constexpr uint CS_COUNT =
            toUnderlying(COLOR_USER) - toUnderlying(COLOR_VERTEX) + 1;

        ImGui::RowLabel("Color:");
        constexpr const char* surfColorNames[CS_COUNT] = {
            "Vertex", "Face", "Mesh", "PerVertexTex", "PerWedgeTex", "User"};

        const std::array<bool, CS_COUNT> colorSelected = {
            settings.isSurface(COLOR_VERTEX),
            settings.isSurface(COLOR_FACE),
            settings.isSurface(COLOR_MESH),
            settings.isSurface(COLOR_VERTEX_TEX),
            settings.isSurface(COLOR_WEDGE_TEX),
            settings.isSurface(COLOR_USER)};

        const auto it =
            std::find(colorSelected.begin(), colorSelected.end(), true);
        const int idx = (it != colorSelected.end()) ?
                            static_cast<int>(
                                std::distance(colorSelected.begin(), it)) :
                            -1;
        const char* preview =
            (idx >= 0 && idx < int(CS_COUNT)) ? surfColorNames[idx] : "";

        ImGui::SetNextItemWidth(-scaled(40.0f));
        if (ImGui::BeginCombo("##ComboSurfColor", preview)) {
            for (int n = 0; n < int(CS_COUNT); ++n) {
                const bool selected = (n == idx);
                switch (n) {
                case 0:
                    ImGui::BeginDisabled(!settings.canSurface(COLOR_VERTEX));
                    if (ImGui::Selectable(surfColorNames[n], selected))
                        settings.setSurface(COLOR_VERTEX);
                    ImGui::EndDisabled();
                    break;
                case 1:
                    ImGui::BeginDisabled(!settings.canSurface(COLOR_FACE));
                    if (ImGui::Selectable(surfColorNames[n], selected))
                        settings.setSurface(COLOR_FACE);
                    ImGui::EndDisabled();
                    break;
                case 2:
                    ImGui::BeginDisabled(!settings.canSurface(COLOR_MESH));
                    if (ImGui::Selectable(surfColorNames[n], selected))
                        settings.setSurface(COLOR_MESH);
                    ImGui::EndDisabled();
                    break;
                case 3:
                    ImGui::BeginDisabled(
                        !settings.canSurface(COLOR_VERTEX_TEX));
                    if (ImGui::Selectable(surfColorNames[n], selected))
                        settings.setSurface(COLOR_VERTEX_TEX);
                    ImGui::EndDisabled();
                    break;
                case 4:
                    ImGui::BeginDisabled(!settings.canSurface(COLOR_WEDGE_TEX));
                    if (ImGui::Selectable(surfColorNames[n], selected))
                        settings.setSurface(COLOR_WEDGE_TEX);
                    ImGui::EndDisabled();
                    break;
                case 5:
                    if (ImGui::Selectable(surfColorNames[n], selected))
                        settings.setSurface(COLOR_USER);
                    break;
                default: break;
                }
                if (selected)
                    ImGui::SetItemDefaultFocus();
            }
            ImGui::EndCombo();
        }

        ImGui::SameLine();
        ImGui::BeginDisabled(!settings.isSurface(COLOR_USER));
        ImGui::ColorEdit4(
            "##SurfUserColor",
            [&] { return settings.surfaceUserColor(); },
            [&](vcl::Color c) { settings.setSurfaceUserColor(c); },
            ImGuiColorEditFlags_NoInputs);
        ImGui::EndDisabled();

        ImGui::Checkbox(
            "Selection",
            [&] { return settings.isSurface(SELECTION); },
            [&](bool vis) { settings.setSurface(SELECTION, vis); });

        ImGui::SameLine();
        ImGui::Text("Selection Color:");
        ImGui::SameLine();
        ImGui::ColorEdit4(
            "##SurfaceSelectionColor",
            [&] { return settings.surfaceSelectionColor(); },
            [&](vcl::Color c) {
                c.alpha() = 128;
                settings.setSurfaceSelectionColor(c);
            },
            ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_NoAlpha);

        ImGui::RowLabel("Backface:");
        ImGui::RadioButton(
            "Single",
            [&] { return settings.isSurface(BACKFACE_SINGLE); },
            [&](bool vis) {
                if (vis)
                    settings.setSurface(BACKFACE_SINGLE);
            });
        ImGui::SameLine();
        ImGui::RadioButton(
            "Double",
            [&] { return settings.isSurface(BACKFACE_DOUBLE); },
            [&](bool vis) {
                if (vis)
                    settings.setSurface(BACKFACE_DOUBLE);
            });
        ImGui::SameLine();
        ImGui::RadioButton(
            "Cull",
            [&] { return settings.isSurface(BACKFACE_CULL); },
            [&](bool vis) {
                if (vis)
                    settings.setSurface(BACKFACE_CULL);
            });

        ImGui::EndDisabled();

        return settings != before;
    }
};

} // namespace vcl::imgui

#endif // VCL_IMGUI_GUI_MESH_RENDER_SETTINGS_FRAME_SURFACE_FRAME_H
