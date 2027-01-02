// VCLib - Visual Computing Library
// Copyright (C) 2021-2027 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_IMGUI_VIEWER_PANEL_H
#define VCL_IMGUI_VIEWER_PANEL_H

#include <vclib/imgui/panel_manager.h>
#include <vclib/render/canvas.h>
#include <vclib/render/drawers/viewer_drawer.h>
#include <vclib/render/render_app.h>

namespace vcl::imgui {

/**
 * @brief A 3D viewer `RenderApp` embedded as a dockable ImGui panel inside an
 * ImGui `MainWindowBase`.
 *
 * Counterpart of `vcl::qt::ViewerWidget` and `vcl::glfw::ViewerWindow`.
 */
using ViewerPanel =
    vcl::RenderApp<vcl::imgui::PanelManager, vcl::Canvas, vcl::ViewerDrawer>;

} // namespace vcl::imgui

#endif // VCL_IMGUI_VIEWER_PANEL_H
