// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_IMGUI_GUI_SETTINGS_DIALOG_SETTINGS_DIALOG_DATA_H
#define VCL_IMGUI_GUI_SETTINGS_DIALOG_SETTINGS_DIALOG_DATA_H

#include "settings_dialog_tab.h"

#include <memory>
#include <utility>
#include <vector>

namespace vcl::imgui {

/**
 * @brief Holds the ordered collection of `SettingsDialogTab` instances
 * displayed by `vcl::imgui::SettingsDialog`.
 *
 * This is the ImGui counterpart of `vcl::qt::SettingsDialogData`.
 */
class SettingsDialogData
{
    std::vector<std::shared_ptr<SettingsDialogTab>> mTabs;

public:
    SettingsDialogData() = default;

    /**
     * @brief Appends a settings tab (null pointers are ignored).
     */
    void addTab(std::shared_ptr<SettingsDialogTab> tab)
    {
        if (tab) {
            mTabs.push_back(std::move(tab));
        }
    }

    /**
     * @brief Returns all registered settings tabs in insertion order.
     */
    const std::vector<std::shared_ptr<SettingsDialogTab>>& tabs() const
    {
        return mTabs;
    }
};

} // namespace vcl::imgui

#endif // VCL_IMGUI_GUI_SETTINGS_DIALOG_SETTINGS_DIALOG_DATA_H
