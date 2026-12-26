// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_IMGUI_GUI_SETTINGS_DIALOG_SHORTCUTS_SETTINGS_TAB_H
#define VCL_IMGUI_GUI_SETTINGS_DIALOG_SHORTCUTS_SETTINGS_TAB_H

#include "input_bindings_widget.h"
#include "settings_dialog_tab.h"

#include <vclib/render/input/action_map_group.h>
#include <vclib/render/input/shortcut_conflicts.h>

#include <imgui/imgui.h>

#include <algorithm>
#include <cstddef>
#include <functional>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace vcl::imgui {

/**
 * @brief `SettingsDialogTab` allowing the user to inspect, customize, and
 * validate all keyboard, mouse, and scroll shortcuts exposed by the viewer and
 * its registered editors.
 *
 * Uses `vcl::findShortcutConflicts()` (shared with `vcl::qt`) to highlight
 * conflicting bindings within the same `ActionMapGroup` and input family.
 *
 * This is the ImGui counterpart of `vcl::qt::ShortcutsSettingsTab`.
 */
class ShortcutsSettingsTab : public SettingsDialogTab
{
    struct MapWidgetEntry
    {
        std::unique_ptr<InputBindingsWidget> widget;
        std::string                          groupName;
    };

    std::function<std::vector<vcl::ActionMapGroup>()> mProvider;
    std::vector<MapWidgetEntry>                       mWidgets;
    std::vector<std::string>                          mGroupOrder;

public:
    explicit ShortcutsSettingsTab(
        std::function<std::vector<vcl::ActionMapGroup>()> provider) :
            mProvider(std::move(provider))
    {
    }

    std::string category() const override { return "Shortcuts"; }

    std::string name() const override { return "Key Bindings"; }

    void onOpen() override
    {
        mWidgets.clear();
        mGroupOrder.clear();

        if (!mProvider)
            return;

        const auto groups = mProvider();
        for (const auto& group : groups) {
            if (std::find(
                    mGroupOrder.begin(), mGroupOrder.end(), group.name) ==
                mGroupOrder.end()) {
                mGroupOrder.push_back(group.name);
            }
            for (const auto& mapRef : group.maps) {
                mWidgets.push_back(MapWidgetEntry {
                    std::make_unique<InputBindingsWidget>(mapRef), group.name});
            }
        }

        checkConflicts();
    }

    void draw() override
    {
        ImGui::PushStyleColor(
            ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
        ImGui::TextWrapped(
            "Note: Editor shortcuts are only active when the editor is "
            "enabled. If a conflict occurs, active editors override the base "
            "Viewer shortcuts.");
        ImGui::PopStyleColor();
        ImGui::Spacing();

        if (mWidgets.empty()) {
            ImGui::TextDisabled("No shortcuts available.");
            return;
        }

        bool anyChanged = false;

        for (const std::string& groupName : mGroupOrder) {
            ImGui::SeparatorText(groupName.c_str());
            ImGui::PushID(groupName.c_str());

            for (std::size_t idx = 0; idx < mWidgets.size(); ++idx) {
                auto& entry = mWidgets[idx];
                if (entry.groupName != groupName || !entry.widget)
                    continue;

                ImGui::PushID(static_cast<int>(idx));
                const std::string headerLabel = entry.widget->mapName();
                if (ImGui::CollapsingHeader(
                        headerLabel.c_str(), ImGuiTreeNodeFlags_DefaultOpen)) {
                    if (entry.widget->draw()) {
                        anyChanged = true;
                    }
                    ImGui::Spacing();
                }
                ImGui::PopID();
            }

            ImGui::PopID();
            ImGui::Spacing();
        }

        if (anyChanged) {
            checkConflicts();
        }
    }

    void resetToDefaults() override
    {
        for (auto& entry : mWidgets) {
            if (entry.widget) {
                entry.widget->resetToDefaults();
            }
        }
        checkConflicts();
    }

    void applySettings() override
    {
        for (auto& entry : mWidgets) {
            if (entry.widget) {
                entry.widget->applySettings();
            }
        }
    }

    void saveSettings(nlohmann::json& j) const override
    {
        if (!mProvider)
            return;

        const auto groups = mProvider();
        for (const auto& group : groups) {
            if (group.name == "Viewer") {
                for (const auto& mapRef : group.maps) {
                    mapRef.get().saveSettings(j["Viewer"]);
                }
            }
            else {
                for (const auto& mapRef : group.maps) {
                    mapRef.get().saveSettings(j["Editors"]);
                }
            }
        }
    }

private:
    void checkConflicts()
    {
        for (auto& entry : mWidgets) {
            if (entry.widget) {
                entry.widget->clearAllConflicts();
            }
        }

        std::vector<vcl::ShortcutBindingEntry> entries;
        for (std::size_t idx = 0; idx < mWidgets.size(); ++idx) {
            const auto& entry = mWidgets[idx];
            if (!entry.widget)
                continue;

            const auto        inputType = entry.widget->inputType();
            const std::string mapName   = entry.widget->mapName();
            for (const auto& action : entry.widget->getActions()) {
                entries.push_back(vcl::ShortcutBindingEntry {
                    idx,
                    entry.groupName,
                    inputType,
                    mapName,
                    action.id,
                    action.name,
                    entry.widget->currentInputs(action.id)});
            }
        }

        const auto conflicts = vcl::findShortcutConflicts(entries);
        for (const auto& [key, tooltip] : conflicts) {
            if (key.mapIndex < mWidgets.size() &&
                mWidgets[key.mapIndex].widget) {
                mWidgets[key.mapIndex].widget->setConflict(
                    key.actionId, true, tooltip);
            }
        }
    }
};

} // namespace vcl::imgui

#endif // VCL_IMGUI_GUI_SETTINGS_DIALOG_SHORTCUTS_SETTINGS_TAB_H
