// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_IMGUI_GUI_EDITOR_SETTINGS_FRAMES_SHOW_NORMALS_EDITOR_SETTINGS_FRAME_H
#define VCL_IMGUI_GUI_EDITOR_SETTINGS_FRAMES_SHOW_NORMALS_EDITOR_SETTINGS_FRAME_H

#include "edit_mode_settings_frame.h"

#include "../../imgui_helpers.h"

#include <vclib/render/settings/show_normals_editor_settings.h>

#include <imgui/imgui.h>

namespace vcl::imgui {

/**
 * @brief Reusable ImGui settings frame for `vcl::ShowNormalsEditorSettings`,
 * shared between the toolbar popup and `SettingsDialog`.
 *
 * This is the ImGui counterpart of `vcl::qt::ShowNormalsEditorSettingsFrame`.
 */
class ShowNormalsEditorSettingsFrame
{
public:
    /**
     * @brief Draws the controls for @p settings.
     *
     * @param[in,out] settings: Settings object to edit in place.
     * @param[in] showResetButton: Whether to render the `"Reset to Defaults"`
     * button.
     * @return `true` if any setting was modified.
     */
    static bool draw(
        vcl::ShowNormalsEditorSettings& settings,
        bool                            showResetButton = true)
    {
        bool changed = false;

        if (EditModeSettingsFrame::draw(
                settings.editMode, "##SNEditMode", true, true, 150.0f)) {
            changed = true;
        }

        ImGui::Separator();

        if (ImGui::Checkbox(
                "Show Vertex Normals", &settings.showVertexNormals)) {
            changed = true;
        }
        ImGui::SameLine();
        if (ImGui::ColorEdit4(
                "##SNVertexColor",
                [&] { return settings.vertexNormalColor; },
                [&](vcl::Color c) { settings.vertexNormalColor = c; },
                ImGuiColorEditFlags_NoInputs)) {
            changed = true;
        }

        if (ImGui::Checkbox("Show Face Normals", &settings.showFaceNormals)) {
            changed = true;
        }
        ImGui::SameLine();
        if (ImGui::ColorEdit4(
                "##SNFaceColor",
                [&] { return settings.faceNormalColor; },
                [&](vcl::Color c) { settings.faceNormalColor = c; },
                ImGuiColorEditFlags_NoInputs)) {
            changed = true;
        }

        ImGui::Separator();

        float lengthRatio = settings.normalLengthRatio;
        ImGui::RowLabel("Length Ratio:");
        ImGui::SetNextItemWidth(scaled(150.0f));
        if (ImGui::SliderFloat(
                "##SNLengthRatio", &lengthRatio, 0.0f, 1.0f, "%.2f")) {
            settings.normalLengthRatio = lengthRatio;
            changed                    = true;
        }

        float thickness = settings.thickness;
        ImGui::RowLabel("Lines Width:");
        ImGui::SetNextItemWidth(scaled(150.0f));
        if (ImGui::SliderFloat(
                "##SNThickness", &thickness, 1.0f, 10.0f, "%.1f")) {
            settings.thickness = thickness;
            changed            = true;
        }

        if (showResetButton) {
            ImGui::Separator();
            if (ImGui::Button("Reset to Defaults##SNReset")) {
                settings.resetDefaults();
                changed = true;
            }
        }

        return changed;
    }
};

} // namespace vcl::imgui

#endif // VCL_IMGUI_GUI_EDITOR_SETTINGS_FRAMES_SHOW_NORMALS_EDITOR_SETTINGS_FRAME_H
