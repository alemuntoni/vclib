// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_IMGUI_FILE_DIALOG_H
#define VCL_IMGUI_FILE_DIALOG_H

#include <vclib/render/window_managers.h>

#include <string>
#include <vector>

namespace vcl::imgui {

/**
 * @brief File type filter entry for native file dialogs.
 */
struct FileFilter
{
    /// Human-readable filter label (e.g. "Image Files").
    std::string name;

    /// Comma-separated extension list without dots (e.g. "png,jpg,jpeg,bmp").
    std::string spec;
};

/**
 * @brief Optional native parent window handle passed to OS file dialogs so they
 * stay modal above the host window when supported.
 */
struct FileDialogParentWindow
{
    void*                  handle          = nullptr;
    NativeWindowHandleType type            = NativeWindowHandleType::DEFAULT;
    bool                   isCocoaNSWindow = false;
};

/**
 * @brief Configuration options for `openFileDialog()` and `saveFileDialog()`.
 */
struct FileDialogOptions
{
    /// Optional custom dialog window title.
    std::string title;

    /// Initial directory path (ignored if empty or non-existent).
    std::string defaultPath;

    /// Suggested default filename for save dialogs (ignored by open dialogs).
    std::string defaultName;

    /// Extension filters offered to the user.
    std::vector<FileFilter> filters;

    /// Optional parent window handle for OS modal attachment.
    FileDialogParentWindow parentWindow;
};

/**
 * @brief Outcome status of a native OS file dialog call.
 */
enum class FileDialogStatus {
    /// The user selected a file path.
    OK,
    /// The user dismissed/cancelled the dialog.
    CANCELLED,
    /// Native dialogs are disabled at compile time or failed at runtime.
    UNAVAILABLE,
};

/**
 * @brief Result returned by `openFileDialog()` and `saveFileDialog()`.
 */
struct FileDialogResult
{
    FileDialogStatus status = FileDialogStatus::UNAVAILABLE;
    std::string      path;

    explicit operator bool() const { return status == FileDialogStatus::OK; }
};

/**
 * @brief Returns true if native OS file dialogs (NFDe) were compiled in.
 */
bool hasNativeFileDialog();

/**
 * @brief Opens a blocking native OS single-file open dialog.
 *
 * @warning Must NOT be called while inside `ImGui::NewFrame()..ImGui::Render()`
 * or `QWidget::paintEvent()` / `paintGL()`. Schedule calls through
 * `DockWindowT::deferAction()` / `ImGuiDockDrawer::deferAction()`.
 *
 * @param[in] options: Dialog title, initial folder, filters, and parent handle.
 * @return Result containing `OK` + path, `CANCELLED`, or `UNAVAILABLE`.
 */
FileDialogResult openFileDialog(const FileDialogOptions& options = {});

/**
 * @brief Opens a blocking native OS single-file save dialog.
 *
 * @warning Must NOT be called while inside `ImGui::NewFrame()..ImGui::Render()`
 * or `QWidget::paintEvent()` / `paintGL()`. Schedule calls through
 * `DockWindowT::deferAction()` / `ImGuiDockDrawer::deferAction()`.
 *
 * @param[in] options: Dialog title, initial folder, default name, filters, and
 * parent handle.
 * @return Result containing `OK` + path, `CANCELLED`, or `UNAVAILABLE`.
 */
FileDialogResult saveFileDialog(const FileDialogOptions& options = {});

} // namespace vcl::imgui

#endif // VCL_IMGUI_FILE_DIALOG_H
