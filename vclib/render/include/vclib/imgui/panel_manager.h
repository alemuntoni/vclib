// VCLib - Visual Computing Library
// Copyright (C) 2021-2027 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_IMGUI_PANEL_MANAGER_H
#define VCL_IMGUI_PANEL_MANAGER_H

#include <vclib/render/canvas_surface.h>
#include <vclib/render/concepts/render_app.h>
#include <vclib/render/input.h>
#include <vclib/render/window_managers.h>

#include <vclib/space/core/point.h>

#ifdef VCLIB_RENDER_BACKEND_BGFX
#include <vclib/bgfx/context.h>
#include <vclib/bgfx/surface.h>
#endif

#include <cmath>
#include <cstdint>
#include <memory>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>

namespace vcl::imgui {

/**
 * @brief Default docking location for an ImGui panel or embedded 3D viewport
 * panel when building the initial DockSpace layout.
 */
enum class DockArea {
    CENTER,
    LEFT,
    RIGHT,
    TOP,
    BOTTOM,
    FLOATING
};

class MainWindowBase;
class PanelBase;

/**
 * @brief Windowing-agnostic host interface implemented by `MainWindowBase` and
 * used by `PanelManager` to access host services (DPI scale, repaint requests,
 * rendering context activation, continuous redraw, and panel registration)
 * without depending on GLFW or Qt.
 */
class PanelHost
{
public:
    virtual ~PanelHost() = default;

    virtual void registerPanel(PanelBase* panel)   = 0;
    virtual void unregisterPanel(PanelBase* panel) = 0;

    virtual Point2f hostDpiScale() const    = 0;
    virtual bool    hostIsMinimized() const = 0;
    virtual void    requestHostUpdate()     = 0;

    virtual void runInHostRenderContext(
        void (*fn)(void*),
        void* userData) = 0;

    template<typename Fn>
    void runInContext(Fn&& fn)
    {
        using FnType = std::remove_reference_t<Fn>;
        auto* ptr    = std::addressof(fn);
        runInHostRenderContext(
            [](void* userData) { (*static_cast<FnType*>(userData))(); },
            const_cast<void*>(static_cast<const void*>(ptr)));
    }

    virtual void onPanelContinuousRedrawChanged(
        PanelBase* panel,
        bool       enabled) = 0;
};

/**
 * @brief Non-template base class for any `RenderApp<imgui::PanelManager, ...>`
 * embedded inside an ImGui `MainWindowBase`.
 *
 * Holds panel docking metadata, last known physical rectangle, ImGui drag
 * tracking state, and (on BGFX) an offscreen `SurfaceBGFX` used automatically
 * when the panel floats over other ImGui windows.
 */
class PanelBase
{
    friend class MainWindowBase;

protected:
    PanelHost*  mHost             = nullptr;
    std::string mTitle;
    DockArea    mDefaultDockArea  = DockArea::CENTER;
    bool        mClosable         = false;
    bool        mOpen             = true;
    bool        mVisible          = false;
    bool        mFloating         = false;
    bool        mInitialized      = false;
    bool        mClosed           = false;
    bool        mContinuousRedraw = false;
    CanvasRect  mArea;

    // Input drag/move state maintained by MainWindowBase across frames.
    uint8_t mHeldButtons       = 0;
    double  mLastLocalMouseX   = -1.0;
    double  mLastLocalMouseY   = -1.0;
    bool    mHasLastLocalMouse = false;

#ifdef VCLIB_RENDER_BACKEND_BGFX
    SurfaceBGFX  mFloatingSurface;
    Point2<uint> mFloatingSize = {0, 0};
#endif

public:
    PanelBase() = default;

    virtual ~PanelBase()
    {
#ifdef VCLIB_RENDER_BACKEND_BGFX
        releaseFloatingSurface();
#endif
    }

    PanelBase(const PanelBase&)            = delete;
    PanelBase& operator=(const PanelBase&) = delete;
    PanelBase(PanelBase&&)                 = delete;
    PanelBase& operator=(PanelBase&&)      = delete;

