// VCLib - Visual Computing Library
// Copyright (C) 2021-2027 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_GLFW_DETAIL_GLFW_WINDOW_H
#define VCL_GLFW_DETAIL_GLFW_WINDOW_H

#include "window_manager_native.h"

#ifdef VCLIB_RENDER_BACKEND_OPENGL2
#include "context_restorer.h"
#endif

#include <vclib/glfw/application.h>
#include <vclib/render/window_managers.h>
#include <vclib/space/core/point.h>

#include <GLFW/glfw3.h>

#include <stdexcept>
#include <string>

namespace vcl::glfw::detail {

/**
 * @brief Shared non-template base for GLFW top-level windows registered with
 * `vcl::glfw::Application` (used by `glfw::WindowManager` and
 * `imgui::GlfwMainWindow`).
 *
 * Manages native `GLFWwindow*` creation/destruction, OpenGL 2 context sharing
 * or bgfx context initialization, content scaling, `Application` registration,
 * and rendering context activation.
 */
class GlfwWindow : public WindowManagerBase
{
    std::string mTitle;

protected:
    // the actual GLFW window handle and content scaling factors
    GLFWwindow* mWindow = nullptr;
    float       mScaleX = 1.0f; // content scaling
    float       mScaleY = 1.0f;

public:
    /**
     * @brief Creates the GLFW window and registers it with
     * `vcl::glfw::Application`.
     *
     * @throws std::runtime_error if no `vcl::glfw::Application` exists, or if
     * the window cannot be created.
     */
    GlfwWindow(
        const std::string& windowTitle,
        uint               width  = 1024,
        uint               height = 768) : mTitle(windowTitle)
    {
        // force Application check
        auto* glfwApp = Application::instance();
        if (!glfwApp) {
            throw std::runtime_error(
                "A vcl::glfw::Application must be created before any GLFW "
                "window");
        }

#if defined(VCLIB_RENDER_BACKEND_BGFX)
        glfwApp->initBgfxContext();
        glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
        glfwWindowHint(GLFW_RESIZABLE, GLFW_TRUE);
#if defined(__APPLE__)
        glfwWindowHint(GLFW_COCOA_RETINA_FRAMEBUFFER, GLFW_TRUE);
#endif
#elif defined(VCLIB_RENDER_BACKEND_OPENGL2)
        glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 2);
        glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 1);
        glfwWindowHint(GLFW_RESIZABLE, GLFW_TRUE);
#endif

        glfwWindowHint(GLFW_SCALE_TO_MONITOR, GLFW_TRUE);

#ifdef VCLIB_RENDER_BACKEND_OPENGL2
        mWindow = createContextWindow(
            width, height, windowTitle.c_str(), glfwApp->openGLShareWindow());
#else
        mWindow = glfwCreateWindow(
            width, height, windowTitle.c_str(), nullptr, nullptr);
#endif
        if (!mWindow)
            throw std::runtime_error("Failed to create the GLFW window");

        // get content scale (e.g. for macOS retina displays)
        glfwGetWindowContentScale(mWindow, &mScaleX, &mScaleY);

        glfwApp->registerWindow(this);
    }

    ~GlfwWindow() override
    {
        if (Application::instance()) {
            Application::instance()->unregisterWindow(this);
        }
        cleanup();
    }

    GlfwWindow(const GlfwWindow&)            = delete;
    GlfwWindow& operator=(const GlfwWindow&) = delete;
    GlfwWindow(GlfwWindow&&)                 = delete;
    GlfwWindow& operator=(GlfwWindow&&)      = delete;

    const std::string& windowTitle() const { return mTitle; }

    void setWindowTitle(const std::string& title)
    {
        mTitle = title;
        glfwSetWindowTitle(mWindow, mTitle.c_str());
    }

    uint width() const
    {
        int width, height;
        glfwGetWindowSize(mWindow, &width, &height);
        return width;
    }

    uint height() const
    {
        int width, height;
        glfwGetWindowSize(mWindow, &width, &height);
        return height;
    }

    Point2<uint> framebufferSize() const
    {
        int width = 0, height = 0;
        glfwGetFramebufferSize(mWindow, &width, &height);
        return Point2<uint>(
            width > 0 ? uint(width) : 0u,
            height > 0 ? uint(height) : 0u);
    }

    void resize(uint width, uint height)
    {
        glfwSetWindowSize(mWindow, width, height);
    }

    void show() { glfwShowWindow(mWindow); }

    void hide() { glfwHideWindow(mWindow); }

    void showMaximized()
    {
        glfwMaximizeWindow(mWindow);
        show();
    }

    /**
     * @brief Returns true if the window is minimized (i.e. iconified), false
     * otherwise.
     * @return true if the window is minimized, false otherwise.
     */
    bool isMinimized() const
    {
        return glfwGetWindowAttrib(mWindow, GLFW_ICONIFIED);
    }

    Point2f dpiScale() const { return Point2f(mScaleX, mScaleY); }

    void* winId() const { return WindowManagerNative::winId(mWindow); }

    static void* displayId() { return WindowManagerNative::displayId(); }

    static vcl::NativeWindowHandleType handleType()
    {
        return WindowManagerNative::handleType();
    }

    // Calls fn with the rendering context of the window current when applicable
    // (OpenGL), then restores the previous one.
    void runInRenderContext(auto&& fn)
    {
#ifdef VCLIB_RENDER_BACKEND_OPENGL2
        ContextRestorer restorer;
        if (mWindow)
            glfwMakeContextCurrent(mWindow);
#endif
        fn();
    }

    bool shouldClose() const override { return glfwWindowShouldClose(mWindow); }

    GLFWwindow* glfwWindow() const override { return mWindow; }

protected:
    Point2d toPhysicalCursorPos(double xpos, double ypos) const
    {
#if defined(__APPLE__)
        // macOS has coherent coordinates with content scale
        xpos *= mScaleX;
        ypos *= mScaleY;
#elif defined(__linux__)
        // Wayland on Linux requires scaling to match framebuffer dimensions
        if (handleType() == vcl::NativeWindowHandleType::WAYLAND) {
            xpos *= mScaleX;
            ypos *= mScaleY;
        }
#endif
        return Point2d(xpos, ypos);
    }

    void cleanup()
    {
        if (mWindow) {
#ifdef VCLIB_RENDER_BACKEND_OPENGL2
            destroyContextWindow(mWindow);
#else
            glfwDestroyWindow(mWindow);
#endif
            mWindow = nullptr;
        }
    }
};

} // namespace vcl::glfw::detail

#endif // VCL_GLFW_DETAIL_GLFW_WINDOW_H
