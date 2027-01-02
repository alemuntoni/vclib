// VCLib - Visual Computing Library
// Copyright (C) 2021-2027 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_IMGUI_MAIN_WINDOW_BASE_H
#define VCL_IMGUI_MAIN_WINDOW_BASE_H

#include <vclib/imgui/panel_manager.h>
#include <vclib/render/canvas_surface.h>
#include <vclib/space/core/color.h>
#include <vclib/space/core/point.h>

#ifdef VCLIB_RENDER_BACKEND_BGFX
#include <bgfx/bgfx.h>
#endif

#include <imgui/imgui.h>

#include <cstddef>
#include <deque>
#include <functional>
#include <string>
#include <vector>

namespace vcl::imgui {

/**
 * @brief Descriptor for a dockable GUI panel hosted inside `MainWindowBase`.
 */
struct DockPanel
{
    /// ImGui window title (may include a `###StableID` suffix).
    std::string title;

    /// Optional display label for `drawViewMenuItems()` (defaults to `title`
    /// without any `###` suffix when empty).
    std::string menuLabel;

    /// Default docking position used by the built-in DockBuilder layout.
    DockArea defaultArea = DockArea::LEFT;

    /// Whether the panel is currently visible.
    bool visible = true;

    /// Whether the panel title bar displays a close button ('X').
    bool closable = true;

    /// Whether `drawViewMenuItems()` includes a toggle entry for this panel.
    bool showInViewMenu = true;

    /// Additional `ImGuiWindowFlags` passed to `ImGui::Begin()`.
    ImGuiWindowFlags windowFlags = ImGuiWindowFlags_None;

    /// Content draw callback invoked between `ImGui::Begin()` and `End()`.
    std::function<void()> drawCallback;
};

/**
 * @brief Windowing-agnostic Dear ImGui dock host (counterpart of `QMainWindow`
 * without any dependency on GLFW or Qt).
 *
 * Owns an `ImGuiContext`, a full-window transparent `DockSpace`, dockable GUI
 * panels (`DockPanel`), menu/status/overlay hooks, layout persistence (`.ini`),
 * and non-owning references to embedded 3D `RenderApp<PanelManager, ...>`
 * panels (`PanelBase`).
 *
 * Concrete subclasses (such as `GlfwMainWindow` or headless test hosts) supply
 * the native window / surface lifecycle and the ImGui platform/renderer frame
 * hooks, then call `renderFrame()` to run each frame in the canonical order:
 * 1. CPU ImGui pass (`NewFrame`, `DockSpace`, GUI panels, 3D panel rectangles
 *    and ImGui-driven input polling via `InvisibleButton`, `ImGui::Render`);
 * 2. Deferred input dispatch to 3D panels (outside `Begin`/`End`);
 * 3. GPU render pass (host background clear -> visible 3D panels -> ImGui draw
 *    data on top -> host frame submission).
 */
class MainWindowBase : public PanelHost
{
public:
    using LayoutBuilderFn =
        std::function<void(ImGuiID dockSpaceId, const ImVec2& dockSpaceSize)>;

private:
    enum class EventKind {
        MOUSE_MOVE,
        MOUSE_PRESS,
        MOUSE_RELEASE,
        MOUSE_DOUBLE_CLICK,
        MOUSE_SCROLL,
        KEY_PRESS,
        KEY_RELEASE,
    };

    struct PendingPanelEvent
    {
        PanelBase*        panel  = nullptr;
        EventKind         kind   = EventKind::MOUSE_MOVE;
        KeyModifiers      mods   = {KeyModifier::NO_MODIFIER};
        MouseButton::Enum button = MouseButton::NO_BUTTON;
        Key::Enum         key    = Key::UNKNOWN;
        double            x      = 0.0;
        double            y      = 0.0;
    };

    ImGuiContext* mContext = nullptr;

    std::string mIniFilename;
    Color       mBackgroundColor = Color(30, 30, 30, 255);

    std::vector<PanelBase*> mPanels;
    PanelBase*              mFocusedPanel = nullptr;

    // std::deque preserves element references across addDockPanel() calls, so
    // stateful mutable drawCallbacks keep their state and adding panels during
    // draw never invalidates pointers.
    std::deque<DockPanel> mDockPanels;

    std::function<void()> mMenuBarCallback;
    std::function<void()> mStatusBarCallback;
    std::function<void()> mOverlayCallback;
    LayoutBuilderFn       mDefaultLayoutBuilder;

    bool mLayoutInitialized    = false;
    bool mResetLayoutRequested = false;

    std::vector<PendingPanelEvent> mPendingEvents;
    std::vector<PanelBase*>        mContinuousRedrawPanels;

public:
    MainWindowBase() = default;

    ~MainWindowBase() override;

    MainWindowBase(const MainWindowBase&)            = delete;
    MainWindowBase& operator=(const MainWindowBase&) = delete;
    MainWindowBase(MainWindowBase&&)                 = delete;
    MainWindowBase& operator=(MainWindowBase&&)      = delete;

    // --- Panel management (embedded 3D RenderApps) ---

    /// Attaches an embedded `RenderApp<PanelManager, ...>` panel to this host.
    void addPanel(PanelBase& panel);

