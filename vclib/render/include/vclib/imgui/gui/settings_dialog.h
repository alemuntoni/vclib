// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_IMGUI_GUI_SETTINGS_DIALOG_H
#define VCL_IMGUI_GUI_SETTINGS_DIALOG_H

#include "../style.h"
#include "settings_dialog/settings_dialog_data.h"

#include <vclib/render/settings/render_settings_io.h>

#include <imgui/imgui.h>

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cfloat>
#include <functional>
#include <string>
#include <vector>

namespace vcl::imgui {

/**
 * @brief Modal ImGui dialog for configuring application-wide viewer, mesh
 * render defaults, editor, and shortcut settings, with optional persistence to
 * `render_settings.json`.
 *
 * This is the ImGui counterpart of `vcl::qt::SettingsDialog`.
 */
class SettingsDialog
{
    const SettingsDialogData* mData = nullptr;
    std::string               mSettingsFilePath;

    std::function<void()>                   mOnApplied;
    std::function<void(const std::string&)> mOnSaveError;

    bool        mPendingOpen      = false;
    bool        mSaveAsDefault    = false;
    std::size_t mSelectedCategory = 0;
    std::string mStatusError;

public:
    SettingsDialog() = default;

    /**
     * @brief Sets a callback invoked right after settings are applied (via
     * `Apply` or `OK`).
     */
    void setOnAppliedCallback(std::function<void()> callback)
    {
        mOnApplied = std::move(callback);
    }

    /**
     * @brief Sets a callback invoked if saving defaults to disk fails.
     */
    void setOnSaveErrorCallback(
        std::function<void(const std::string&)> callback)
    {
        mOnSaveError = std::move(callback);
    }

    /**
     * @brief Schedules the Settings modal to open on the next overlay draw,
     * snapshotting all registered tabs via `SettingsDialogTab::onOpen()`.
     *
     * @param[in] data: Tab registry (must outlive the open dialog).
     * @param[in] settingsFilePath: Path to `render_settings.json` used when
     * `"Save as default"` is checked.
     */
    void open(
        const SettingsDialogData& data,
        const std::string&        settingsFilePath)
    {
        mData             = &data;
        mSettingsFilePath = settingsFilePath;
        mStatusError.clear();
        mSelectedCategory = 0;

        for (const auto& tab : mData->tabs()) {
            tab->onOpen();
        }

        mPendingOpen = true;
    }

