// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_IMGUI_ICONS_H
#define VCL_IMGUI_ICONS_H

#include <vclib/base.h>
#include <vclib/space/core/image.h>

#include <imgui/imgui.h>

#include <cstddef>
#include <string>
#include <utility>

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
 * @brief Opaque handle identifying a user-registered custom icon.
 *
 * Value `0` (`INVALID_CUSTOM_ICON`) represents an invalid or unregistered icon.
 */
using CustomIconId = uint;

/// Sentinel value representing an invalid / unregistered `CustomIconId`.
inline constexpr CustomIconId INVALID_CUSTOM_ICON = 0;

/**
 * @brief Texture reference and UV coordinates for an icon packed in the active
 * ImGui context's font atlas.
 *
 * @note Do not cache across frames: ImGui may grow or repack its font atlas,
 * updating both `texRef` and UV coordinates. Call `getIcon()` each frame.
 */
struct IconAtlasEntry
{
    ImTextureRef texRef;
    ImVec2       uv0         = ImVec2(0.0f, 0.0f);
    ImVec2       uv1         = ImVec2(1.0f, 1.0f);
    float        aspectRatio = 1.0f; ///< Source width / height ratio.
};

/**
 * @brief Lightweight icon descriptor for UI badges (e.g., the customizable
 * object-type column in `DrawableObjectVectorPanel`).
 *
 * Supports built-in VCLib PNG icons, user-registered custom PNG/`vcl::Image`
 * icons, and Codicon / UTF-8 text glyphs, with an optional hover tooltip and
 * tint color.
 */
struct IconBadge
{
    enum class Kind { NONE, BUILTIN, CUSTOM, GLYPH };

    Kind         kind     = Kind::NONE;
    Icon         builtin  = Icon::COUNT;
    CustomIconId customId = INVALID_CUSTOM_ICON;
    std::string  glyph;
    std::string  tooltip;
    ImVec4       tint    = ImVec4(1.0f, 1.0f, 1.0f, 1.0f);
    bool         useTint = false;

    /// Returns `true` if this badge has no icon/glyph to display.
    bool isEmpty() const { return kind == Kind::NONE; }

    /// Creates a badge referencing a built-in VCLib PNG icon.
    static IconBadge fromIcon(
        Icon          icon,
        std::string   tooltip = "",
        const ImVec4& tint    = ImVec4(1.0f, 1.0f, 1.0f, 1.0f))
    {
        IconBadge badge;
        if (icon < Icon::COUNT) {
            badge.kind    = Kind::BUILTIN;
            badge.builtin = icon;
            badge.tooltip = std::move(tooltip);
            badge.tint    = tint;
            badge.useTint = true;
        }
        return badge;
    }

    /// Creates a badge referencing a custom icon registered via
    /// `registerIcon()`.
    static IconBadge fromCustomIcon(
        CustomIconId  id,
        std::string   tooltip = "",
        const ImVec4& tint    = ImVec4(1.0f, 1.0f, 1.0f, 1.0f))
    {
        IconBadge badge;
        if (id != INVALID_CUSTOM_ICON) {
            badge.kind     = Kind::CUSTOM;
            badge.customId = id;
            badge.tooltip  = std::move(tooltip);
            badge.tint     = tint;
            badge.useTint  = true;
        }
        return badge;
    }

    /// Creates a badge displaying a Codicon or UTF-8 glyph using the default
    /// ImGui text color.
    static IconBadge fromGlyph(std::string glyph, std::string tooltip = "")
    {
        IconBadge badge;
        if (!glyph.empty()) {
            badge.kind    = Kind::GLYPH;
            badge.glyph   = std::move(glyph);
            badge.tooltip = std::move(tooltip);
        }
        return badge;
    }

    /// Creates a badge displaying a Codicon or UTF-8 glyph with a custom tint.
    static IconBadge fromGlyph(
        std::string   glyph,
        std::string   tooltip,
        const ImVec4& tint)
    {
        IconBadge badge = fromGlyph(std::move(glyph), std::move(tooltip));
        if (!badge.isEmpty()) {
            badge.tint    = tint;
            badge.useTint = true;
        }
        return badge;
    }
};

/**
 * @brief Registers a custom icon from an in-memory `vcl::Image`.
 *
 * The pixel data is copied and lazily packed into each ImGui context's font
 * atlas at the current HiDPI density when drawn.
 *
 * @param[in] image: Source RGBA image.
 * @return A non-zero `CustomIconId` on success, or `INVALID_CUSTOM_ICON` if
 * @p image is null.
 */
CustomIconId registerIcon(const vcl::Image& image);

/**
 * @brief Registers a custom icon from an encoded image buffer in memory (e.g.,
 * PNG bytes embedded via `bin2h`).
 *
 * @param[in] encodedData: Pointer to the encoded image bytes.
 * @param[in] size: Size of @p encodedData in bytes.
 * @return A non-zero `CustomIconId` on success, or `INVALID_CUSTOM_ICON` if
 * decoding fails.
 */
CustomIconId registerIcon(const void* encodedData, std::size_t size);

/**
 * @brief Unregisters a previously registered custom icon and removes its
 * cached atlas rects from all active ImGui contexts.
 *
 * @param[in] id: Handle returned by `registerIcon()` (no-op if invalid).
 */
void unregisterIcon(CustomIconId id);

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
 * @return `true` if the icon is ready to render, `false` otherwise.
 */
bool getIcon(Icon icon, float size, IconAtlasEntry& outEntry);

/**
 * @brief Retrieves (and lazily packs into the active ImGui font atlas) a
 * user-registered custom icon rasterized for @p size at the current
 * framebuffer DPI scale.
 *
 * Must be called while a valid ImGui context is current.
 *
 * @param[in] id: Handle returned by `registerIcon()`.
 * @param[in] size: Desired display size in current ImGui coordinate units.
 * @param[out] outEntry: Receives the current `ImTextureRef` and UV coordinates.
 * @return `true` if the icon is ready to render, `false` otherwise.
 */
bool getIcon(CustomIconId id, float size, IconAtlasEntry& outEntry);

} // namespace vcl::imgui

#endif // VCL_IMGUI_ICONS_H