    /// Returns the non-owning list of embedded 3D panels registered with this
    /// host.
    const std::vector<PanelBase*>& panels() const { return mPanels; }

    /// Returns the embedded 3D panel currently receiving keyboard shortcuts, or
    /// `nullptr`.
    PanelBase* focusedPanel() const { return mFocusedPanel; }

    /// Sets the embedded 3D panel that receives keyboard shortcuts.
    void setFocusedPanel(PanelBase* panel);

    // --- Dockable GUI panels ---

    /// Adds a dockable GUI panel and returns its index.
    std::size_t addDockPanel(DockPanel panel);

    /// Returns the registered GUI dock panels.
    std::deque<DockPanel>& dockPanels() { return mDockPanels; }

    const std::deque<DockPanel>& dockPanels() const { return mDockPanels; }

    /// Looks up a registered GUI dock panel by `title` or `menuLabel`.
    DockPanel* findDockPanel(const std::string& titleOrLabel);

    const DockPanel* findDockPanel(const std::string& titleOrLabel) const;

    /**
     * @brief Draws toggle menu items for visible-in-menu GUI panels plus a
     * "Reset Layout" action. Call inside an open `ImGui::BeginMenu()`.
     */
    void drawViewMenuItems();

    // --- Layout, menus, bars, and appearance ---

    /// Sets the ImGui `.ini` persistence path (empty string disables `.ini`).
    void setIniFilename(const std::string& filename);

    /// Returns the configured ImGui `.ini` path (empty if disabled).
    const std::string& iniFilename() const { return mIniFilename; }

    /// Sets the clear color used for the host window background.
    void setBackgroundColor(const Color& color);

    /// Returns the clear color used for the host window background.
    const Color& backgroundColor() const { return mBackgroundColor; }

    /// Sets a callback invoked inside `ImGui::BeginMainMenuBar()` / `End()`.
    void setMenuBarCallback(std::function<void()> callback);

    /// Sets a callback invoked inside a fixed bottom status bar strip.
    void setStatusBarCallback(std::function<void()> callback);

    /// Sets a callback invoked after all panels (for modals/popups/overlays).
    void setOverlayCallback(std::function<void()> callback);

    /// Overrides the default DockBuilder initial layout routine.
    void setDefaultLayoutBuilder(LayoutBuilderFn builder);

    /// Rebuilds the default DockBuilder layout on the next rendered frame.
    void resetLayout();

    /// Returns the ImGui context owned by this window (or `nullptr` if not yet
    /// initialized / already shut down).
    ImGuiContext* imguiContext() const { return mContext; }

    // --- PanelHost interface ---

    void registerPanel(PanelBase* panel) override;
    void unregisterPanel(PanelBase* panel) override;

    void onPanelContinuousRedrawChanged(
        PanelBase* panel,
        bool       enabled) override;

protected:
    /// Creates and configures the owned `ImGuiContext` (enabling docking,
    /// keyboard navigation, modern style and fonts) and leaves it current.
    void initImGuiContext();

    /// Destroys the owned `ImGuiContext` (call after shutting down ImGui
    /// platform/renderer backends).
    void shutdownImGuiContext();

    /**
     * @brief Closes and detaches all registered embedded 3D panels in reverse
     * order (exception-safe). Must be called inside the host's rendering
     * context before shutting down ImGui and destroying the native surface.
     */
    void closePanels();

    /// Runs one complete CPU-ImGui + input-dispatch + GPU-render frame.
    void renderFrame();

    /// Returns true if at least one attached panel requests continuous redraw.
    bool anyPanelContinuousRedraw() const
    {
        return !mContinuousRedrawPanels.empty();
    }

    /// Override to react when aggregated panel continuous-redraw changes.
    virtual void onContinuousRedrawChanged(bool enabled) { (void) enabled; }

    // --- Hooks implemented by concrete host subclasses ---

    virtual void          beginPlatformImGuiFrame()                  = 0;
    virtual void          beginRendererImGuiFrame()                  = 0;
    virtual void          renderImGuiDrawData(ImDrawData* drawData)  = 0;
    virtual ParentSurface hostRenderSurface() const                  = 0;
    virtual void          clearHostSurface(const Color& clearColor)  = 0;
    virtual void          submitHostFrame()                          = 0;

#ifdef VCLIB_RENDER_BACKEND_BGFX
    virtual bgfx::ViewId hostBackgroundViewId() const = 0;
#endif

private:
    bool isPanelRegistered(const PanelBase* panel) const;

    void buildDockUI(const ParentSurface& hostSurface);

    void drawDockSpace(const ImVec2& dockPos, const ImVec2& dockSize);

    void buildDefaultLayout(ImGuiID dockSpaceId, const ImVec2& dockSize);

    bool drawEmbeddedPanelWindow(
        PanelBase&           panel,
        const ParentSurface& hostSurface);

    void pollKeyboardEvents(bool anyPanelItemActive);

    void dispatchPendingPanelEvents();

    static std::string displayLabelFor(const DockPanel& panel);
};

} // namespace vcl::imgui

#endif // VCL_IMGUI_MAIN_WINDOW_BASE_H
