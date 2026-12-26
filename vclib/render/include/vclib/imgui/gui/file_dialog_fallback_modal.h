// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_IMGUI_GUI_FILE_DIALOG_FALLBACK_MODAL_H
#define VCL_IMGUI_GUI_FILE_DIALOG_FALLBACK_MODAL_H

#include "../file_dialog.h"
#include "../style.h"

#include <imgui/imgui.h>

#include <cstring>
#include <filesystem>
#include <functional>
#include <string>

namespace vcl::imgui {

/**
 * @brief Minimal ImGui path-entry modal used as a graceful fallback when native
 * file dialogs (`VCLIB_WITH_NFDE`) are disabled or unavailable at runtime.
 */
class FileDialogFallbackModal
{
    bool                                    mPendingOpen      = false;
    std::string                             mTitle            = "Select File";
    char                                    mPathBuffer[1024] = "";
    std::function<void(const std::string&)> mOnAccept;

public:
    FileDialogFallbackModal() = default;

    /**
     * @brief Schedules the fallback modal to open on the next overlay draw.
     *
     * @param[in] options: Dialog title, initial directory, and optional default
     * filename.
     * @param[in] onAccept: Callback invoked with the entered non-empty path
     * when the user confirms.
     */
    void open(
        const FileDialogOptions&                options,
        std::function<void(const std::string&)> onAccept)
    {
        mTitle = options.title.empty() ? "Select File" : options.title;

        std::filesystem::path initial;
        if (!options.defaultPath.empty()) {
            initial = std::filesystem::path(options.defaultPath);
        }
        if (!options.defaultName.empty()) {
            initial = initial.empty() ?
                          std::filesystem::path(options.defaultName) :
                          (initial / options.defaultName);
        }
        const std::string initialStr = initial.string();
        std::strncpy(mPathBuffer, initialStr.c_str(), sizeof(mPathBuffer) - 1);
        mPathBuffer[sizeof(mPathBuffer) - 1] = '\0';

        mOnAccept    = std::move(onAccept);
        mPendingOpen = true;
    }

    /**
     * @brief Draws the fallback modal if open. Should be called from the host
     * window's overlay callback.
     */
    void draw()
    {
        static constexpr const char* POPUP_ID = "File Path###VCLibFileFallback";

        if (mPendingOpen) {
            ImGui::OpenPopup(POPUP_ID);
            mPendingOpen = false;
        }

        const ImVec2 center = ImGui::GetMainViewport()->GetCenter();
        ImGui::SetNextWindowPos(
            center, ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
        ImGui::SetNextWindowSize(
            scaled(ImVec2(520.0f, 0.0f)), ImGuiCond_Appearing);

        if (ImGui::BeginPopupModal(
                POPUP_ID, nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
            ImGui::TextUnformatted(mTitle.c_str());
            ImGui::Separator();

            ImGui::SetNextItemWidth(scaled(480.0f));
            const bool enterPressed = ImGui::InputText(
                "##FallbackFilePath",
                mPathBuffer,
                IM_ARRAYSIZE(mPathBuffer),
                ImGuiInputTextFlags_EnterReturnsTrue);

            ImGui::Spacing();
            const bool pathNonEmpty = (mPathBuffer[0] != '\0');
            ImGui::BeginDisabled(!pathNonEmpty);
            const bool okClicked =
                ImGui::Button("OK", scaled(ImVec2(100.0f, 0.0f)));
            ImGui::EndDisabled();

            ImGui::SameLine();
            const bool cancelClicked =
                ImGui::Button("Cancel", scaled(ImVec2(100.0f, 0.0f)));

            if ((okClicked || (enterPressed && pathNonEmpty)) && pathNonEmpty) {
                const std::string selected(mPathBuffer);
                auto              cb = std::move(mOnAccept);
                mOnAccept            = nullptr;
                ImGui::CloseCurrentPopup();
                if (cb)
                    cb(selected);
            }
            else if (cancelClicked) {
                mOnAccept = nullptr;
                ImGui::CloseCurrentPopup();
            }

            ImGui::EndPopup();
        }
    }
};

} // namespace vcl::imgui

#endif // VCL_IMGUI_GUI_FILE_DIALOG_FALLBACK_MODAL_H
