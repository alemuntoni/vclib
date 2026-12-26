// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_IMGUI_GUI_SETTINGS_DIALOG_MESH_RENDER_SETTINGS_TAB_IMPL_H
#define VCL_IMGUI_GUI_SETTINGS_DIALOG_MESH_RENDER_SETTINGS_TAB_IMPL_H

#include "settings_dialog_data.h"
#include "settings_dialog_tab.h"

#include "../mesh_render_settings_frame/edges_frame.h"
#include "../mesh_render_settings_frame/generic_mesh_render_settings_frame.h"
#include "../mesh_render_settings_frame/points_frame.h"
#include "../mesh_render_settings_frame/surface_frame.h"
#include "../mesh_render_settings_frame/wireframe_frame.h"

#include <vclib/render/drawable/mesh/mesh_render_settings.h>

#include <imgui/imgui.h>

#include <functional>
#include <memory>
#include <string>
#include <utility>

namespace vcl::imgui {

/**
 * @brief `SettingsDialogTab` implementation for global `MeshRenderSettings`
 * defaults (Points, Surface, Wireframe, Edges).
 *
 * This is the ImGui counterpart of `vcl::qt::MeshRenderSettingsTabImpl`.
 */
class MeshRenderSettingsTabImpl : public SettingsDialogTab
{
    vcl::MeshRenderSettings&                 mGlobalSettings;
    std::shared_ptr<vcl::MeshRenderSettings> mTempSettings;
    std::string                              mName;
    std::string                              mVisibilityLabel;
    std::unique_ptr<GenericMeshRenderSettingsFrame> mFrame;
    std::function<void(vcl::MeshRenderSettings&)>   mResetFunc;

public:
    MeshRenderSettingsTabImpl(
        vcl::MeshRenderSettings&                        globalSettings,
        std::shared_ptr<vcl::MeshRenderSettings>        tempSettings,
        std::string                                     name,
        std::unique_ptr<GenericMeshRenderSettingsFrame> frame,
        std::function<void(vcl::MeshRenderSettings&)>   resetFunc) :
            mGlobalSettings(globalSettings),
            mTempSettings(std::move(tempSettings)), mName(std::move(name)),
            mVisibilityLabel("Enable " + mName), mFrame(std::move(frame)),
            mResetFunc(std::move(resetFunc))
    {
    }

    std::string category() const override { return "Mesh Render Defaults"; }

    std::string name() const override { return mName; }

    void onOpen() override
    {
        if (mTempSettings) {
            *mTempSettings = mGlobalSettings;
        }
    }

    void draw() override
    {
        if (!mTempSettings || !mFrame)
            return;

        mFrame->draw(*mTempSettings, mVisibilityLabel.c_str());

        ImGui::Spacing();
        ImGui::Separator();
        if (ImGui::Button("Reset to Defaults")) {
            resetToDefaults();
        }
    }

    void resetToDefaults() override
    {
        if (mTempSettings && mResetFunc) {
            mResetFunc(*mTempSettings);
        }
    }

    void applySettings() override
    {
        if (mTempSettings) {
            mGlobalSettings = *mTempSettings;
        }
    }

    void saveSettings(nlohmann::json& j) const override
    {
        if (mTempSettings) {
            j["MeshRenderSettings"] = *mTempSettings;
        }
    }
};

/**
 * @brief Registers the 4 default mesh render settings tabs (`Points`,
 * `Surface`, `Wireframe`, `Edges`) in @p data sharing a single temporary
 * `MeshRenderSettings` editing buffer.
 */
inline void setupMeshRenderSettingsTabs(
    SettingsDialogData&      data,
    vcl::MeshRenderSettings& defaults)
{
    auto tempMeshSettings = std::make_shared<vcl::MeshRenderSettings>(defaults);

    data.addTab(
        std::make_shared<MeshRenderSettingsTabImpl>(
            defaults,
            tempMeshSettings,
            "Points",
            std::make_unique<PointsFrame>(),
            [](vcl::MeshRenderSettings& s) {
                s.setDefaultPointSettingsFromCapability();
            }));

    data.addTab(
        std::make_shared<MeshRenderSettingsTabImpl>(
            defaults,
            tempMeshSettings,
            "Surface",
            std::make_unique<SurfaceFrame>(),
            [](vcl::MeshRenderSettings& s) {
                s.setDefaultSurfaceSettingsFromCapability();
            }));

    data.addTab(
        std::make_shared<MeshRenderSettingsTabImpl>(
            defaults,
            tempMeshSettings,
            "Wireframe",
            std::make_unique<WireframeFrame>(),
            [](vcl::MeshRenderSettings& s) {
                s.setDefaultWireframeSettingsFromCapability();
            }));

    data.addTab(
        std::make_shared<MeshRenderSettingsTabImpl>(
            defaults,
            tempMeshSettings,
            "Edges",
            std::make_unique<EdgesFrame>(),
            [](vcl::MeshRenderSettings& s) {
                s.setDefaultEdgeSettingsFromCapability();
            }));
}

} // namespace vcl::imgui

#endif // VCL_IMGUI_GUI_SETTINGS_DIALOG_MESH_RENDER_SETTINGS_TAB_IMPL_H
