// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_IMGUI_GUI_SETTINGS_DIALOG_SETTINGS_DIALOG_TAB_H
#define VCL_IMGUI_GUI_SETTINGS_DIALOG_SETTINGS_DIALOG_TAB_H

#include <nlohmann/json.hpp>

#include <string>

namespace vcl::imgui {

/**
 * @brief Polymorphic interface for a single settings tab inside
 * `vcl::imgui::SettingsDialog`.
 *
 * This is the ImGui counterpart of `vcl::qt::SettingsDialogTab`.
 */
class SettingsDialogTab
{
public:
    virtual ~SettingsDialogTab() = default;

    /**
     * @brief Returns the category name under which this tab is grouped in the
     * left sidebar (e.g., `"Viewer"`, `"Editors"`, `"Mesh Render Defaults"`,
     * `"Shortcuts"`).
     */
    virtual std::string category() const = 0;

    /**
     * @brief Returns the display name of this tab within its category (e.g.,
     * `"General"`, `"Bounding Box"`, `"Surface"`, `"Key Bindings"`).
     */
    virtual std::string name() const = 0;

    /**
     * @brief Called whenever `SettingsDialog` opens so the tab can snapshot
     * current live settings into its temporary editing buffer.
     */
    virtual void onOpen() = 0;

    /**
     * @brief Draws the ImGui UI controls for this tab.
     */
    virtual void draw() = 0;

    /**
     * @brief Resets this tab's temporary buffer to its default values (called
     * by the dialog's `"Reset All Defaults"` button).
     */
    virtual void resetToDefaults() = 0;

    /**
     * @brief Commits the temporary buffer to the live viewer / editor /
     * defaults.
     */
    virtual void applySettings() = 0;

    /**
     * @brief Serializes this tab's temporary buffer into the provided JSON
     * section.
     *
     * @param[out] j: Target JSON object/section.
     */
    virtual void saveSettings(nlohmann::json& j) const = 0;
};

} // namespace vcl::imgui

#endif // VCL_IMGUI_GUI_SETTINGS_DIALOG_SETTINGS_DIALOG_TAB_H
