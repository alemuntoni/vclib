// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_IMGUI_GUI_SETTINGS_DIALOG_VIEWER_SETTINGS_TAB_IMPL_H
#define VCL_IMGUI_GUI_SETTINGS_DIALOG_VIEWER_SETTINGS_TAB_IMPL_H

#include "settings_dialog_tab.h"

#include "../viewer_settings_panel.h"

#include <vclib/render/settings/viewer_settings.h>

#include <functional>
#include <string>
#include <utility>

namespace vcl::imgui {

/**
 * @brief `SettingsDialogTab` implementation for general `vcl::ViewerSettings`.
 *
 * This is the ImGui counterpart of `vcl::qt::ViewerSettingsTabImpl`.
 */
class ViewerSettingsTabImpl : public SettingsDialogTab
{
public:
    using GetterFn = std::function<vcl::ViewerSettings()>;
    using SetterFn = std::function<void(const vcl::ViewerSettings&)>;
    using BrowsePanoramaFn =
        std::function<void(std::function<void(const std::string&)>)>;

private:
    GetterFn         mGetter;
    SetterFn         mSetter;
    BrowsePanoramaFn mBrowsePanorama;

    vcl::ViewerSettings mTempSettings;
    ViewerSettingsPanel mPanel;

public:
    ViewerSettingsTabImpl(
        GetterFn         getter,
        SetterFn         setter,
        BrowsePanoramaFn browsePanorama = nullptr) :
            mGetter(std::move(getter)), mSetter(std::move(setter)),
            mBrowsePanorama(std::move(browsePanorama))
    {
        if (mBrowsePanorama) {
            mPanel.setOnBrowsePanoramaCallback([this]() {
                mBrowsePanorama([this](const std::string& path) {
                    if (!path.empty()) {
                        mTempSettings.panoramaPath = path;
                    }
                });
            });
        }
    }

    std::string category() const override { return "Viewer"; }

    std::string name() const override { return "General"; }

    void onOpen() override
    {
        if (mGetter) {
            mTempSettings = mGetter();
        }
        mPanel.syncPanoramaPath(mTempSettings.panoramaPath);
    }

    void draw() override { mPanel.draw(mTempSettings); }

    void resetToDefaults() override
    {
        ViewerSettingsPanel::resetDefaults(mTempSettings);
        mPanel.syncPanoramaPath(mTempSettings.panoramaPath);
    }

    void applySettings() override
    {
        if (mSetter) {
            mSetter(mTempSettings);
        }
    }

    void saveSettings(nlohmann::json& j) const override
    {
        mTempSettings.saveSettings(j);
    }
};

} // namespace vcl::imgui

#endif // VCL_IMGUI_GUI_SETTINGS_DIALOG_VIEWER_SETTINGS_TAB_IMPL_H
