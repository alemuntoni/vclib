// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_IMGUI_GUI_SCREENSHOT_MODAL_H
#define VCL_IMGUI_GUI_SCREENSHOT_MODAL_H

#include "../file_dialog.h"
#include "../icons_codicons.h"
#include "../imgui_helpers.h"

#include <imgui/imgui.h>

#include <algorithm>
#include <cstring>
#include <filesystem>
#include <functional>
#include <string>

namespace vcl::imgui {

/**
 * @brief Modal ImGui dialog for saving a viewport screenshot with an optional
 * resolution multiplier and a native OS file-picker Browse button.
 *
 * This is the ImGui counterpart of `vcl::qt::ScreenShotDialog`.
 */
class ScreenshotModal
{
    bool        mPendingOpen         = false;
    char        mFilePathBuffer[1024] = "";
    std::string mLastFilename        = "screenshot.png";
    int         mMultiplier          = 1;

    std::function<void()>                          mOnBrowse;
    std::function<void(const std::string&, uint)>  mOnSave;

public:
    ScreenshotModal() = default;

    /**
     * @brief Sets the callback invoked when the user clicks "Browse..." to
     * open the native OS save file dialog.
     */
    void setOnBrowseCallback(std::function<void()> callback)
    {
        mOnBrowse = std::move(callback);
    }

    /**
     * @brief Sets the callback invoked when the user confirms saving.
     *
     * Receives the destination file path and the selected resolution
     * multiplier (`>= 1`).
     */
    void setOnSaveCallback(
        std::function<void(const std::string&, uint)> callback)
    {
        mOnSave = std::move(callback);
    }

    /**
     * @brief Schedules the modal to open on the next overlay draw, pre-filling
     * the destination path from @p initialDirectory and the last used filename.
     *
     * @param[in] initialDirectory: Default directory (e.g. from
     * `vcl::dialogDirectory("SaveScreenshot")`).
     * @param[in] defaultFilename: Fallback filename when none was set yet.
     */
    void open(
        const std::string& initialDirectory,
        const std::string& defaultFilename = "screenshot.png")
    {
        if (mLastFilename.empty()) {
            mLastFilename =
                defaultFilename.empty() ? "screenshot.png" : defaultFilename;
        }

        std::filesystem::path fullPath;
        if (!initialDirectory.empty()) {
            fullPath = std::filesystem::path(initialDirectory) / mLastFilename;
        }
        else {
            fullPath = std::filesystem::path(mLastFilename);
        }

        setFilePath(fullPath.string());
        mPendingOpen = true;
    }

    /**
     * @brief Updates the destination file path shown in the modal (e.g. after
     * returning from the native OS file picker).
     */
    void setFilePath(const std::string& path)
    {
        std::strncpy(
            mFilePathBuffer, path.c_str(), sizeof(mFilePathBuffer) - 1);
        mFilePathBuffer[sizeof(mFilePathBuffer) - 1] = '\0';

        const std::filesystem::path p(path);
        if (p.has_filename() && !p.filename().empty()) {
            mLastFilename = p.filename().string();
        }
    }

    /// Returns the currently entered destination file path.
    std::string filePath() const { return std::string(mFilePathBuffer); }

    /// Returns the currently selected screen multiplier (`1..10`).
    uint multiplier() const { return static_cast<uint>(std::max(1, mMultiplier)); }

