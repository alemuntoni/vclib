// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_IMGUI_GUI_EDITOR_SETTINGS_FRAMES_EDIT_MODE_SETTINGS_FRAME_H
#define VCL_IMGUI_GUI_EDITOR_SETTINGS_FRAMES_EDIT_MODE_SETTINGS_FRAME_H

#include "../../imgui_helpers.h"

#include <vclib/render/settings/editor_settings.h>

#include <imgui/imgui.h>

namespace vcl::imgui {

/**
 * @brief Reusable ImGui control for editing `vcl::EditorSettings::EditMode`.
 *
 * This is the ImGui counterpart of `vcl::qt::EditModeSettingsFrame`.
 */
class EditModeSettingsFrame
{
public:
    /**
     * @brief Draws the `"Apply to:"` combo box for @p editMode.
     *
     * @param[in,out] editMode: Edit mode to inspect and update.
     * @param[in] id: Unique ImGui widget ID (e.g. `"##BBEditMode"`).
     * @param[in] allowNone: Whether `EditMode::NONE` is selectable.
     * @param[in] allowAllObjects: Whether `EditMode::ALL_OBJECTS` is
     * selectable.
     * @param[in] widthPx: Logical combo box width in pixels.
     * @return `true` if @p editMode was changed.
     */
    static bool draw(
        vcl::EditorSettings::EditMode& editMode,
        const char*                    id              = "##EditMode",
        bool                           allowNone       = true,
        bool                           allowAllObjects = true,
        float                          widthPx         = 140.0f)
    {
        using enum vcl::EditorSettings::EditMode;

        static constexpr const char* EDIT_MODE_NAMES[] = {
            "None", "Selected Object", "Visible Objects", "All Objects"};

        const int currentMode = vcl::toUnderlying(editMode);
        const char* preview   = (currentMode >= 0 &&
                               currentMode < IM_ARRAYSIZE(EDIT_MODE_NAMES)) ?
                                    EDIT_MODE_NAMES[currentMode] :
                                    "";

        bool changed = false;

        ImGui::RowLabel("Apply to:");
        ImGui::SetNextItemWidth(scaled(widthPx));
        if (ImGui::BeginCombo(id, preview)) {
            for (int n = 0; n < IM_ARRAYSIZE(EDIT_MODE_NAMES); ++n) {
                const bool selected = (n == currentMode);
                const bool disabled =
                    (n == vcl::toUnderlying(NONE) && !allowNone) ||
                    (n == vcl::toUnderlying(ALL_OBJECTS) && !allowAllObjects);

                if (disabled)
                    ImGui::BeginDisabled();

                if (ImGui::Selectable(EDIT_MODE_NAMES[n], selected)) {
                    editMode = static_cast<vcl::EditorSettings::EditMode>(n);
                    changed  = true;
                }

                if (disabled)
                    ImGui::EndDisabled();

                if (selected)
                    ImGui::SetItemDefaultFocus();
            }
            ImGui::EndCombo();
        }

        return changed;
    }
};

} // namespace vcl::imgui

#endif // VCL_IMGUI_GUI_EDITOR_SETTINGS_FRAMES_EDIT_MODE_SETTINGS_FRAME_H
