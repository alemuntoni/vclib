// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#include <vclib/imgui/file_dialog.h>

#ifdef VCLIB_WITH_NFDE
#include <nfd.h>

#include <filesystem>
#endif

namespace vcl::imgui {

#ifdef VCLIB_WITH_NFDE

namespace {

class NfdSession
{
    bool mInitialized = false;

public:
    NfdSession() : mInitialized(NFD_Init() == NFD_OKAY) {}

    ~NfdSession()
    {
        NFD_ClearError();
        if (mInitialized) {
            NFD_Quit();
        }
    }

    NfdSession(const NfdSession&)            = delete;
    NfdSession& operator=(const NfdSession&) = delete;

    bool isValid() const { return mInitialized; }
};

nfdwindowhandle_t toNfdParentWindow(const FileDialogParentWindow& parent)
{
    nfdwindowhandle_t out {NFD_WINDOW_HANDLE_TYPE_UNSET, nullptr};
    if (!parent.handle)
        return out;

#if defined(_WIN32)
    out.type   = NFD_WINDOW_HANDLE_TYPE_WINDOWS;
    out.handle = parent.handle;
#elif defined(__APPLE__)
    if (parent.isCocoaNSWindow) {
        out.type   = NFD_WINDOW_HANDLE_TYPE_COCOA;
        out.handle = parent.handle;
    }
#elif defined(__linux__)
    // NFD_WAYLAND is disabled in VCLib builds to avoid linking
    // libwayland-client; only pass X11 Window IDs as parent handles.
    if (parent.type == NativeWindowHandleType::DEFAULT) {
        out.type   = NFD_WINDOW_HANDLE_TYPE_X11;
        out.handle = parent.handle;
    }
#endif
    return out;
}

std::vector<nfdu8filteritem_t> buildNfdFilters(
    const std::vector<FileFilter>& filters)
{
    std::vector<nfdu8filteritem_t> out;
    out.reserve(filters.size());
    for (const auto& f : filters) {
        if (!f.spec.empty()) {
            out.push_back(nfdu8filteritem_t {f.name.c_str(), f.spec.c_str()});
        }
    }
    return out;
}

const nfdu8char_t* resolveExistingDirectory(const std::string& path)
{
    if (path.empty())
        return nullptr;

    std::error_code ec;
    if (std::filesystem::exists(path, ec)) {
        return path.c_str();
    }
    return nullptr;
}

FileDialogResult takeResult(nfdresult_t res, nfdu8char_t* outPath)
{
    if (res == NFD_OKAY && outPath != nullptr) {
        std::string result(outPath);
        NFD_FreePathU8(outPath);
        return {FileDialogStatus::OK, std::move(result)};
    }
    if (res == NFD_CANCEL) {
        return {FileDialogStatus::CANCELLED, {}};
    }
    return {FileDialogStatus::UNAVAILABLE, {}};
}

} // namespace

bool hasNativeFileDialog()
{
    return true;
}

FileDialogResult openFileDialog(const FileDialogOptions& options)
{
    NfdSession session;
    if (!session.isValid())
        return {FileDialogStatus::UNAVAILABLE, {}};

    const auto filters = buildNfdFilters(options.filters);

    nfdopendialogu8args_t args {};
    args.filterList   = filters.empty() ? nullptr : filters.data();
    args.filterCount  = static_cast<nfdfiltersize_t>(filters.size());
    args.defaultPath  = resolveExistingDirectory(options.defaultPath);
    args.parentWindow = toNfdParentWindow(options.parentWindow);
    args.title        = options.title.empty() ? nullptr : options.title.c_str();

    nfdu8char_t*      outPath = nullptr;
    const nfdresult_t res     = NFD_OpenDialogU8_With(&outPath, &args);
    return takeResult(res, outPath);
}

FileDialogResult saveFileDialog(const FileDialogOptions& options)
{
    NfdSession session;
    if (!session.isValid())
        return {FileDialogStatus::UNAVAILABLE, {}};

    const auto filters = buildNfdFilters(options.filters);

    nfdsavedialogu8args_t args {};
    args.filterList   = filters.empty() ? nullptr : filters.data();
    args.filterCount  = static_cast<nfdfiltersize_t>(filters.size());
    args.defaultPath  = resolveExistingDirectory(options.defaultPath);
    args.defaultName =
        options.defaultName.empty() ? nullptr : options.defaultName.c_str();
    args.parentWindow = toNfdParentWindow(options.parentWindow);
    args.title        = options.title.empty() ? nullptr : options.title.c_str();

    nfdu8char_t*      outPath = nullptr;
    const nfdresult_t res     = NFD_SaveDialogU8_With(&outPath, &args);
    return takeResult(res, outPath);
}

#else // !VCLIB_WITH_NFDE

bool hasNativeFileDialog()
{
    return false;
}

FileDialogResult openFileDialog(const FileDialogOptions&)
{
    return {FileDialogStatus::UNAVAILABLE, {}};
}

FileDialogResult saveFileDialog(const FileDialogOptions&)
{
    return {FileDialogStatus::UNAVAILABLE, {}};
}

#endif // VCLIB_WITH_NFDE

} // namespace vcl::imgui
