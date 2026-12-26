// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_IMGUI_IMGUI_HELPERS_H
#define VCL_IMGUI_IMGUI_HELPERS_H

#include <vclib/imgui/icons.h>
#include <vclib/imgui/style.h>
#include <vclib/space/core/color.h>

#include <algorithm>
#include <functional>
#include <imgui/imgui.h>

namespace ImGui {

inline bool Checkbox(
    const char*               label,
    std::function<bool()>     get,
    std::function<void(bool)> set)
{
    bool       value = get();
    const bool ret   = ImGui::Checkbox(label, &value);
    set(value);
    return ret;
}

inline bool RadioButton(
    const char*               label,
    std::function<bool()>     get,
    std::function<void(bool)> set)
{
    bool       value = get();
    const bool ret   = ImGui::RadioButton(label, value);
    if (ret) {
        set(true);
    }
    return ret;
}

inline bool SliderFloat(
    const char*                label,
    std::function<float()>     get,
    std::function<void(float)> set,
    float                      vMin,
    float                      vMax)
{
    float      value = get();
    const bool ret   = ImGui::SliderFloat(label, &value, vMin, vMax);
    if (ret) {
        set(value);
    }
    return ret;
}

inline bool ColorEdit4(
    const char*                     label,
    std::function<vcl::Color()>     get,
    std::function<void(vcl::Color)> set,
    ImGuiColorEditFlags             flags)
{
    // TODO: use float based color
    vcl::Color c        = get();
    float      color[4] = {c.redF(), c.greenF(), c.blueF(), c.alphaF()};
    const bool ret      = ImGui::ColorEdit4(label, color, flags);
    if (ret) {
        c.setRgbF(color[0], color[1], color[2], color[3]);
        set(c);
    }
    return ret;
}

/**
 * @brief Draws the label of a row, vertically aligned with the framed widgets
 * that follow it on the same line.
 *
 * @param[in] label: the label of the row.
 */
inline void RowLabel(const char* label)
{
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted(label);
    ImGui::SameLine();
}

inline bool ToggleButton(
    const char*   label,
    bool          active,
    const ImVec2& size = ImVec2(0, 0))
{
    if (active) {
        const ImVec4 activeCol =
            ImGui::GetStyleColorVec4(ImGuiCol_ButtonActive);
        const ImVec4 hoverCol = ImGui::GetStyleColorVec4(ImGuiCol_HeaderActive);
        ImGui::PushStyleColor(ImGuiCol_Button, activeCol);
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, hoverCol);
        ImGui::PushStyleColor(ImGuiCol_ButtonActive, activeCol);
    }

    const bool clicked = ImGui::Button(label, size);

    if (active) {
        ImGui::PopStyleColor(3);
    }

    return clicked;
}

/**
 * @brief Draws an image button using a built-in embedded VCLib icon packed in
 * the active ImGui font atlas at the current HiDPI scale.
 */
inline bool IconButton(
    const char*      strId,
    vcl::imgui::Icon icon,
    const ImVec2&    iconSize = ImVec2(20.0f, 20.0f),
    const ImVec4&    tintCol  = ImVec4(1.0f, 1.0f, 1.0f, 1.0f))
{
    const ImVec2               drawSize = vcl::imgui::scaled(iconSize);
    vcl::imgui::IconAtlasEntry entry;
    const float                maxDim = std::max(drawSize.x, drawSize.y);
    if (!vcl::imgui::getIcon(icon, maxDim, entry)) {
        const ImVec2 pad = ImGui::GetStyle().FramePadding;
        return ImGui::Button(
            strId,
            ImVec2(drawSize.x + pad.x * 2.0f, drawSize.y + pad.y * 2.0f));
    }

    return ImGui::ImageButton(
        strId,
        entry.texRef,
        drawSize,
        entry.uv0,
        entry.uv1,
        ImVec4(0.0f, 0.0f, 0.0f, 0.0f),
        tintCol);
}

/**
 * @brief Draws a toggleable image button using a built-in embedded VCLib icon,
 * highlighting its background when @p active is true.
 */
inline bool IconToggleButton(
    const char*      strId,
    vcl::imgui::Icon icon,
    bool             active,
    const ImVec2&    iconSize = ImVec2(20.0f, 20.0f),
    const ImVec4&    tintCol  = ImVec4(1.0f, 1.0f, 1.0f, 1.0f))
{
    if (active) {
        const ImVec4 activeCol =
            ImGui::GetStyleColorVec4(ImGuiCol_ButtonActive);
        const ImVec4 hoverCol = ImGui::GetStyleColorVec4(ImGuiCol_HeaderActive);
        ImGui::PushStyleColor(ImGuiCol_Button, activeCol);
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, hoverCol);
        ImGui::PushStyleColor(ImGuiCol_ButtonActive, activeCol);
    }

    const bool clicked = ImGui::IconButton(strId, icon, iconSize, tintCol);

    if (active) {
        ImGui::PopStyleColor(3);
    }

    return clicked;
}

/**
 * @brief Draws a square toolbar toggle button with a built-in embedded icon
 * using compact uniform padding (`iconPx + 8` logical pixels on each side).
 */
inline bool ToolbarIconToggleButton(
    const char*      strId,
    vcl::imgui::Icon icon,
    bool             active,
    float            iconPx = 20.0f)
{
    ImGui::PushStyleVar(
        ImGuiStyleVar_FramePadding, vcl::imgui::scaled(ImVec2(4.0f, 4.0f)));
    const bool clicked = ImGui::IconToggleButton(
        strId, icon, active, ImVec2(iconPx, iconPx));
    ImGui::PopStyleVar();
    return clicked;
}

