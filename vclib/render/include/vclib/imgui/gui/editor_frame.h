// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_IMGUI_GUI_EDITOR_FRAME_H
#define VCL_IMGUI_GUI_EDITOR_FRAME_H

namespace vcl::imgui {

/**
 * @brief Base class for an ImGui editor frame.
 *
 * An editor frame is responsible for drawing the UI elements associated with
 * a specific editor (e.g., buttons, popups) in the viewer's toolbar.
 */
class EditorFrameImgui
{
public:
    virtual void draw()         = 0;
    virtual ~EditorFrameImgui() = default;
};

/**
 * @brief Traits struct to associate an Editor type with its ImGui toolbar and
 * settings frame types.
 *
 * Specializations of this struct should define:
 * - `ToolbarFrameType`: class implementing `EditorFrameImgui` for the toolbar
 *   (or `void` if none).
 * - `SettingsFrameType`: class providing `static bool draw(SettingsType&, bool)`
 *   for the toolbar popup and `SettingsDialog` (or `void` if none).
 */
template<template<typename> typename EditorT, typename ViewerType>
struct EditorFrameTraits
{
    using ToolbarFrameType  = void;
    using SettingsFrameType = void;
};

} // namespace vcl::imgui

#endif // VCL_IMGUI_GUI_EDITOR_FRAME_H