    /**
     * @brief Draws the modal Settings dialog when open. Should be called from
     * the host window's overlay callback.
     *
     * @param[in] nestedOverlay: Optional callback invoked inside the modal's
     * popup stack (before `ImGui::EndPopup()`) so child modals such as
     * `FileDialogFallbackModal` can open above Settings without dismissing it.
     */
    void draw(const std::function<void()>& nestedOverlay = {})
    {
        static constexpr const char* POPUP_ID = "Settings###VCLibSettingsDlg";

        if (mPendingOpen) {
            ImGui::OpenPopup(POPUP_ID);
            mPendingOpen = false;
        }

        const ImVec2 center = ImGui::GetMainViewport()->GetCenter();
        ImGui::SetNextWindowPos(
            center, ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
        ImGui::SetNextWindowSize(
            scaled(ImVec2(760.0f, 520.0f)), ImGuiCond_Appearing);
        ImGui::SetNextWindowSizeConstraints(
            scaled(ImVec2(540.0f, 360.0f)), ImVec2(FLT_MAX, FLT_MAX));

        bool openFlag = true;
        if (!ImGui::BeginPopupModal(
                POPUP_ID, &openFlag, ImGuiWindowFlags_NoCollapse)) {
            return;
        }

        if (!mData) {
            ImGui::TextDisabled("No settings available.");
            ImGui::EndPopup();
            return;
        }

        // Collect unique categories in insertion order.
        std::vector<std::string> categories;
        for (const auto& tab : mData->tabs()) {
            const std::string cat = tab->category();
            if (std::find(categories.begin(), categories.end(), cat) ==
                categories.end()) {
                categories.push_back(cat);
            }
        }

        if (mSelectedCategory >= categories.size()) {
            mSelectedCategory = 0;
        }

        const float errorHeight =
            mStatusError.empty() ?
                0.0f :
                (ImGui::GetTextLineHeightWithSpacing() +
                 ImGui::GetStyle().ItemSpacing.y);
        const float footerHeight =
            ImGui::GetFrameHeightWithSpacing() +
            ImGui::GetStyle().ItemSpacing.y * 2.0f + errorHeight;
        const float contentHeight =
            std::max(scaled(180.0f), ImGui::GetContentRegionAvail().y - footerHeight);

        // Left sidebar: categories
        if (ImGui::BeginChild(
                "##SettingsCategories",
                ImVec2(scaled(180.0f), contentHeight),
                ImGuiChildFlags_Borders)) {
            for (std::size_t i = 0; i < categories.size(); ++i) {
                const bool selected = (i == mSelectedCategory);
                if (ImGui::Selectable(categories[i].c_str(), selected)) {
                    mSelectedCategory = i;
                }
            }
        }
        ImGui::EndChild();

        ImGui::SameLine();

        // Right content pane: tabs for the selected category
        if (ImGui::BeginChild(
                "##SettingsContent",
                ImVec2(0.0f, contentHeight),
                ImGuiChildFlags_Borders)) {
            if (!categories.empty()) {
                const std::string& activeCat = categories[mSelectedCategory];
                ImGui::PushID(activeCat.c_str());

                if (ImGui::BeginTabBar("##CategoryTabs")) {
                    for (const auto& tab : mData->tabs()) {
                        if (tab->category() != activeCat)
                            continue;

                        const std::string tabLabel = tab->name();
                        if (ImGui::BeginTabItem(tabLabel.c_str())) {
                            ImGui::Spacing();
                            ImGui::PushID(tabLabel.c_str());
                            tab->draw();
                            ImGui::PopID();
                            ImGui::EndTabItem();
                        }
                    }
                    ImGui::EndTabBar();
                }

                ImGui::PopID();
            }
            else {
                ImGui::TextDisabled("No settings tabs registered.");
            }
        }
        ImGui::EndChild();

        ImGui::Separator();

        if (!mStatusError.empty()) {
            ImGui::TextColored(
                ImVec4(0.95f, 0.35f, 0.35f, 1.0f), "%s", mStatusError.c_str());
        }

        // Footer left: Save as default + Reset All Defaults
        ImGui::Checkbox("Save as default", &mSaveAsDefault);
        ImGui::SameLine();
        if (ImGui::Button("Reset All Defaults")) {
            for (const auto& tab : mData->tabs()) {
                tab->resetToDefaults();
            }
        }

        // Footer right: OK / Apply / Cancel
        const float btnW    = scaled(84.0f);
        const float spacing = ImGui::GetStyle().ItemSpacing.x;
        const float groupW  = btnW * 3.0f + spacing * 2.0f;
        ImGui::SameLine();
        const float curX      = ImGui::GetCursorPosX();
        const float rightPosX = curX + ImGui::GetContentRegionAvail().x - groupW;
        if (rightPosX > curX + spacing) {
            ImGui::SetCursorPosX(rightPosX);
        }

        bool closed = !openFlag;
        if (ImGui::Button("OK", ImVec2(btnW, 0.0f))) {
            applyAndMaybeSave();
            ImGui::CloseCurrentPopup();
            closed = true;
        }
        ImGui::SameLine();
        if (ImGui::Button("Apply", ImVec2(btnW, 0.0f))) {
            applyAndMaybeSave();
        }
        ImGui::SameLine();
        if (ImGui::Button("Cancel", ImVec2(btnW, 0.0f))) {
            ImGui::CloseCurrentPopup();
            closed = true;
        }

        if (!closed && nestedOverlay) {
            nestedOverlay();
        }

        ImGui::EndPopup();
    }

private:
    void applyAndMaybeSave()
    {
        if (!mData)
            return;

        mStatusError.clear();

        // Apply non-shortcuts tabs first so their snapshots do not overwrite
        // newly configured shortcuts.
        for (const auto& tab : mData->tabs()) {
            if (tab->category() != "Shortcuts") {
                tab->applySettings();
            }
        }
        for (const auto& tab : mData->tabs()) {
            if (tab->category() == "Shortcuts") {
                tab->applySettings();
            }
        }

        if (mOnApplied) {
            mOnApplied();
        }

        if (mSaveAsDefault) {
            nlohmann::json j = vcl::loadRenderSettingsJson(mSettingsFilePath);

            // Save non-shortcuts tabs first, then shortcuts last so edited
            // shortcuts take precedence inside "Viewer" and "Editors".
            for (const auto& tab : mData->tabs()) {
                if (tab->category() == "Shortcuts")
                    continue;

                if (tab->category() == "Editors") {
                    tab->saveSettings(j["Editors"]);
                }
                else if (tab->category() == "Viewer") {
                    tab->saveSettings(j["Viewer"]);
                }
                else {
                    tab->saveSettings(j);
                }
            }
            for (const auto& tab : mData->tabs()) {
                if (tab->category() == "Shortcuts") {
                    tab->saveSettings(j);
                }
            }

            if (!vcl::saveRenderSettingsJson(j, mSettingsFilePath)) {
                mStatusError = "Failed to save default settings to file: " +
                               mSettingsFilePath;
                if (mOnSaveError) {
                    mOnSaveError(mStatusError);
                }
            }
        }
    }
};

} // namespace vcl::imgui

#endif // VCL_IMGUI_GUI_SETTINGS_DIALOG_H
