// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_IMGUI_GUI_VIEWER_SETTINGS_PANEL_H
#define VCL_IMGUI_GUI_VIEWER_SETTINGS_PANEL_H

#include "../icons_codicons.h"
#include "../imgui_helpers.h"

#include <vclib/render/settings/render_mode.h>
#include <vclib/render/settings/viewer_settings.h>

#include <imgui/imgui.h>

#include <cstring>
#include <functional>
#include <string>

namespace vcl::imgui {

/**
 * @brief Dockable ImGui panel for editing ViewerSettings (render mode,
 * exposure, tone mapping, panorama, background color, IBL).
 *
 * This is the ImGui counterpart of vcl::qt::ViewerSettingsFrame.
 */
class ViewerSettingsPanel
{
    char                  mPanoramaPathBuffer[1024] = "";
    std::string           mLastSyncedPanoramaPath;
    std::function<void()> mOnBrowsePanorama;

public:
    ViewerSettingsPanel() = default;

    /**
     * @brief Sets a callback invoked when the user clicks the Browse button
     * next to the Panorama Path field (e.g. to open a native file dialog).
     */
    void setOnBrowsePanoramaCallback(std::function<void()> callback)
    {
        mOnBrowsePanorama = std::move(callback);
    }

    /**
     * @brief Synchronizes the Panorama Path input buffer to @p path, discarding
     * any uncommitted text typed in the field.
     */
    void syncPanoramaPath(const std::string& path)
    {
        mLastSyncedPanoramaPath = path;
        std::strncpy(
            mPanoramaPathBuffer, path.c_str(), sizeof(mPanoramaPathBuffer) - 1);
        mPanoramaPathBuffer[sizeof(mPanoramaPathBuffer) - 1] = '\0';
    }

    /**
     * @brief Draws the viewer settings controls inside the current ImGui
     * window and updates @p settings in place.
     *
     * @param[in,out] settings: ViewerSettings struct to inspect and edit.
     * @return true if any setting changed.
     */
    bool draw(vcl::ViewerSettings& settings)
    {
        // Sync the InputText buffer only when settings.panoramaPath changed
        // externally, avoiding overwriting uncommitted user edits each frame.
        if (mLastSyncedPanoramaPath != settings.panoramaPath) {
            syncPanoramaPath(settings.panoramaPath);
        }

        bool changed = false;

        // Render Mode
        ImGui::RowLabel("Render Mode:");
        if (ImGui::RadioButton(
                "Classic",
                settings.renderMode == vcl::RenderMode::CLASSIC)) {
            settings.renderMode = vcl::RenderMode::CLASSIC;
            changed             = true;
        }
        ImGui::SameLine();
        if (ImGui::RadioButton(
                "PBR", settings.renderMode == vcl::RenderMode::PBR)) {
            settings.renderMode = vcl::RenderMode::PBR;
            changed             = true;
        }

        // Exposure slider
        float exposure = settings.exposure;
        if (ImGui::SliderFloat(
                "Exposure",
                &exposure,
                0.001f,
                64.0f,
                "%.3f",
                ImGuiSliderFlags_Logarithmic)) {
            settings.exposure = exposure;
            changed           = true;
        }

        // Tone mapping combo box
        const uint  toneMapping      = vcl::toUnderlying(settings.toneMapping);
        const auto* toneMappingNames = vcl::ViewerSettings::TONE_MAPPING_STRINGS;
        if (ImGui::BeginCombo("Tone mapping", toneMappingNames[toneMapping])) {
            const uint cnt =
                vcl::toUnderlying(vcl::ViewerSettings::ToneMapping::COUNT);
            for (uint n = 0; n < cnt; ++n) {
                const bool isSelected = (toneMapping == n);
                if (ImGui::Selectable(toneMappingNames[n], isSelected)) {
                    settings.toneMapping =
                        static_cast<vcl::ViewerSettings::ToneMapping>(n);
                    changed = true;
                }
                if (isSelected)
                    ImGui::SetItemDefaultFocus();
            }
            ImGui::EndCombo();
        }

        // Panorama path
        ImGui::RowLabel("Panorama:");
        const bool  showBrowse = static_cast<bool>(mOnBrowsePanorama);
        const float spacing    = ImGui::GetStyle().ItemSpacing.x;
        const float btnW       = ImGui::GetFrameHeight();
        const float loadBtnW   = ImGui::CalcTextSize("Load").x +
                               ImGui::GetStyle().FramePadding.x * 2.0f;
        const float extraW =
            (showBrowse ? btnW + spacing : 0.0f) + loadBtnW + spacing +
            btnW + spacing;
        ImGui::SetNextItemWidth(
            std::max(scaled(120.0f), ImGui::GetContentRegionAvail().x - extraW));
        const bool enterPressed = ImGui::InputText(
            "##PanoramaPath",
            mPanoramaPathBuffer,
            IM_ARRAYSIZE(mPanoramaPathBuffer),
            ImGuiInputTextFlags_EnterReturnsTrue);

        if (showBrowse) {
            ImGui::SameLine();
            if (ImGui::Button(ICON_CI_FOLDER "##BrowsePanorama")) {
                mOnBrowsePanorama();
            }
            if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayShort))
                ImGui::SetTooltip("Browse Panorama...");
        }

