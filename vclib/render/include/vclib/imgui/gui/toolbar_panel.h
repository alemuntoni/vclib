// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_IMGUI_GUI_TOOLBAR_PANEL_H
#define VCL_IMGUI_GUI_TOOLBAR_PANEL_H

#include "../icons.h"
#include "../icons_codicons.h"
#include "../imgui_helpers.h"
#include "editor_frame.h"

#include <imgui/imgui.h>

#include <algorithm>
#include <functional>
#include <memory>
#include <vector>

namespace vcl::imgui {

/**
 * @brief Dockable ImGui toolbar panel containing common viewer toggles (Axis,
 * Trackball, Not Editing), registered EditorFrameImgui controls, and an
 * optional right/bottom-aligned Settings button.
 *
 * Adapts automatically to horizontal (top/bottom dock) or vertical (left/right
 * dock) orientation based on the available content region.
 */
class ToolbarPanel
{
    std::vector<std::shared_ptr<EditorFrameImgui>> mEditorFrames;
    std::function<void()>                          mOnSettingsClicked;

public:
    ToolbarPanel() = default;

    /**
     * @brief Sets a callback invoked when the toolbar's Settings button is
     * clicked. If unset, the Settings button is hidden.
     */
    void setOnSettingsClickedCallback(std::function<void()> callback)
    {
        mOnSettingsClicked = std::move(callback);
    }

    /**
     * @brief Appends an editor toolbar frame to be rendered after the built-in
     * viewer toggles. Null pointers are ignored.
     */
    void addEditorFrame(std::shared_ptr<EditorFrameImgui> frame)
    {
        if (frame) {
            mEditorFrames.push_back(std::move(frame));
        }
    }

    /// Removes all registered editor toolbar frames.
    void clearEditorFrames() { mEditorFrames.clear(); }

    /// Returns the registered editor toolbar frames in display order.
    const std::vector<std::shared_ptr<EditorFrameImgui>>& editorFrames() const
    {
        return mEditorFrames;
    }

    /**
     * @brief Draws the toolbar inside the current ImGui window.
     *
     * @tparam ViewerAppT A viewer/widget exposing axis, trackball, and editor
     * event toggles (e.g. `vcl::imgui::ViewerWidget`).
     * @param[in,out] viewer: Target viewer whose visibility/editor flags are
     * toggled.
     */
    template<typename ViewerAppT>
    void draw(ViewerAppT& viewer)
    {
        // Choose horizontal layout for wide strips (top/bottom) and vertical
        // layout for tall sidebars (left/right).
        const ImVec2 avail      = ImGui::GetContentRegionAvail();
        const bool   horizontal = (avail.x >= avail.y);

        auto nextItem = [&](float spacing = 4.0f) {
            if (horizontal) {
                ImGui::SameLine(0.0f, scaled(spacing));
            }
        };

        // Axis toggle
        const bool axisActive = viewer.isAxisVisible();
        if (ImGui::ToolbarIconToggleButton(
                "##Axis", Icon::SHOW_AXIS, axisActive)) {
            viewer.toggleAxisVisibility();
            viewer.update();
        }
        if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayShort))
            ImGui::SetTooltip("Show Axis");

        nextItem();

        // Trackball toggle
        const bool trackballActive = viewer.isTrackBallVisible();
        if (ImGui::ToolbarIconToggleButton(
                "##Trackball", Icon::TRACKBALL, trackballActive)) {
            viewer.toggleTrackBallVisibility();
            viewer.update();
        }
        if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayShort))
            ImGui::SetTooltip("Show Trackball");

        nextItem(8.0f);

        // Not editing toggle
        const bool notEditing = !viewer.isEditorsEventsEnabled();
        if (ImGui::ToolbarIconToggleButton(
                "##NotEditing", Icon::NOT_EDITING, notEditing)) {
            viewer.toggleEditorsEventsEnabled();
            viewer.update();
        }
        if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayShort))
            ImGui::SetTooltip("Not Editing Mode");

        // Registered editor frames: wrap each in BeginGroup/EndGroup so its
        // internal SameLine() controls (e.g. toggle + settings chevron) stay
        // together in both horizontal and vertical toolbar orientations.
        for (auto& frame : mEditorFrames) {
            nextItem(6.0f);
            ImGui::BeginGroup();
            frame->draw();
            ImGui::EndGroup();
        }

        if (mOnSettingsClicked) {
            const float btnPx = scaled(28.0f);
            if (horizontal) {
                ImGui::SameLine(0.0f, scaled(6.0f));
                const float curX    = ImGui::GetCursorPosX();
                const float targetX = curX + ImGui::GetContentRegionAvail().x - btnPx;
                if (targetX > curX) {
                    ImGui::SetCursorPosX(targetX);
                }
            }
            else {
                const float curY = ImGui::GetCursorPosY() + scaled(6.0f);
                const float targetY =
                    ImGui::GetCursorPosY() + ImGui::GetContentRegionAvail().y -
                    btnPx;
                ImGui::SetCursorPosY(std::max(curY, targetY));
            }

            ImGui::PushStyleVar(
                ImGuiStyleVar_FramePadding, scaled(ImVec2(4.0f, 4.0f)));
            if (ImGui::Button(
                    ICON_CI_SETTINGS_GEAR "##ToolbarSettings",
                    ImVec2(btnPx, btnPx))) {
                mOnSettingsClicked();
            }
            ImGui::PopStyleVar();
            if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayShort))
                ImGui::SetTooltip("Settings");
        }
    }
};

} // namespace vcl::imgui

#endif // VCL_IMGUI_GUI_TOOLBAR_PANEL_H
