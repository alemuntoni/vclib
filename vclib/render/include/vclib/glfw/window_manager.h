// VCLib - Visual Computing Library
// Copyright (C) 2021-2027 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_GLFW_WINDOW_MANAGER_H
#define VCL_GLFW_WINDOW_MANAGER_H

#include "detail/glfw_window.h"
#include "input.h"

#include <vclib/render/concepts/render_app.h>
#include <vclib/render/window_managers.h>
#include <vclib/space/core/point.h>

#include <string>

namespace vcl::glfw {

template<typename DerivedRenderApp>
class WindowManager : public detail::GlfwWindow
{
    // double click management
    static constexpr int NO_BUTTON = GLFW_MOUSE_BUTTON_LAST + 1;

    // delta time between two clicks
    static constexpr double DOUBLE_CLICK_TIME_SECS   = 0.25;
    static constexpr double DOUBLE_CLICK_DIST_PIXELS = 4.0; // pixels?

    double  mLastPressedTime   = 0.0;
    int     mLastPressedButton = NO_BUTTON;
    Point2d mLastPressedPos    = {0, 0};

public:
    /**
     * @brief The ParentType is the type of the parent class. It is used to
     * initialize the base class (if any). In the glfw::WindowManager, the
     * parent class is void and it is not managed.
     */
    using ParentType = void;

    /**
     * @brief The WINDOW_MANAGER_ID is the ID of the window manager. It is used
     * to identify the window manager implementation (if necessary) by the
     * DerivedRenderApp class.
     */
    static const uint WINDOW_MANAGER_ID = WindowManagerId::GLFW_WINDOW;

    // The window and its context are ready when the constructor returns.
    static constexpr bool DEFER_RENDER_INIT = false;

    WindowManager(ParentType* parent = nullptr) :
            WindowManager("", 1024, 768, parent)
    {
    }

    /**
     * @brief Creates the GLFW window.
     *
     * @throws std::runtime_error if no vcl::glfw::Application exists, or if
     * the window cannot be created.
     */
    WindowManager(
        const std::string& windowTitle,
        uint               width  = 1024,
        uint               height = 768,
        ParentType*               = nullptr) :
            detail::GlfwWindow(windowTitle, width, height)
    {
        static_assert(
            RenderAppConcept<DerivedRenderApp>,
            "The DerivedRenderApp must satisfy the RenderAppConcept.");
    }

    ~WindowManager() override = default;

    // required by the WindowManagerConcept
    // because when the Canvas draws, then it requires the WindowManger to
    // update. Here is empty because Application::exec() paints every window
    // at each iteration of its loop.
    void update() {}

    void setContinuousRedraw(bool enabled) { (void) enabled; }

    // WindowManagerBase interface implementation
    void paint() override
    {
        runInRenderContext([this] {
            DerivedRenderApp::WM::paint(derived());
#ifdef VCLIB_RENDER_BACKEND_OPENGL2
            glfwSwapBuffers(mWindow);
#endif
        });
    }

private:
    void destroyWindow() override
    {
        if (mWindow) {
            // the render resources must be released while the window is valid
            // (and, with OpenGL, while its context is current); the window is
            // destroyed also when that throws
            try {
                runInRenderContext(
                    [this] { DerivedRenderApp::WM::close(derived()); });
            }
            catch (...) {
                cleanup();
                throw;
            }
            cleanup();
        }
    }

public:
    // WindowManagerBase GLFW callback interface implementation
    void onGlfwFramebufferSize(int width, int height) override
    {
        runInRenderContext(
            [&] { DerivedRenderApp::WM::resize(derived(), width, height); });
    }

    void onGlfwContentScale(float xscale, float yscale) override
    {
        mScaleX = xscale;
        mScaleY = yscale;

        int width, height;
        glfwGetFramebufferSize(mWindow, &width, &height);
        runInRenderContext(
            [&] { DerivedRenderApp::WM::resize(derived(), width, height); });
    }

