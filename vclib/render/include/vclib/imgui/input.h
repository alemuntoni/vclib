// VCLib - Visual Computing Library
// Copyright (C) 2021-2027 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_IMGUI_INPUT_H
#define VCL_IMGUI_INPUT_H

#include <vclib/render/input.h>

#include <imgui/imgui.h>

#include <span>

namespace vcl::imgui {

/**
 * @brief Converts an `ImGuiMouseButton` (`ImGuiMouseButton_Left`, `_Right`,
 * `_Middle`) to `vcl::MouseButton::Enum`.
 */
vcl::MouseButton::Enum fromImGui(ImGuiMouseButton button);

/**
 * @brief Converts an `ImGuiKey` to `vcl::Key::Enum` (returns `vcl::Key::UNKNOWN`
 * for keys without a VCLib mapping).
 */
vcl::Key::Enum fromImGui(ImGuiKey key);

/**
 * @brief Extracts `vcl::KeyModifiers` from an `ImGuiIO` state, matching
 * `vcl::glfw::fromGLFW()` / `vcl::qt::fromQt()` conventions across platforms
 * (including macOS Command/Control mapping).
 */
vcl::KeyModifiers modifiersFromImGui(const ImGuiIO& io);

/**
 * @brief Returns the list of all `ImGuiKey` values that map to a valid
 * `vcl::Key::Enum` (useful for polling pressed/released keys per frame).
 */
std::span<const ImGuiKey> mappedImGuiKeys();

} // namespace vcl::imgui

#endif // VCL_IMGUI_INPUT_H
