// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_IMGUI_GUI_MESH_RENDER_SETTINGS_FRAME_GENERIC_MESH_RENDER_SETTINGS_FRAME_H
#define VCL_IMGUI_GUI_MESH_RENDER_SETTINGS_FRAME_GENERIC_MESH_RENDER_SETTINGS_FRAME_H

#include <vclib/render/drawable/mesh/mesh_render_settings.h>

namespace vcl::imgui {

/**
 * @brief Base class for ImGui mesh render settings sub-frames (Points, Surface,
 * Wireframe, Edges).
 *
 * This is the ImGui counterpart of
 * `vcl::qt::GenericMeshRenderSettingsFrame` and is shared between
 * `MeshRenderSettingsPanel` and the global `SettingsDialog`.
 */
class GenericMeshRenderSettingsFrame
{
public:
    virtual ~GenericMeshRenderSettingsFrame() = default;

    /**
     * @brief Returns the human-readable tab/section title (e.g., `"Surface"`).
     */
    virtual const char* title() const = 0;

    /**
     * @brief Returns `true` if the render layer managed by this frame is
     * supported by @p settings.
     */
    virtual bool isCapable(const vcl::MeshRenderSettings& settings) const = 0;

    /**
     * @brief Returns `true` if the render layer managed by this frame is
     * currently enabled/visible in @p settings.
     */
    virtual bool isVisible(const vcl::MeshRenderSettings& settings) const = 0;

    /**
     * @brief Enables or disables visibility of the render layer managed by
     * this frame in @p settings.
     */
    virtual void setVisible(
        vcl::MeshRenderSettings& settings,
        bool                     visible) const = 0;

    /**
     * @brief Draws the ImGui controls for this render layer.
     *
     * @param[in,out] settings: Settings instance to inspect and mutate.
     * @param[in] visibilityLabel: Label for the top-level visibility checkbox
     *     (defaults to `"Visible"`).
     * @param[in] showVisibilityCheckbox: Whether to draw the top-level
     *     visibility checkbox inside the frame (set to `false` when the owning
     *     tab strip already provides a visibility checkbox in the tab header).
     * @return `true` if any setting in @p settings was modified.
     */
    virtual bool draw(
        vcl::MeshRenderSettings& settings,
        const char*              visibilityLabel        = "Visible",
        bool                     showVisibilityCheckbox = true) = 0;
};

} // namespace vcl::imgui

#endif // VCL_IMGUI_GUI_MESH_RENDER_SETTINGS_FRAME_GENERIC_MESH_RENDER_SETTINGS_FRAME_H