        ImGui::SameLine();
        if (ImGui::Button("Load##LoadPanorama") || enterPressed) {
            settings.panoramaPath   = std::string(mPanoramaPathBuffer);
            mLastSyncedPanoramaPath = settings.panoramaPath;
            changed                 = true;
        }

        const bool hasPanorama = !settings.panoramaPath.empty();
        ImGui::SameLine();
        ImGui::BeginDisabled(!hasPanorama);
        if (ImGui::Button(ICON_CI_CLOSE "##ClearPanorama")) {
            settings.panoramaPath             = "";
            settings.imageBasedLighting       = false;
            settings.renderBackgroundPanorama = false;
            syncPanoramaPath("");
            changed = true;
        }
        if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayShort))
            ImGui::SetTooltip("Clear Panorama");
        ImGui::EndDisabled();

        // Background color
        if (ImGui::ColorEdit4(
                "Background Color",
                [&] { return settings.backgroundColor; },
                [&](vcl::Color c) { settings.backgroundColor = c; },
                ImGuiColorEditFlags_NoInputs)) {
            changed = true;
        }

        // Panorama-dependent options
        ImGui::BeginDisabled(!hasPanorama);

        if (ImGui::Checkbox(
                "Image Based Lighting",
                [&]() { return settings.imageBasedLighting; },
                [&](bool ibl) { settings.imageBasedLighting = ibl; })) {
            changed = true;
        }

        if (ImGui::Checkbox(
                "Render Background Panorama",
                [&]() { return settings.renderBackgroundPanorama; },
                [&](bool renderBg) {
                    settings.renderBackgroundPanorama = renderBg;
                })) {
            changed = true;
        }

        ImGui::EndDisabled();

        ImGui::Separator();
        if (ImGui::Button("Reset Defaults##ViewerSettingsReset")) {
            resetDefaults(settings);
            syncPanoramaPath(settings.panoramaPath);
            changed = true;
        }

        return changed;
    }

    /**
     * @brief Resets the visual viewer settings fields to their defaults without
     * modifying input shortcuts.
     */
    static void resetDefaults(vcl::ViewerSettings& settings)
    {
        const vcl::ViewerSettings def;
        settings.renderMode               = def.renderMode;
        settings.imageBasedLighting       = def.imageBasedLighting;
        settings.renderBackgroundPanorama = def.renderBackgroundPanorama;
        settings.exposure                 = def.exposure;
        settings.toneMapping              = def.toneMapping;
        settings.backgroundColor          = def.backgroundColor;
        settings.panoramaPath             = def.panoramaPath;
    }
};

} // namespace vcl::imgui

#endif // VCL_IMGUI_GUI_VIEWER_SETTINGS_PANEL_H
