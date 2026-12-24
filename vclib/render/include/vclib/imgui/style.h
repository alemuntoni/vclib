// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_IMGUI_STYLE_H
#define VCL_IMGUI_STYLE_H

#include <imgui/imgui.h>

namespace vcl::imgui {

/**
 * @brief Applies a modern dark theme to the current ImGui context, scaled by
 * @p dpiScale.
 *
 * Resets the style geometry to its unscaled baseline before applying the theme
 * and scaling, so it can safely be called again when a window moves across
 * monitors with different DPI scales.
 *
 * @param[in] dpiScale: Content DPI scale factor (`1.0f` on backends that scale
 * via `io.DisplayFramebufferScale`, e.g. macOS, Wayland, Qt; monitor content
 * scale on GLFW Windows/X11).
 */
void setupModernStyle(float dpiScale = 1.0f);

/**
 * @brief Loads the embedded modern UI font (Roboto) and merges VS Code Codicons
 * into the current ImGui font atlas.
 *
 * @note Must be called after `ImGui::CreateContext()` and before the first
 * `ImGui::NewFrame()`, that adds the default font of ImGui if there is none.
 *
 * Fonts are dynamically rasterized by Dear ImGui at the physical pixel density
 * determined by `io.DisplayFramebufferScale` (macOS, Wayland, Qt) and
 * `style.FontScaleDpi` (Windows, X11 on GLFW), so @p fontSize is always in
 * logical pixels.
 *
 * @param[in] fontSize: Base font size in logical pixels.
 */
void setupModernFonts(float fontSize = 16.0f);

/**
 * @brief Returns the current UI DPI scale factor (`ImGui::GetStyle().FontScaleDpi`,
 * or `1.0f` if no ImGui context is current or the scale is non-positive).
 *
 * On backends using logical window coordinates and `io.DisplayFramebufferScale`
 * (macOS, Wayland, Qt), this is `1.0f`. On backends using physical pixel window
 * coordinates (GLFW on Windows and X11), this equals the window content scale.
 */
inline float uiScale()
{
    if (!ImGui::GetCurrentContext())
        return 1.0f;
    const float scale = ImGui::GetStyle().FontScaleDpi;
    return scale > 0.0f ? scale : 1.0f;
}

/**
 * @brief Scales a logical-pixel scalar into current ImGui coordinate units.
 */
inline float scaled(float logicalPx)
{
    return logicalPx * uiScale();
}

/**
 * @brief Scales a logical-pixel `ImVec2` into current ImGui coordinate units.
 */
inline ImVec2 scaled(const ImVec2& logicalPx)
{
    const float s = uiScale();
    return ImVec2(logicalPx.x * s, logicalPx.y * s);
}

} // namespace vcl::imgui

#endif // VCL_IMGUI_STYLE_H
