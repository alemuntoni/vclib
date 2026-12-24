// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_IMGUI_ICONS_H
#define VCL_IMGUI_ICONS_H

#include <vclib/base.h>

#include <imgui/imgui.h>

namespace vcl::imgui {

/**
 * @brief Built-in embedded PNG icons shared between Qt and Dear ImGui UIs.
 *
 * All icons correspond to the PNG assets in `vclib/render/assets/icons/` and
 * are packed into the active ImGui context's font atlas on demand at the
 * current framebuffer DPI density.
 */
enum class Icon : uint {
    BBOX = 0,
    NOT_EDITING,
    SELECT_EDGE,
    SELECT_FACE,
    SELECT_VERTEX,
    SETTINGS,
    SHOW_AXIS,
    SHOW_NORMALS,
    TRACKBALL,
    COUNT
};

/**
 * @brief Texture reference and UV coordinates for a built-in icon packed in
 * the active ImGui context's font atlas.
 *
 * @note Do not cache across frames: ImGui may grow or repack its font atlas,
 * updating both `texRef` and UV coordinates. Call `getIcon()` each frame.
 */
struct IconAtlasEntry
{
    ImTextureRef texRef;
    ImVec2       uv0 = ImVec2(0.0f, 0.0f);
    ImVec2       uv1 = ImVec2(1.0f, 1.0f);
};

/**
 * @brief Retrieves (and lazily packs into the active ImGui font atlas) the
 * built-in icon @p icon rasterized for @p size at the current framebuffer DPI
 * scale.
 *
 * Must be called while a valid ImGui context is current.
 *
 * @param[in] icon: The built-in icon identifier.
 * @param[in] size: Desired display size in current ImGui coordinate units
 * (same units passed to `ImGui::Image` / `ImGui::ImageButton`; multiplied by
 * `io.DisplayFramebufferScale` to pick the exact physical atlas size).
 * @param[out] outEntry: Receives the current `ImTextureRef` and UV coordinates.
 * @return true if the icon is ready to render, false otherwise.
 */
bool getIcon(Icon icon, float size, IconAtlasEntry& outEntry);

} // namespace vcl::imgui

#endif // VCL_IMGUI_ICONS_H