    /**
     * @brief Draws the screenshot modal if open. Should be called from the
     * host window's overlay callback.
     *
     * @param[in] viewportWidthPx: Current 3D viewport width in physical pixels.
     * @param[in] viewportHeightPx: Current 3D viewport height in physical
     * pixels.
     * @param[in] nestedOverlay: Optional callback invoked inside the modal's
     * popup stack (before `ImGui::EndPopup()`) so child modals such as
     * `FileDialogFallbackModal` can open above Screenshot without dismissing
     * it.
     */
    void draw(
        uint                         viewportWidthPx,
        uint                         viewportHeightPx,
        const std::function<void()>& nestedOverlay = {})
    {
        static constexpr const char* POPUP_ID =
            ICON_CI_DEVICE_CAMERA " Save Screenshot###VCLibSaveScreenshot";

        if (mPendingOpen) {
            ImGui::OpenPopup(POPUP_ID);
            mPendingOpen = false;
        }

        const ImVec2 center = ImGui::GetMainViewport()->GetCenter();
        ImGui::SetNextWindowPos(
            center, ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
        ImGui::SetNextWindowSize(
            scaled(ImVec2(540.0f, 0.0f)), ImGuiCond_Appearing);

        bool openModal = true;
        if (ImGui::BeginPopupModal(
                POPUP_ID, &openModal, ImGuiWindowFlags_AlwaysAutoResize)) {
            ImGui::TextUnformatted("Output File");
            const bool showBrowse =
                static_cast<bool>(mOnBrowse) && hasNativeFileDialog();
            const float browseBtnW = showBrowse ? scaled(104.0f) : 0.0f;
            const float spacing =
                showBrowse ? ImGui::GetStyle().ItemSpacing.x : 0.0f;
            ImGui::SetNextItemWidth(
                std::max(scaled(200.0f), scaled(510.0f) - browseBtnW - spacing));
            const bool enterPressed = ImGui::InputText(
                "##ScreenshotFilePath",
                mFilePathBuffer,
                IM_ARRAYSIZE(mFilePathBuffer),
                ImGuiInputTextFlags_EnterReturnsTrue);
            const bool pathInputDeactivated = ImGui::IsItemDeactivated();

            if (showBrowse) {
                ImGui::SameLine();
                if (ImGui::Button(
                        ICON_CI_FOLDER " Browse...",
                        ImVec2(browseBtnW, 0.0f))) {
                    mOnBrowse();
                }
            }

            ImGui::Spacing();
            ImGui::RowLabel("Screen Multiplier:");
#ifdef VCLIB_RENDER_BACKEND_BGFX
            ImGui::SetNextItemWidth(scaled(160.0f));
            ImGui::SliderInt("##ScreenshotMultiplier", &mMultiplier, 1, 10, "%dx");
            mMultiplier = std::clamp(mMultiplier, 1, 10);
#else
            mMultiplier = 1;
            ImGui::BeginDisabled();
            ImGui::SetNextItemWidth(scaled(160.0f));
            ImGui::SliderInt("##ScreenshotMultiplier", &mMultiplier, 1, 10, "%dx");
            ImGui::EndDisabled();
            ImGui::SameLine();
            ImGui::TextDisabled("(BGFX only)");
#endif

            if (viewportWidthPx > 0 && viewportHeightPx > 0) {
                const uint outW =
                    viewportWidthPx * static_cast<uint>(mMultiplier);
                const uint outH =
                    viewportHeightPx * static_cast<uint>(mMultiplier);
                ImGui::TextDisabled(
                    "Output resolution: %u x %u px", outW, outH);
            }

            ImGui::Spacing();
            ImGui::Separator();
            ImGui::Spacing();

            const bool pathNonEmpty = (mFilePathBuffer[0] != '\0');
            ImGui::BeginDisabled(!pathNonEmpty);
            const bool saveClicked = ImGui::Button(
                ICON_CI_SAVE " Save", scaled(ImVec2(110.0f, 0.0f)));
            ImGui::EndDisabled();

            ImGui::SameLine();
            const bool cancelClicked =
                ImGui::Button("Cancel", scaled(ImVec2(110.0f, 0.0f)));

            const bool escapeClose =
                ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows) &&
                !ImGui::IsAnyItemActive() && !pathInputDeactivated &&
                ImGui::IsKeyPressed(ImGuiKey_Escape);

            bool closed = false;
            if ((saveClicked || (enterPressed && pathNonEmpty)) &&
                pathNonEmpty) {
                std::filesystem::path p(mFilePathBuffer);
                if (!p.has_filename() || p.filename().empty()) {
                    p /= mLastFilename.empty() ? "screenshot.png" :
                                                 mLastFilename;
                }
                else if (p.extension().empty()) {
                    p += ".png";
                }
                else if (p.extension() == ".") {
                    p += "png";
                }

                const std::string outPath = p.string();
                if (p.has_filename() && !p.filename().empty()) {
                    mLastFilename = p.filename().string();
                }
                const uint mult = static_cast<uint>(std::max(1, mMultiplier));
                ImGui::CloseCurrentPopup();
                closed = true;
                if (mOnSave) {
                    mOnSave(outPath, mult);
                }
            }
            else if (cancelClicked || !openModal || escapeClose) {
                ImGui::CloseCurrentPopup();
                closed = true;
            }

            if (!closed && nestedOverlay) {
                nestedOverlay();
            }

            ImGui::EndPopup();
        }
    }
};

} // namespace vcl::imgui

#endif // VCL_IMGUI_GUI_SCREENSHOT_MODAL_H
