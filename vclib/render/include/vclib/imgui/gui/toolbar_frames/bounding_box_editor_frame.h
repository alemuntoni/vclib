// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_IMGUI_GUI_TOOLBAR_FRAMES_BOUNDING_BOX_EDITOR_FRAME_H
#define VCL_IMGUI_GUI_TOOLBAR_FRAMES_BOUNDING_BOX_EDITOR_FRAME_H

#include "../../icons_codicons.h"
#include "../../imgui_helpers.h"
#include "../editor_frame.h"
#include "../editor_settings_frames/bounding_box_editor_settings_frame.h"

#include <vclib/render/editors/bounding_box_editor.h>

#include <imgui/imgui.h>

#include <memory>

namespace vcl::imgui {

template<typename ViewerType>
class BoundingBoxEditorFrameImgui : public EditorFrameImgui
{
    std::shared_ptr<vcl::BoundingBoxEditor<ViewerType>> mEditor;

public:
    explicit BoundingBoxEditorFrameImgui(
        std::shared_ptr<vcl::BoundingBoxEditor<ViewerType>> editor) :
            mEditor(editor)
    {
    }

    void draw() override
    {
        if (!mEditor)
            return;

        bool bbActive = mEditor->isActive();
        if (ImGui::ToolbarIconToggleButton(
                "##BB", vcl::imgui::Icon::BBOX, bbActive)) {
            mEditor->setActive(!bbActive);
        }
        if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayShort))
            ImGui::SetTooltip("Show Bounding Box");

        ImGui::SameLine(0.0f, scaled(2.0f));
        if (ImGui::ToolbarDropdownButton(ICON_CI_CHEVRON_DOWN "##BBSettings")) {
            ImGui::OpenPopup("##BBSettingsPopup");
        }
        if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayShort))
            ImGui::SetTooltip("Bounding Box Settings");

        if (ImGui::BeginPopup("##BBSettingsPopup")) {
            if (BoundingBoxEditorSettingsFrame::draw(mEditor->settings())) {
                mEditor->refreshSettings();
            }
            ImGui::EndPopup();
        }
    }
};

template<typename ViewerType>
struct EditorFrameTraits<vcl::BoundingBoxEditor, ViewerType>
{
    using ToolbarFrameType  = BoundingBoxEditorFrameImgui<ViewerType>;
    using SettingsFrameType = BoundingBoxEditorSettingsFrame;
};

} // namespace vcl::imgui

#endif // VCL_IMGUI_GUI_TOOLBAR_FRAMES_BOUNDING_BOX_EDITOR_FRAME_H