    /// Returns the ImGui window title of this panel.
    const std::string& panelTitle() const { return mTitle; }

    /// Returns the default DockArea used by the initial layout builder.
    DockArea defaultDockArea() const { return mDefaultDockArea; }

    /// Sets the default DockArea used by the initial layout builder.
    void setDefaultDockArea(DockArea area) { mDefaultDockArea = area; }

    /// Returns true if the panel title bar shows a close button ('X').
    bool isClosable() const { return mClosable; }

    /// Enables or disables the close button ('X') on the panel title bar.
    void setClosable(bool closable) { mClosable = closable; }

    /// Returns true if the panel is currently open (not closed via 'X').
    bool isOpen() const { return mOpen; }

    /// Opens or closes the panel and requests a host repaint.
    void setOpen(bool open)
    {
        if (mOpen == open)
            return;
        mOpen = open;
        if (!mOpen)
            clearInputState();
        if (mHost != nullptr)
            mHost->requestHostUpdate();
    }

    /// Returns true if the panel was visible (open, not collapsed, non-empty
    /// area) in the last rendered frame.
    bool isVisible() const { return mVisible; }

    /// Returns true if the panel was floating (undocked) in the last frame.
    bool isFloating() const { return mFloating; }

    /// Returns the panel content rectangle in host physical pixels (top-left
    /// origin).
    const CanvasRect& panelArea() const { return mArea; }

    /// Returns true if this panel is currently attached to a `PanelHost`.
    bool isAttached() const { return mHost != nullptr; }

    /// Returns true if `RenderApp::WM::init()` has been called on this panel.
    bool isInitialized() const { return mInitialized; }

    /// Returns true if this panel has been closed.
    bool isClosed() const { return mClosed; }

    /// Returns true if this panel has requested continuous redraw.
    bool isContinuousRedrawEnabled() const { return mContinuousRedraw; }

    /**
     * @brief Attaches an unattached panel to @p host (useful when the panel
     * was default-constructed without passing a parent to the constructor).
     *
     * @throws std::logic_error if the panel is already attached to another
     * host or has already been closed.
     */
    void attachToHost(PanelHost* host)
    {
        if (host == nullptr || host == mHost)
            return;
        if (mHost != nullptr) {
            throw std::logic_error(
                "vcl::imgui::PanelBase: panel is already attached to a host.");
        }
        if (mClosed) {
            throw std::logic_error(
                "vcl::imgui::PanelBase: cannot attach a closed panel.");
        }
        mHost = host;
        mHost->registerPanel(this);
        if (mContinuousRedraw)
            mHost->onPanelContinuousRedrawChanged(this, true);
    }

protected:
    void clearInputState()
    {
        mHeldButtons       = 0;
        mHasLastLocalMouse = false;
    }

#ifdef VCLIB_RENDER_BACKEND_BGFX
    bgfx::FrameBufferHandle ensureFloatingSurface(const Point2<uint>& size)
    {
        if (size.x() == 0 || size.y() == 0) {
            releaseFloatingSurface();
            return BGFX_INVALID_HANDLE;
        }
        if (!bgfx::isValid(mFloatingSurface.frameBuffer()) ||
            mFloatingSize != size) {
            mFloatingSurface.resize(size, hostViewId());
            mFloatingSize = size;
        }
        return mFloatingSurface.frameBuffer();
    }

    bgfx::TextureHandle floatingColorTexture() const
    {
        const bgfx::FrameBufferHandle fbh = mFloatingSurface.frameBuffer();
        if (bgfx::isValid(fbh))
            return bgfx::getTexture(fbh, 0);
        return BGFX_INVALID_HANDLE;
    }

    void releaseFloatingSurface()
    {
        const bgfx::FrameBufferHandle fbh = mFloatingSurface.release();
        if (bgfx::isValid(fbh) && Context::isInitialized())
            bgfx::destroy(fbh);
        mFloatingSize = {0, 0};
    }
#endif

private:
    void detachFromHost()
    {
        mHost    = nullptr;
        mVisible = false;
        clearInputState();
    }

#ifdef VCLIB_RENDER_BACKEND_BGFX
    virtual bgfx::ViewId hostViewId() const = 0;
#endif

