// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_IMGUI_GUI_MESH_RENDER_SETTINGS_FRAME_SURFACE_FRAME_H
#define VCL_IMGUI_GUI_MESH_RENDER_SETTINGS_FRAME_SURFACE_FRAME_H

#include "generic_mesh_render_settings_frame.h"
#include "render_option_widgets.h"

#include <array>

namespace vcl::imgui {

/**
 * @brief ImGui frame for editing `MeshRenderSettings` surface rendering
 * options.
 *
 * This is the ImGui counterpart of `vcl::qt::SurfaceFrame`.
 */
class SurfaceFrame : public GenericMeshRenderSettingsFrame
{
public:
    const char* title() const override { return "Surface"; }

    bool isCapable(const vcl::MeshRenderSettings& settings) const override
    {
        return settings.canSurface(vcl::MeshRenderInfo::Surface::VISIBLE);
    }

    bool isVisible(const vcl::MeshRenderSettings& settings) const override
    {
        return settings.isSurface(vcl::MeshRenderInfo::Surface::VISIBLE);
    }

    void setVisible(vcl::MeshRenderSettings& settings, bool visible)
        const override
    {
        settings.setSurface(vcl::MeshRenderInfo::Surface::VISIBLE, visible);
    }

    bool draw(
        vcl::MeshRenderSettings& settings,
        const char*              visibilityLabel        = "Visible",
        bool                     showVisibilityCheckbox = true) override
    {
        using enum vcl::MeshRenderInfo::Surface;
        constexpr auto P = vcl::MeshRenderInfo::Primitive::SURFACE;

        const vcl::MeshRenderSettings before = settings;

        ImGui::BeginDisabled(!settings.canSurface(VISIBLE));

        if (showVisibilityCheckbox) {
            ImGui::Checkbox(
                visibilityLabel,
                [&] { return settings.isSurface(VISIBLE); },
                [&](bool vis) { settings.setSurface(VISIBLE, vis); });
        }

        static constexpr std::array<
            detail::RenderOptionItem<vcl::MeshRenderInfo::Surface>,
            4>
            SHADING_OPTIONS {{
                {"Smooth", SHADING_SMOOTH},
                {"Normal Map", SHADING_NORMAL_MAP},
                {"Flat", SHADING_FLAT},
                {"None", SHADING_NONE},
            }};
        detail::drawRadioOptionRow<P>(settings, "Shading:", SHADING_OPTIONS);

        ImGui::BeginDisabled(!settings.canSurface(SPECULAR));
        ImGui::Checkbox(
            "Specular",
            [&] { return settings.isSurface(SPECULAR); },
            [&](bool vis) { settings.setSurface(SPECULAR, vis); });
        ImGui::EndDisabled();

        static constexpr std::array<
            detail::RenderOptionItem<vcl::MeshRenderInfo::Surface>,
            6>
            COLOR_OPTIONS {{
                {"Vertex", COLOR_VERTEX},
                {"Face", COLOR_FACE},
                {"Mesh", COLOR_MESH},
                {"PerVertexTex", COLOR_VERTEX_TEX},
                {"PerWedgeTex", COLOR_WEDGE_TEX},
                {"User", COLOR_USER},
            }};
        detail::drawColorModeRow<P>(
            settings,
            "##ComboSurfColor",
            COLOR_OPTIONS,
            COLOR_USER,
            "##SurfUserColor",
            [&] { return settings.surfaceUserColor(); },
            [&](vcl::Color c) { settings.setSurfaceUserColor(c); });

        detail::drawSelectionRow<P>(
            settings,
            SELECTION,
            "##SurfaceSelectionColor",
            [&] { return settings.surfaceSelectionColor(); },
            [&](vcl::Color c) { settings.setSurfaceSelectionColor(c); });

        static constexpr std::array<
            detail::RenderOptionItem<vcl::MeshRenderInfo::Surface>,
            3>
            BACKFACE_OPTIONS {{
                {"Single", BACKFACE_SINGLE},
                {"Double", BACKFACE_DOUBLE},
                {"Cull", BACKFACE_CULL},
            }};
        detail::drawRadioOptionRow<P>(settings, "Backface:", BACKFACE_OPTIONS);

        ImGui::EndDisabled();

        return settings != before;
    }
};

} // namespace vcl::imgui

#endif // VCL_IMGUI_GUI_MESH_RENDER_SETTINGS_FRAME_SURFACE_FRAME_H
