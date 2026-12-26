// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_IMGUI_GUI_MESH_RENDER_SETTINGS_FRAME_RENDER_OPTION_WIDGETS_H
#define VCL_IMGUI_GUI_MESH_RENDER_SETTINGS_FRAME_RENDER_OPTION_WIDGETS_H

#include "../../imgui_helpers.h"
#include "../../style.h"

#include <vclib/render/drawable/mesh/mesh_render_settings.h>

#include <imgui/imgui.h>

#include <array>
#include <cstddef>
#include <utility>

namespace vcl::imgui::detail {

template<typename Enum>
struct RenderOptionItem
{
    const char* label;
    Enum        value;
};

template<
    vcl::MeshRenderInfo::Primitive PRIMITIVE,
    typename Enum,
    std::size_t N>
inline void drawRadioOptionRow(
    vcl::MeshRenderSettings&                     settings,
    const char*                                  rowLabel,
    const std::array<RenderOptionItem<Enum>, N>& options)
{
    ImGui::RowLabel(rowLabel);
    for (std::size_t i = 0; i < N; ++i) {
        if (i > 0)
            ImGui::SameLine();

        const auto& opt = options[i];
        ImGui::BeginDisabled(!settings.template can<PRIMITIVE>(opt.value));
        if (ImGui::RadioButton(
                opt.label, settings.template is<PRIMITIVE>(opt.value))) {
            settings.template set<PRIMITIVE>(opt.value);
        }
        ImGui::EndDisabled();
    }
}

template<
    vcl::MeshRenderInfo::Primitive PRIMITIVE,
    typename Enum,
    std::size_t N,
    typename GetColorFn,
    typename SetColorFn>
inline void drawColorModeRow(
    vcl::MeshRenderSettings&                     settings,
    const char*                                  comboId,
    const std::array<RenderOptionItem<Enum>, N>& options,
    Enum                                         userColorOption,
    const char*                                  colorEditId,
    GetColorFn&&                                 getUserColor,
    SetColorFn&&                                 setUserColor)
{
    ImGui::RowLabel("Color:");

    const char* preview = "";
    for (const auto& opt : options) {
        if (settings.template is<PRIMITIVE>(opt.value)) {
            preview = opt.label;
            break;
        }
    }

    ImGui::SetNextItemWidth(-scaled(40.0f));
    if (ImGui::BeginCombo(comboId, preview)) {
        for (const auto& opt : options) {
            const bool selected = settings.template is<PRIMITIVE>(opt.value);
            ImGui::BeginDisabled(!settings.template can<PRIMITIVE>(opt.value));
            if (ImGui::Selectable(opt.label, selected)) {
                settings.template set<PRIMITIVE>(opt.value);
            }
            ImGui::EndDisabled();
            if (selected)
                ImGui::SetItemDefaultFocus();
        }
        ImGui::EndCombo();
    }

    ImGui::SameLine();
    ImGui::BeginDisabled(!settings.template is<PRIMITIVE>(userColorOption));
    ImGui::ColorEdit4(
        colorEditId,
        std::forward<GetColorFn>(getUserColor),
        std::forward<SetColorFn>(setUserColor),
        ImGuiColorEditFlags_NoInputs);
    ImGui::EndDisabled();
}

template<typename GetSizeFn, typename SetSizeFn>
inline void drawSizeSliderRow(
    const char* sliderId,
    GetSizeFn&& getSize,
    SetSizeFn&& setSize,
    float       minVal = 1.0f,
    float       maxVal = 32.0f)
{
    ImGui::RowLabel("Size:");
    ImGui::SetNextItemWidth(-scaled(10.0f));
    ImGui::SliderFloat(
        sliderId,
        std::forward<GetSizeFn>(getSize),
        std::forward<SetSizeFn>(setSize),
        minVal,
        maxVal);
}

template<
    vcl::MeshRenderInfo::Primitive PRIMITIVE,
    typename Enum,
    typename GetColorFn,
    typename SetColorFn>
inline void drawSelectionRow(
    vcl::MeshRenderSettings& settings,
    Enum                     selectionOption,
    const char*              colorEditId,
    GetColorFn&&             getColor,
    SetColorFn&&             setColor)
{
    ImGui::BeginDisabled(!settings.template can<PRIMITIVE>(selectionOption));

    ImGui::Checkbox(
        "Selection",
        [&] { return settings.template is<PRIMITIVE>(selectionOption); },
        [&](bool vis) { settings.template set<PRIMITIVE>(selectionOption, vis); });

    ImGui::SameLine();
    ImGui::TextUnformatted("Selection Color:");
    ImGui::SameLine();
    ImGui::ColorEdit4(
        colorEditId,
        std::forward<GetColorFn>(getColor),
        [&](vcl::Color c) {
            c.alpha() = 128;
            setColor(c);
        },
        ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_NoAlpha);

    ImGui::EndDisabled();
}

} // namespace vcl::imgui::detail

#endif // VCL_IMGUI_GUI_MESH_RENDER_SETTINGS_FRAME_RENDER_OPTION_WIDGETS_H
