// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_IMGUI_GUI_TOOLBAR_FRAMES_SELECTION_EDITOR_FRAME_H
#define VCL_IMGUI_GUI_TOOLBAR_FRAMES_SELECTION_EDITOR_FRAME_H

#include "../../icons_codicons.h"
#include "../../imgui_helpers.h"
#include "../editor_frame.h"
#include "../editor_settings_frames/selection_editor_settings_frame.h"

#include <vclib/render/editors/selection_editor.h>

#include <imgui/imgui.h>

#include <memory>

namespace vcl::imgui {

template<typename ViewerType>
class SelectionEditorFrameImgui : public EditorFrameImgui
{
    std::shared_ptr<vcl::SelectionEditor<ViewerType>> mEditor;

public:
    explicit SelectionEditorFrameImgui(
        std::shared_ptr<vcl::SelectionEditor<ViewerType>> editor) :
            mEditor(editor)
    {
    }

    void draw() override
    {
        if (!mEditor)
            return;

        vcl::SelectionEditorSettings& selSettings = mEditor->settings();

        bool vSel = selSettings.selectVertices;
        bool fSel = selSettings.selectFaces;

        if (ImGui::ToolbarIconToggleButton(
                "##VSel", vcl::imgui::Icon::SELECT_VERTEX, vSel)) {
            vSel                       = !vSel;
            selSettings.selectVertices = vSel;
            mEditor->setActive(vSel || fSel);
            mEditor->refreshSettings();
        }
        if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayShort))
            ImGui::SetTooltip("Vertex Selection");

        ImGui::SameLine(0.0f, scaled(2.0f));
        if (ImGui::ToolbarIconToggleButton(
                "##FSel", vcl::imgui::Icon::SELECT_FACE, fSel)) {
            fSel                    = !fSel;
            selSettings.selectFaces = fSel;
            mEditor->setActive(vSel || fSel);
            mEditor->refreshSettings();
        }
        if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayShort))
            ImGui::SetTooltip("Face Selection");

        // small settings popup button
        ImGui::SameLine(0.0f, scaled(2.0f));
        if (ImGui::ToolbarDropdownButton(
                ICON_CI_CHEVRON_DOWN "##SelSettings")) {
            ImGui::OpenPopup("##SelSettingsPopup");
        }
        if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayShort))
            ImGui::SetTooltip("Selection Settings");

        if (ImGui::BeginPopup("##SelSettingsPopup")) {
            if (SelectionEditorSettingsFrame::draw(mEditor->settings())) {
                mEditor->refreshSettings();
            }
            ImGui::EndPopup();
        }
    }
};

template<typename ViewerType>
struct EditorFrameTraits<vcl::SelectionEditor, ViewerType>
{
    using ToolbarFrameType  = SelectionEditorFrameImgui<ViewerType>;
    using SettingsFrameType = SelectionEditorSettingsFrame;
};

} // namespace vcl::imgui

#endif // VCL_IMGUI_GUI_TOOLBAR_FRAMES_SELECTION_EDITOR_FRAME_H
