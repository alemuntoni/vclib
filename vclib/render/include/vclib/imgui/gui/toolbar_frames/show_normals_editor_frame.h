// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_IMGUI_GUI_TOOLBAR_FRAMES_SHOW_NORMALS_EDITOR_FRAME_H
#define VCL_IMGUI_GUI_TOOLBAR_FRAMES_SHOW_NORMALS_EDITOR_FRAME_H

#include "../../icons_codicons.h"
#include "../../imgui_helpers.h"
#include "../editor_frame.h"
#include "../editor_settings_frames/show_normals_editor_settings_frame.h"

#include <vclib/render/editors/show_normals_editor.h>

#include <imgui/imgui.h>

#include <memory>

namespace vcl::imgui {

/**
 * @brief Frame that allows the user to interact with a ShowNormalsEditor.
 *
 * @tparam ViewerType: the type of the viewer.
 */
template<typename ViewerType>
class ShowNormalsEditorFrameImgui : public EditorFrameImgui
{
    std::shared_ptr<vcl::ShowNormalsEditor<ViewerType>> mEditor;

public:
    explicit ShowNormalsEditorFrameImgui(
        std::shared_ptr<vcl::ShowNormalsEditor<ViewerType>> editor) :
            mEditor(editor)
    {
    }

    void draw() override
    {
        if (!mEditor)
            return;

        bool snActive = mEditor->isActive();
        if (ImGui::ToolbarIconToggleButton(
                "##SN", vcl::imgui::Icon::SHOW_NORMALS, snActive)) {
            mEditor->setActive(!snActive);
        }
        if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayShort))
            ImGui::SetTooltip("Show Normals");

        ImGui::SameLine(0.0f, scaled(2.0f));
        if (ImGui::ToolbarDropdownButton(ICON_CI_CHEVRON_DOWN "##SNSettings")) {
            ImGui::OpenPopup("##SNSettingsPopup");
        }
        if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayShort))
            ImGui::SetTooltip("Show Normals Settings");

        if (ImGui::BeginPopup("##SNSettingsPopup")) {
            if (ShowNormalsEditorSettingsFrame::draw(mEditor->settings())) {
                mEditor->refreshSettings();
            }
            ImGui::EndPopup();
        }
    }
};

template<typename ViewerType>
struct EditorFrameTraits<vcl::ShowNormalsEditor, ViewerType>
{
    using ToolbarFrameType  = ShowNormalsEditorFrameImgui<ViewerType>;
    using SettingsFrameType = ShowNormalsEditorSettingsFrame;
};

} // namespace vcl::imgui

#endif // VCL_IMGUI_GUI_TOOLBAR_FRAMES_SHOW_NORMALS_EDITOR_FRAME_H