    // Lifecycle & input hooks invoked only by MainWindowBase.
    virtual void hostInit()                                      = 0;
    virtual void hostSetParentSurface(const ParentSurface& surf) = 0;
    virtual void hostPaint()                                     = 0;
    virtual void hostClose()                                     = 0;
    virtual void hostSetModifiers(const KeyModifiers& modifiers) = 0;
    virtual void hostKeyPress(Key::Enum key)                     = 0;
    virtual void hostKeyRelease(Key::Enum key)                   = 0;
    virtual void hostMouseMove(double x, double y)               = 0;
    virtual void hostMousePress(
        MouseButton::Enum button,
        double            x,
        double            y)                                     = 0;
    virtual void hostMouseRelease(
        MouseButton::Enum button,
        double            x,
        double            y)                                     = 0;
    virtual void hostMouseDoubleClick(
        MouseButton::Enum button,
        double            x,
        double            y)                                     = 0;
    virtual void hostMouseScroll(double dx, double dy)           = 0;
};

/**
 * @brief Pure-ImGui `WindowManagerConcept` implementation that embeds a
 * `vcl::RenderApp` as a dockable panel inside an ImGui `MainWindowBase`.
 *
 * Mirrors `vcl::qt::WidgetManager` (embedded inside `QMainWindow`):
 * - `ParentType = PanelHost` (`MainWindowBase` implements `PanelHost`);
 * - `DEFER_RENDER_INIT = true`: initialized by the host inside its rendering
 *   context before the panel's first paint;
 * - When docked, draws directly into an area of the host's surface via
 *   `RenderApp::WM::setParentSurface()` (zero copy on both BGFX and OpenGL 2);
 * - When floating (BGFX only), `PanelBase` manages an offscreen `SurfaceBGFX`
 *   passed to the canvas via `setParentSurface()` and displayed via
 *   `ImGui::Image`.
 *
 * Has zero dependency on GLFW or Qt.
 */
template<typename DerivedRenderApp>
class PanelManager : public PanelBase
{
public:
    using ParentType = PanelHost;

    static const uint WINDOW_MANAGER_ID = WindowManagerId::IMGUI_PANEL;

    // Initialization is deferred until the host initializes the panel inside
    // its rendering context before the first paint.
    static constexpr bool DEFER_RENDER_INIT = true;

    PanelManager(ParentType* parent = nullptr) :
            PanelManager("Panel", 0, 0, parent)
    {
    }

    PanelManager(
        const std::string& windowTitle,
        uint               width  = 0,
        uint               height = 0,
        ParentType*        parent = nullptr)
    {
        (void) width;
        (void) height;
        static_assert(
            RenderAppConcept<DerivedRenderApp>,
            "The DerivedRenderApp must satisfy the RenderAppConcept.");
        mTitle = windowTitle;
        if (parent != nullptr)
            attachToHost(parent);
    }

    ~PanelManager() override
    {
        // ~RenderApp() has already executed wmClose() inside
        // runInRenderContext() while mHost was still valid.
#ifdef VCLIB_RENDER_BACKEND_BGFX
        releaseFloatingSurface();
#endif
        if (mHost != nullptr) {
            PanelHost* h = mHost;
            mHost        = nullptr;
            h->unregisterPanel(this);
        }
    }

    PanelManager(const PanelManager&)            = delete;
    PanelManager& operator=(const PanelManager&) = delete;
    PanelManager(PanelManager&&)                 = delete;
    PanelManager& operator=(PanelManager&&)      = delete;

    const std::string& windowTitle() const { return mTitle; }

    void setWindowTitle(const std::string& title)
    {
        mTitle = title;
        if (mHost != nullptr)
            mHost->requestHostUpdate();
    }

    uint width() const
    {
        const float sx = dpiScale().x();
        if (mArea.width == 0 || sx <= 0.0f)
            return 0;
        return uint(std::lround(double(mArea.width) / double(sx)));
    }