/**
 * @brief Draws a square toolbar toggle button with a text/Codicon glyph sized
 * to match `ToolbarIconToggleButton`.
 */
inline bool ToolbarToggleButton(
    const char* label,
    bool        active,
    float       buttonPx = 28.0f)
{
    ImGui::PushStyleVar(
        ImGuiStyleVar_FramePadding, vcl::imgui::scaled(ImVec2(4.0f, 4.0f)));
    const bool clicked = ImGui::ToggleButton(
        label, active, vcl::imgui::scaled(ImVec2(buttonPx, buttonPx)));
    ImGui::PopStyleVar();
    return clicked;
}

/**
 * @brief Draws a slim toolbar dropdown/settings chevron button height-matched
 * to `ToolbarIconToggleButton`.
 */
inline bool ToolbarDropdownButton(const char* label, float heightPx = 28.0f)
{
    ImGui::PushStyleVar(
        ImGuiStyleVar_FramePadding, vcl::imgui::scaled(ImVec2(2.0f, 4.0f)));
    const bool clicked =
        ImGui::Button(label, vcl::imgui::scaled(ImVec2(18.0f, heightPx)));
    ImGui::PopStyleVar();
    return clicked;
}

/**
 * @brief Draws a non-interactive image for a built-in VCLib icon packed in the
 * active ImGui font atlas.
 */
inline bool IconImage(
    vcl::imgui::Icon icon,
    const ImVec2&    iconSize = ImVec2(16.0f, 16.0f),
    const ImVec4&    tintCol  = ImVec4(1.0f, 1.0f, 1.0f, 1.0f))
{
    const ImVec2               drawSize = vcl::imgui::scaled(iconSize);
    vcl::imgui::IconAtlasEntry entry;
    const float                maxDim = std::max(drawSize.x, drawSize.y);
    if (!vcl::imgui::getIcon(icon, maxDim, entry))
        return false;

    ImGui::ImageWithBg(
        entry.texRef,
        drawSize,
        entry.uv0,
        entry.uv1,
        ImVec4(0.0f, 0.0f, 0.0f, 0.0f),
        tintCol);
    return true;
}

/**
 * @brief Draws a non-interactive image for a user-registered custom icon packed
 * in the active ImGui font atlas, preserving its aspect ratio within @p
 * iconSize.
 */
inline bool IconImage(
    vcl::imgui::CustomIconId id,
    const ImVec2&            iconSize = ImVec2(16.0f, 16.0f),
    const ImVec4&            tintCol  = ImVec4(1.0f, 1.0f, 1.0f, 1.0f))
{
    const ImVec2               boxSize = vcl::imgui::scaled(iconSize);
    vcl::imgui::IconAtlasEntry entry;
    const float                maxDim = std::max(boxSize.x, boxSize.y);
    if (!vcl::imgui::getIcon(id, maxDim, entry))
        return false;

    ImVec2 drawSize = boxSize;
    if (entry.aspectRatio > 1.0f) {
        drawSize.y = boxSize.x / entry.aspectRatio;
    }
    else if (entry.aspectRatio > 0.0f && entry.aspectRatio < 1.0f) {
        drawSize.x = boxSize.y * entry.aspectRatio;
    }

    ImGui::ImageWithBg(
        entry.texRef,
        drawSize,
        entry.uv0,
        entry.uv1,
        ImVec4(0.0f, 0.0f, 0.0f, 0.0f),
        tintCol);
    return true;
}

/**
 * @brief Draws a `vcl::imgui::IconBadge` (built-in icon, registered custom
 * icon, or Codicon/UTF-8 glyph) and shows its tooltip on hover if non-empty.
 *
 * @param[in] badge: The badge descriptor to render.
 * @param[in] sizePx: Logical icon box size in pixels (for image-based badges).
 */
inline void DrawIconBadge(
    const vcl::imgui::IconBadge& badge,
    float                        sizePx = 16.0f)
{
    if (badge.isEmpty())
        return;

    bool drawn = false;
    switch (badge.kind) {
    case vcl::imgui::IconBadge::Kind::BUILTIN:
        drawn = ImGui::IconImage(
            badge.builtin,
            ImVec2(sizePx, sizePx),
            badge.useTint ? badge.tint : ImVec4(1.0f, 1.0f, 1.0f, 1.0f));
        break;
    case vcl::imgui::IconBadge::Kind::CUSTOM:
        drawn = ImGui::IconImage(
            badge.customId,
            ImVec2(sizePx, sizePx),
            badge.useTint ? badge.tint : ImVec4(1.0f, 1.0f, 1.0f, 1.0f));
        break;
    case vcl::imgui::IconBadge::Kind::GLYPH:
        if (badge.useTint) {
            ImGui::TextColored(badge.tint, "%s", badge.glyph.c_str());
        }
        else {
            ImGui::TextUnformatted(badge.glyph.c_str());
        }
        drawn = true;
        break;
    case vcl::imgui::IconBadge::Kind::NONE: break;
    }

    if (drawn && !badge.tooltip.empty() &&
        ImGui::IsItemHovered(ImGuiHoveredFlags_DelayShort)) {
        ImGui::SetTooltip("%s", badge.tooltip.c_str());
    }
}

} // namespace ImGui

#endif // VCL_IMGUI_IMGUI_HELPERS_H
