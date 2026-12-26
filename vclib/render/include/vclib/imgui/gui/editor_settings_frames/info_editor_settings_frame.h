// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_IMGUI_GUI_EDITOR_SETTINGS_FRAMES_INFO_EDITOR_SETTINGS_FRAME_H
#define VCL_IMGUI_GUI_EDITOR_SETTINGS_FRAMES_INFO_EDITOR_SETTINGS_FRAME_H

#include "../../imgui_helpers.h"

#include <vclib/render/settings/info_editor_settings.h>

#include <imgui/imgui.h>

namespace vcl::imgui {

/**
 * @brief Reusable ImGui settings frame for `vcl::InfoEditorSettings`, shared
 * between the toolbar popup and `SettingsDialog`.
 *
 * This is the ImGui counterpart of `vcl::qt::InfoEditorSettingsFrame`.
 */
class InfoEditorSettingsFrame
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
        vcl::InfoEditorSettings& settings,
        bool                     showResetButton = true)
    {
        bool changed = false;

        float thickness = settings.thickness;
        ImGui::RowLabel("Highlight Width:");
        ImGui::SetNextItemWidth(scaled(140.0f));
        if (ImGui::SliderFloat(
                "##InfoThickness", &thickness, 1.0f, 10.0f, "%.1f")) {
            settings.thickness = thickness;
            changed            = true;
        }

        ImGui::RowLabel("Highlight Color:");
        if (ImGui::ColorEdit4(
                "##InfoColor",
                [&] { return settings.color; },
                [&](vcl::Color c) { settings.color = c; },
                ImGuiColorEditFlags_NoInputs)) {
            changed = true;
        }

        int textSize = settings.textSize;
        ImGui::RowLabel("Text Size:");
        ImGui::SetNextItemWidth(scaled(140.0f));
        if (ImGui::SliderInt("##InfoTextSize", &textSize, 5, 100)) {
            settings.textSize = textSize;
            changed           = true;
        }

        ImGui::RowLabel("Text Color:");
        if (ImGui::ColorEdit4(
                "##InfoTextColor",
                [&] { return settings.textColor; },
                [&](vcl::Color c) { settings.textColor = c; },
                ImGuiColorEditFlags_NoInputs)) {
            changed = true;
        }

        if (showResetButton) {
            ImGui::Separator();
            if (ImGui::Button("Reset to Defaults##InfoReset")) {
                settings.resetDefaults();
                changed = true;
            }
        }

        return changed;
    }
};

} // namespace vcl::imgui

#endif // VCL_IMGUI_GUI_EDITOR_SETTINGS_FRAMES_INFO_EDITOR_SETTINGS_FRAME_H
