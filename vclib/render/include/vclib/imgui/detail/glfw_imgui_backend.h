// VCLib - Visual Computing Library
// Copyright (C) 2021-2027 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_IMGUI_DETAIL_GLFW_IMGUI_BACKEND_H
#define VCL_IMGUI_DETAIL_GLFW_IMGUI_BACKEND_H

#ifdef VCLIB_WITH_GLFW

#include <imgui/imgui.h>

#include <imgui/backends/imgui_impl_glfw.h>

#include <GLFW/glfw3.h>

namespace vcl::imgui::detail {

/**
 * @brief Initializes the Dear ImGui GLFW backend for @p window without letting
 * it overwrite the cursor-position callback (VCLib feeds logical cursor
 * positions via `forwardGlfwCursorPosToImGui()` so HiDPI scaling matches on
 * Windows, X11, Wayland, and macOS).
 */
inline void initGlfwImGui(GLFWwindow* window)
{
    GLFWcursorposfun cursorPosCallback =
        glfwSetCursorPosCallback(window, nullptr);
#ifdef VCLIB_RENDER_BACKEND_OPENGL2
    ImGui_ImplGlfw_InitForOpenGL(window, true);
#elif defined(VCLIB_RENDER_BACKEND_BGFX)
    ImGui_ImplGlfw_InitForOther(window, true);
#endif
    glfwSetCursorPosCallback(window, cursorPosCallback);
}

inline void shutdownGlfwImGui()
{
    ImGui_ImplGlfw_Shutdown();
}

/**
 * @brief Starts the frame of the GLFW ImGui backend, normalizing HiDPI
 * coordinates so ImGui always works in logical pixels across all platforms.
 *
 * On Windows and X11, `ImGui_ImplGlfw_NewFrame()` reports physical pixels:
 * this helper moves the monitor content scale from `io.DisplaySize` to
 * `io.DisplayFramebufferScale`. On macOS and Wayland the scale returned by
 * `ImGui_ImplGlfw_GetContentScaleForWindow()` is 1.
 */
inline void newGlfwImGuiFrame(GLFWwindow* window)
{
    float scale = ImGui_ImplGlfw_GetContentScaleForWindow(window);
    if (scale <= 0.0f) // some virtual monitors
        scale = 1.0f;

    ImGuiIO& io = ImGui::GetIO();
    // the backend moves the mouse to this position, when ImGui asks for it
    const ImVec2 mousePos = io.MousePos;
    if (io.WantSetMousePos)
        io.MousePos = ImVec2(mousePos.x * scale, mousePos.y * scale);
    ImGui_ImplGlfw_NewFrame();
    io.MousePos = mousePos;

    io.DisplaySize.x /= scale;
    io.DisplaySize.y /= scale;
    io.DisplayFramebufferScale.x *= scale;
    io.DisplayFramebufferScale.y *= scale;

    // When the mouse didn't enter a focused window, ImGui reads its position by
    // itself, in physical pixels: the last one given counts.
    if (glfwGetWindowAttrib(window, GLFW_FOCUSED)) {
        double x = 0.0;
        double y = 0.0;
        glfwGetCursorPos(window, &x, &y);
        io.AddMousePosEvent(float(x) / scale, float(y) / scale);
    }
}

/**
 * @brief Converts a cursor position in physical framebuffer pixels to ImGui's
 * logical pixel space and feeds it to @p context.
 */
inline void forwardGlfwCursorPosToImGui(
    ImGuiContext* context,
    double        physX,
    double        physY)
{
    ImGui::SetCurrentContext(context);
    ImGuiIO&    io = ImGui::GetIO();
    const float sx =
        io.DisplayFramebufferScale.x > 0.0f ? io.DisplayFramebufferScale.x : 1.0f;
    const float sy =
        io.DisplayFramebufferScale.y > 0.0f ? io.DisplayFramebufferScale.y : 1.0f;
    io.AddMousePosEvent(float(physX) / sx, float(physY) / sy);
}

} // namespace vcl::imgui::detail

#endif // VCLIB_WITH_GLFW

#endif // VCL_IMGUI_DETAIL_GLFW_IMGUI_BACKEND_H
