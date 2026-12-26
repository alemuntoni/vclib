// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_IMGUI_GUI_SETTINGS_DIALOG_INPUT_BINDINGS_WIDGET_H
#define VCL_IMGUI_GUI_SETTINGS_DIALOG_INPUT_BINDINGS_WIDGET_H

#include "shortcut_button.h"

#include "../../icons_codicons.h"
#include "../../style.h"

#include <vclib/render/input/abstract_input_action_map.h>

#include <imgui/imgui.h>

#include <cstddef>
#include <functional>
#include <map>
#include <string>
#include <vector>

namespace vcl::imgui {

/**
 * @brief Displays and edits all action bindings of a single
 * `vcl::AbstractInputActionMap` inside an ImGui table.
 *
 * User edits are buffered in `mPendingBindings` and only written back to the
 * underlying action map when `applySettings()` is called, so closing
 * `SettingsDialog` with `Cancel` discards uncommitted changes.
 *
 * This is the ImGui counterpart of `vcl::qt::InputBindingsWidget`.
 */
class InputBindingsWidget
{
    std::reference_wrapper<vcl::AbstractInputActionMap> mMap;
    // actionId -> pending input strings, not yet applied to mMap
    std::map<std::string, std::vector<std::string>> mPendingBindings;
    // actionId -> conflict warning tooltip
    std::map<std::string, std::string> mConflicts;

    // Active ShortcutButton listening target (at most one slot at a time)
    std::string    mListeningActionId;
    std::size_t    mListeningSlotIdx   = 0;
    bool           mListeningIsNewSlot = false;
    ShortcutButton mShortcutCapture;

public:
    struct ActionInfo
    {
        std::string id;
        std::string name;
    };

    explicit InputBindingsWidget(
        std::reference_wrapper<vcl::AbstractInputActionMap> map) : mMap(map)
    {
    }

    /**
     * @brief Discards any uncommitted edits and resets listening state.
     */
    void resetPendingFromMap()
    {
        mPendingBindings.clear();
        stopListening();
    }

    /**
     * @brief Populates pending bindings for every action in this map with its
     * registered default inputs.
     */
    void resetToDefaults()
    {
        stopListening();
        for (const auto& action : mMap.get().actions()) {
            mPendingBindings[action.id] = action.defaultInputs;
        }
    }

    /**
     * @brief Commits all pending binding changes to the underlying action map.
     */
    void applySettings()
    {
        stopListening();
        for (const auto& [id, inputStrs] : mPendingBindings) {
            mMap.get().setBindings(id, inputStrs);
        }
    }

    /// Returns the physical input family accepted by this action map.
    vcl::AbstractInputActionMap::InputType inputType() const
    {
        return mMap.get().inputType();
    }

    /// Returns the display name of this action map.
    std::string mapName() const { return mMap.get().mapName(); }

    /// Returns the list of actions exposed by this map.
    std::vector<ActionInfo> getActions() const
    {
        std::vector<ActionInfo> result;
        const auto              actions = mMap.get().actions();
        result.reserve(actions.size());
        for (const auto& a : actions) {
            result.push_back(ActionInfo {a.id, a.name});
        }
        return result;
    }

    /// Returns the effective inputs for @p actionId (pending if edited, live
    /// otherwise).
    std::vector<std::string> currentInputs(const std::string& actionId) const
    {
        if (auto it = mPendingBindings.find(actionId);
            it != mPendingBindings.end()) {
            return it->second;
        }

        for (const auto& a : mMap.get().actions()) {
            if (a.id == actionId) {
                return a.inputs;
            }
        }
        return {};
    }

    /// Sets or clears the conflict indicator and tooltip for @p actionId.
    void setConflict(
        const std::string& actionId,
        bool               hasConflict,
        const std::string& tooltip = "")
    {
        if (hasConflict) {
            mConflicts[actionId] = tooltip;
        }
        else {
            mConflicts.erase(actionId);
        }
    }

