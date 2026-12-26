// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_IMGUI_GUI_SETTINGS_DIALOG_EDITOR_SETTINGS_TAB_IMPL_H
#define VCL_IMGUI_GUI_SETTINGS_DIALOG_EDITOR_SETTINGS_TAB_IMPL_H

#include "settings_dialog_tab.h"

#include <vclib/render/concepts/settings.h>

#include <memory>
#include <string>
#include <type_traits>
#include <utility>

namespace vcl::imgui {

/**
 * @brief `SettingsDialogTab` implementation for an editor's settings frame.
 *
 * This is the ImGui counterpart of `vcl::qt::EditorSettingsTabImpl`.
 *
 * @tparam EditorType: Concrete editor type (e.g.
 * `vcl::BoundingBoxEditor<ViewerType>`).
 * @tparam SettingsFrameType: Settings frame providing
 * `static bool draw(SettingsType&, bool)`.
 */
template<typename EditorType, typename SettingsFrameType>
class EditorSettingsTabImpl : public SettingsDialogTab
{
    using SettingsType = std::remove_reference_t<
        decltype(std::declval<EditorType>().settings())>;

    std::shared_ptr<EditorType>   mEditor;
    std::string                   mName;
    std::unique_ptr<SettingsType> mTempSettings;

public:
    EditorSettingsTabImpl(
        std::shared_ptr<EditorType> editor,
        std::string                 name) :
            mEditor(std::move(editor)), mName(std::move(name))
    {
    }

    std::string category() const override { return "Editors"; }

    std::string name() const override { return mName; }

    void onOpen() override
    {
        if (mEditor) {
            mTempSettings = std::make_unique<SettingsType>(mEditor->settings());
        }
    }

    void draw() override
    {
        if (mTempSettings) {
            SettingsFrameType::draw(*mTempSettings, /*showResetButton=*/true);
        }
    }

    void resetToDefaults() override
    {
        if (mTempSettings) {
            if constexpr (requires (SettingsType& s) { s.resetDefaults(); }) {
                mTempSettings->resetDefaults();
            }
        }
    }

    void applySettings() override
    {
        if (mEditor && mTempSettings) {
            mEditor->settings() = *mTempSettings;
            mEditor->refreshSettings();
        }
    }

    void saveSettings(nlohmann::json& j) const override
    {
        if (mTempSettings) {
            if constexpr (vcl::HasSettings<SettingsType>) {
                mTempSettings->saveSettings(j);
            }
        }
    }
};

} // namespace vcl::imgui

#endif // VCL_IMGUI_GUI_SETTINGS_DIALOG_EDITOR_SETTINGS_TAB_IMPL_H