    void onGlfwKey(int key, int, int action, int mods) override
    {
        // Fix modifiers: some GLFW backends (e.g., X11, Wayland) may report
        // incorrect modifier states when the modifier key itself is
        // pressed/released: https://github.com/glfw/glfw/issues/1630
        mods = fixKeyboardMods(key, action, mods);

        // GLFW modifiers are always set
        DerivedRenderApp::WM::setModifiers(
            derived(), glfw::fromGLFW((glfw::KeyboardModifiers) mods));

        vcl::Key::Enum k = glfw::fromGLFW((glfw::Key) key);

        if (action == GLFW_PRESS || action == GLFW_REPEAT) {
            DerivedRenderApp::WM::keyPress(derived(), k);
        }
        else if (action == GLFW_RELEASE) {
            DerivedRenderApp::WM::keyRelease(derived(), k);
        }
    }

    void onGlfwMouseButton(int button, int action, int mods) override
    {
        vcl::MouseButton::Enum btn = glfw::fromGLFW((glfw::MouseButton) button);

        DerivedRenderApp::WM::setModifiers(
            derived(), glfw::fromGLFW((glfw::KeyboardModifiers) mods));

        double rawX = 0.0, rawY = 0.0;
        glfwGetCursorPos(mWindow, &rawX, &rawY);
        const Point2d pos = toPhysicalCursorPos(rawX, rawY);

        if (action == GLFW_PRESS) {
            // handle double click
            const double timeSeconds = glfwGetTime();

            if (timeSeconds - mLastPressedTime < DOUBLE_CLICK_TIME_SECS &&
                button == mLastPressedButton &&
                (mLastPressedPos - pos).norm() < DOUBLE_CLICK_DIST_PIXELS) {
                mLastPressedTime   = 0.0;
                mLastPressedButton = NO_BUTTON;
                DerivedRenderApp::WM::mouseDoubleClick(
                    derived(), btn, pos.x(), pos.y());
            }
            else {
                mLastPressedTime   = timeSeconds;
                mLastPressedButton = button;
                mLastPressedPos    = pos;
                DerivedRenderApp::WM::mousePress(
                    derived(), btn, pos.x(), pos.y());
            }
        }
        else if (action == GLFW_RELEASE) {
            DerivedRenderApp::WM::mouseRelease(
                derived(), btn, pos.x(), pos.y());
        }
    }

    void onGlfwCursorPos(double xpos, double ypos) override
    {
        const Point2d pos = toPhysicalCursorPos(xpos, ypos);
        DerivedRenderApp::WM::mouseMove(derived(), pos.x(), pos.y());
    }

    void onGlfwScroll(double xoffset, double yoffset) override
    {
        // This is ok for macOS
        // TODO: check other platforms
        // TODO: check if content scale must be used
        const double TO_PIXEL_FACTOR = 10;
        DerivedRenderApp::WM::mouseScroll(
            derived(), xoffset * TO_PIXEL_FACTOR, yoffset * TO_PIXEL_FACTOR);
    }

private:
    auto* derived() { return static_cast<DerivedRenderApp*>(this); }

    const auto* derived() const
    {
        return static_cast<const DerivedRenderApp*>(this);
    }

    static int fixKeyboardMods(int key, int action, int mods)
    {
        switch (key) {
        case GLFW_KEY_LEFT_SHIFT:
        case GLFW_KEY_RIGHT_SHIFT:
            return (action != GLFW_RELEASE) ? mods | GLFW_MOD_SHIFT :
                                              mods & (~GLFW_MOD_SHIFT);
        case GLFW_KEY_LEFT_CONTROL:
        case GLFW_KEY_RIGHT_CONTROL:
            return (action != GLFW_RELEASE) ? mods | GLFW_MOD_CONTROL :
                                              mods & (~GLFW_MOD_CONTROL);
        case GLFW_KEY_LEFT_ALT:
        case GLFW_KEY_RIGHT_ALT:
            return (action != GLFW_RELEASE) ? mods | GLFW_MOD_ALT :
                                              mods & (~GLFW_MOD_ALT);
        case GLFW_KEY_LEFT_SUPER:
        case GLFW_KEY_RIGHT_SUPER:
            return (action != GLFW_RELEASE) ? mods | GLFW_MOD_SUPER :
                                              mods & (~GLFW_MOD_SUPER);
        default: break;
        }

        return mods;
    }
};

} // namespace vcl::glfw

#endif // VCL_GLFW_WINDOW_MANAGER_H