    /// Clears all conflict warnings in this widget.
    void clearAllConflicts() { mConflicts.clear(); }

    /// Returns `true` if a shortcut slot in this widget is currently capturing
    /// input.
    bool isListening() const { return mShortcutCapture.isListening(); }

    /**
     * @brief Draws the bindings table and `"Reset Map Defaults"` button.
     *
     * @return `true` if any pending binding changed during this frame (so the
     * parent `ShortcutsSettingsTab` should re-run conflict detection).
     */
    bool draw()
    {
        bool changed = false;

        const auto actions   = mMap.get().actions();
        const auto inputKind = mMap.get().inputType();

        static constexpr ImGuiTableFlags TABLE_FLAGS =
            ImGuiTableFlags_BordersInnerH | ImGuiTableFlags_RowBg |
            ImGuiTableFlags_SizingStretchProp;

        if (ImGui::BeginTable("##BindingsTable", 2, TABLE_FLAGS)) {
            ImGui::TableSetupColumn(
                "Action", ImGuiTableColumnFlags_WidthStretch, 0.42f);
            ImGui::TableSetupColumn(
                "Binding", ImGuiTableColumnFlags_WidthStretch, 0.58f);
            ImGui::TableHeadersRow();

            for (const auto& action : actions) {
                const std::string& actionId = action.id;

                ImGui::TableNextRow();
                ImGui::PushID(actionId.c_str());

                // Column 0: Action display name
                ImGui::TableSetColumnIndex(0);
                ImGui::AlignTextToFramePadding();
                ImGui::TextUnformatted(action.name.c_str());

                // Column 1: Conflict badge + shortcut chips + add button
                ImGui::TableSetColumnIndex(1);

                if (auto cit = mConflicts.find(actionId);
                    cit != mConflicts.end()) {
                    ImGui::AlignTextToFramePadding();
                    ImGui::TextColored(
                        ImVec4(0.95f, 0.75f, 0.20f, 1.0f),
                        "%s",
                        ICON_CI_WARNING);
                    if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayShort) &&
                        !cit->second.empty()) {
                        ImGui::BeginTooltip();
                        ImGui::TextUnformatted(cit->second.c_str());
                        ImGui::EndTooltip();
                    }
                    ImGui::SameLine();
                }

                const std::vector<std::string> inputs = currentInputs(actionId);
                std::size_t removeIdx                 = inputs.size();

                for (std::size_t j = 0; j < inputs.size(); ++j) {
                    if (j > 0) {
                        ImGui::SameLine(0.0f, scaled(6.0f));
                    }

                    ImGui::PushID(static_cast<int>(j));

                    const bool isThisListening =
                        mShortcutCapture.isListening() &&
                        mListeningActionId == actionId &&
                        mListeningSlotIdx == j;

                    if (isThisListening) {
                        std::string captured;
                        const auto  res = mShortcutCapture.draw(
                            "##Shortcut", inputs[j], inputKind, captured);
                        if (res == ShortcutButton::Result::CAPTURED) {
                            auto& vec = ensurePendingEntry(actionId, inputs);
                            if (j < vec.size()) {
                                vec[j] = captured;
                            }
                            mListeningActionId.clear();
                            mListeningIsNewSlot = false;
                            changed             = true;
                        }
                        else if (res == ShortcutButton::Result::CANCELLED) {
                            if (mListeningIsNewSlot) {
                                removeIdx = j;
                            }
                            mListeningActionId.clear();
                            mListeningIsNewSlot = false;
                        }
                    }
                    else {
                        const std::string btnLabel =
                            (inputs[j].empty() ? std::string("None") :
                                                 inputs[j]) +
                            "##Shortcut";
                        if (ImGui::Button(btnLabel.c_str())) {
                            // Cancel any previous unfinished new slot first.
                            discardPendingNewSlotIfNeeded();
                            mListeningActionId  = actionId;
                            mListeningSlotIdx   = j;
                            mListeningIsNewSlot = false;
                            mShortcutCapture.startListening(inputKind);
                        }
                        if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayShort))
                            ImGui::SetTooltip("Click to reassign shortcut");
                    }

