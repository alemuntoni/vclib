// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#include <vclib/render/settings/dialog_directories.h>

#include <vclib/base.h>
#include <vclib/render/settings.h>

#include <nlohmann/json.hpp>

#include <cstdlib>
#include <filesystem>
#include <fstream>

namespace vcl {

namespace {

std::string resolveSettingsPath(const std::string& settingsFilePath)
{
    if (!settingsFilePath.empty()) {
        return settingsFilePath;
    }
    const std::filesystem::path configDir = vcl::appConfigDirectory("vclib");
    return (configDir / vcl::RENDER_SETTINGS_FILE_NAME).string();
}

std::string defaultHomeDirectory()
{
#if defined(_WIN32)
    if (const char* userProfile = std::getenv("USERPROFILE");
        userProfile && *userProfile) {
        return userProfile;
    }
#else
    if (const char* home = std::getenv("HOME"); home && *home) {
        return home;
    }
#endif
    std::error_code ec;
    const auto      cwd = std::filesystem::current_path(ec);
    return ec ? std::string() : cwd.string();
}

} // namespace

std::string dialogDirectory(
    const std::string& dialogId,
    const std::string& settingsFilePath)
{
    const std::string filePath = resolveSettingsPath(settingsFilePath);

    std::ifstream in(filePath);
    if (in.is_open()) {
        nlohmann::json j;
        try {
            in >> j;
            if (j.contains("DialogDirectories") &&
                j["DialogDirectories"].is_object() &&
                j["DialogDirectories"].contains(dialogId) &&
                j["DialogDirectories"][dialogId].is_string()) {
                std::string dir =
                    j["DialogDirectories"][dialogId].get<std::string>();
                if (!dir.empty()) {
                    return dir;
                }
            }
        }
        catch (...) {
            // Ignore parse errors and fall back to default directory.
        }
    }

    return defaultHomeDirectory();
}

void setDialogDirectory(
    const std::string& dialogId,
    const std::string& dir,
    const std::string& settingsFilePath)
{
    if (dir.empty())
        return;

    const std::string filePath = resolveSettingsPath(settingsFilePath);

    nlohmann::json j;
    std::ifstream  in(filePath);
    if (in.is_open()) {
        try {
            in >> j;
        }
        catch (...) {
            j = nlohmann::json::object();
        }
        in.close();
    }

    if (!j.is_object()) {
        j = nlohmann::json::object();
    }
    if (!j.contains("DialogDirectories") || !j["DialogDirectories"].is_object()) {
        j["DialogDirectories"] = nlohmann::json::object();
    }

    j["DialogDirectories"][dialogId] = dir;

    const std::filesystem::path parentDir =
        std::filesystem::path(filePath).parent_path();
    if (!parentDir.empty()) {
        std::error_code ec;
        std::filesystem::create_directories(parentDir, ec);
    }

    std::ofstream out(filePath);
    if (out.is_open()) {
        out << j.dump(4);
    }
}

} // namespace vcl
