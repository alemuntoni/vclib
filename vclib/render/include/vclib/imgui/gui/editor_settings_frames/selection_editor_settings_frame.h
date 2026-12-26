// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_IMGUI_GUI_EDITOR_SETTINGS_FRAMES_SELECTION_EDITOR_SETTINGS_FRAME_H
#define VCL_IMGUI_GUI_EDITOR_SETTINGS_FRAMES_SELECTION_EDITOR_SETTINGS_FRAME_H

#include "edit_mode_settings_frame.h"

#include "../../imgui_helpers.h"

#include <vclib/render/settings/selection_editor_settings.h>

#include <imgui/imgui.h>

namespace vcl::imgui {

/**
 * @brief Reusable ImGui settings frame for `vcl::SelectionEditorSettings`,
 * shared between the toolbar popup and `SettingsDialog`.
 *
 * This is the ImGui counterpart of `vcl::qt::SelectionEditorSettingsFrame`.
 */
class SelectionEditorSettingsFrame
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
        vcl::SelectionEditorSettings& settings,
        bool                          showResetButton = true)
    {
        bool changed = false;

        if (EditModeSettingsFrame::draw(
                settings.editMode,
                "##SelEditMode",
                /*allowNone=*/false,
                /*allowAllObjects=*/false)) {
            changed = true;
        }

        if (ImGui::Checkbox("Only Visible Faces", &settings.onlyVisible)) {
            changed = true;
        }

        if (showResetButton) {
            ImGui::Separator();
            if (ImGui::Button("Reset to Defaults##SelReset")) {
                settings.resetDefaults();
                changed = true;
            }
        }

        return changed;
    }
};

} // namespace vcl::imgui

#endif // VCL_IMGUI_GUI_EDITOR_SETTINGS_FRAMES_SELECTION_EDITOR_SETTINGS_FRAME_H