    uint height() const
    {
        const float sy = dpiScale().y();
        if (mArea.height == 0 || sy <= 0.0f)
            return 0;
        return uint(std::lround(double(mArea.height) / double(sy)));
    }

    bool isMinimized() const
    {
        return !mVisible || mArea.empty() ||
               (mHost != nullptr ? mHost->hostIsMinimized() : true);
    }

    Point2f dpiScale() const
    {
        return mHost != nullptr ? mHost->hostDpiScale() : Point2f(1.0f, 1.0f);
    }

    void* winId() const { return nullptr; }

    static void* displayId() { return nullptr; }

    static vcl::NativeWindowHandleType handleType()
    {
        return vcl::NativeWindowHandleType::DEFAULT;
    }

    void update()
    {
        if (mHost != nullptr)
            mHost->requestHostUpdate();
    }

    void setContinuousRedraw(bool enabled)
    {
        if (mContinuousRedraw == enabled)
            return;
        mContinuousRedraw = enabled;
        if (mHost != nullptr)
            mHost->onPanelContinuousRedrawChanged(this, enabled);
    }

    void runInRenderContext(auto&& fn)
    {
        if (mHost != nullptr)
            mHost->runInContext(fn);
        else
            fn();
    }

private:
#ifdef VCLIB_RENDER_BACKEND_BGFX
    bgfx::ViewId hostViewId() const override
    {
        return static_cast<bgfx::ViewId>(
            DerivedRenderApp::DRW::canvasViewId(derived()));
    }
#endif

    void hostInit() override
    {
        if (mInitialized || mClosed)
            return;
        DerivedRenderApp::WM::init(derived());
        mInitialized = true;
    }

    void hostSetParentSurface(const ParentSurface& surface) override
    {
        DerivedRenderApp::WM::setParentSurface(derived(), surface);
    }

    void hostPaint() override { DerivedRenderApp::WM::paint(derived()); }

    void hostClose() override
    {
        if (mClosed)
            return;
        mClosed      = true;
        mInitialized = false;
        mVisible     = false;
        clearInputState();
        try {
            DerivedRenderApp::WM::close(derived());
        }
        catch (...) {
#ifdef VCLIB_RENDER_BACKEND_BGFX
            releaseFloatingSurface();
#endif
            throw;
        }
#ifdef VCLIB_RENDER_BACKEND_BGFX
        releaseFloatingSurface();
#endif
    }

    void hostSetModifiers(const KeyModifiers& modifiers) override
    {
        DerivedRenderApp::WM::setModifiers(derived(), modifiers);
    }

    void hostKeyPress(Key::Enum key) override
    {
        DerivedRenderApp::WM::keyPress(derived(), key);
    }

    void hostKeyRelease(Key::Enum key) override
    {
        DerivedRenderApp::WM::keyRelease(derived(), key);
    }

    void hostMouseMove(double x, double y) override
    {
        DerivedRenderApp::WM::mouseMove(derived(), x, y);
    }

    void hostMousePress(
        MouseButton::Enum button,
        double            x,
        double            y) override
    {
        DerivedRenderApp::WM::mousePress(derived(), button, x, y);
    }

    void hostMouseRelease(
        MouseButton::Enum button,
        double            x,
        double            y) override
    {
        DerivedRenderApp::WM::mouseRelease(derived(), button, x, y);
    }

    void hostMouseDoubleClick(
        MouseButton::Enum button,
        double            x,
        double            y) override
    {
        DerivedRenderApp::WM::mouseDoubleClick(derived(), button, x, y);
    }

    void hostMouseScroll(double dx, double dy) override
    {
        DerivedRenderApp::WM::mouseScroll(derived(), dx, dy);
    }

    auto* derived() { return static_cast<DerivedRenderApp*>(this); }

    const auto* derived() const
    {
        return static_cast<const DerivedRenderApp*>(this);
    }
};

} // namespace vcl::imgui

#endif // VCL_IMGUI_PANEL_MANAGER_H