                    ImGui::SameLine(0.0f, scaled(2.0f));
                    ImGui::PushStyleColor(
                        ImGuiCol_Text, ImVec4(0.90f, 0.35f, 0.35f, 1.0f));
                    if (ImGui::SmallButton(ICON_CI_CLOSE "##Unbind")) {
                        removeIdx = j;
                    }
                    ImGui::PopStyleColor();
                    if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayShort))
                        ImGui::SetTooltip("Unbind this shortcut");

                    ImGui::PopID();
                }

                if (removeIdx < inputs.size()) {
                    if (mListeningActionId == actionId &&
                        mListeningSlotIdx == removeIdx) {
                        stopListening();
                    }
                    else if (
                        mListeningActionId == actionId &&
                        mListeningSlotIdx > removeIdx) {
                        --mListeningSlotIdx;
                    }
                    auto& vec = ensurePendingEntry(actionId, inputs);
                    if (removeIdx < vec.size()) {
                        vec.erase(
                            vec.begin() + static_cast<std::ptrdiff_t>(removeIdx));
                        changed = true;
                    }
                }

                if (!inputs.empty()) {
                    ImGui::SameLine(0.0f, scaled(6.0f));
                }
                ImGui::PushStyleColor(
                    ImGuiCol_Text, ImVec4(0.35f, 0.85f, 0.45f, 1.0f));
                if (ImGui::SmallButton(ICON_CI_ADD "##AddShortcut")) {
                    discardPendingNewSlotIfNeeded();
                    auto& vec = ensurePendingEntry(actionId, inputs);
                    vec.emplace_back("");
                    mListeningActionId  = actionId;
                    mListeningSlotIdx   = vec.size() - 1;
                    mListeningIsNewSlot = true;
                    mShortcutCapture.startListening(inputKind);
                }
                ImGui::PopStyleColor();
                if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayShort))
                    ImGui::SetTooltip("Add shortcut");

                ImGui::PopID();
            }

            ImGui::EndTable();
        }

        // Right-aligned "Reset Map Defaults" button
        const char* resetLabel = "Reset Map Defaults";
        const float btnW       = ImGui::CalcTextSize(resetLabel).x +
                           ImGui::GetStyle().FramePadding.x * 2.0f;
        const float curX   = ImGui::GetCursorPosX();
        const float rightX = curX + ImGui::GetContentRegionAvail().x - btnW;
        if (rightX > curX) {
            ImGui::SetCursorPosX(rightX);
        }
        if (ImGui::Button(resetLabel)) {
            resetToDefaults();
            changed = true;
        }

        return changed;
    }

private:
    std::vector<std::string>& ensurePendingEntry(
        const std::string&              actionId,
        const std::vector<std::string>& fallback)
    {
        auto [it, inserted] = mPendingBindings.try_emplace(actionId, fallback);
        return it->second;
    }

    void stopListening()
    {
        mShortcutCapture.cancelListening();
        mListeningActionId.clear();
        mListeningSlotIdx   = 0;
        mListeningIsNewSlot = false;
    }

    void discardPendingNewSlotIfNeeded()
    {
        if (mShortcutCapture.isListening() && mListeningIsNewSlot &&
            !mListeningActionId.empty()) {
            if (auto it = mPendingBindings.find(mListeningActionId);
                it != mPendingBindings.end() &&
                mListeningSlotIdx < it->second.size() &&
                it->second[mListeningSlotIdx].empty()) {
                it->second.erase(
                    it->second.begin() +
                    static_cast<std::ptrdiff_t>(mListeningSlotIdx));
            }
        }
        stopListening();
    }
};

} // namespace vcl::imgui

#endif // VCL_IMGUI_GUI_SETTINGS_DIALOG_INPUT_BINDINGS_WIDGET_H
