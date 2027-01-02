// VCLib - Visual Computing Library
// Copyright (C) 2021-2027 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#include <vclib/imgui/main_window_base.h>

#include <vclib/imgui/input.h>
#include <vclib/imgui/style.h>

#ifdef VCLIB_RENDER_BACKEND_BGFX
#include <vclib/bgfx/context.h>
#include <vclib/bgfx_imgui/imgui_impl_bgfx.h>
#endif

#include <imgui/imgui_internal.h>

#include <algorithm>
#include <cmath>
#include <exception>

namespace vcl::imgui {

namespace {

class ScopedImGuiContext
{
    ImGuiContext* mPrevious = nullptr;
    ImGuiContext* mCurrent  = nullptr;

public:
    explicit ScopedImGuiContext(ImGuiContext* ctx) :
            mPrevious(ImGui::GetCurrentContext()), mCurrent(ctx)
    {
        if (mCurrent != nullptr && mCurrent != mPrevious)
            ImGui::SetCurrentContext(mCurrent);
    }

    ~ScopedImGuiContext()
    {
        if (mCurrent != nullptr && mPrevious != mCurrent)
            ImGui::SetCurrentContext(mPrevious);
    }

    ScopedImGuiContext(const ScopedImGuiContext&)            = delete;
    ScopedImGuiContext& operator=(const ScopedImGuiContext&) = delete;
};

CanvasRect logicalRectToPhysical(
    const ImVec2&       logicalPos,
    const ImVec2&       logicalSize,
    const ImVec2&       viewportPos,
    const ImVec2&       fbScale,
    const Point2<uint>& hostSize)
{
    if (logicalSize.x <= 0.0f || logicalSize.y <= 0.0f || hostSize.x() == 0 ||
        hostSize.y() == 0) {
        return {};
    }

    const float sx = fbScale.x > 0.0f ? fbScale.x : 1.0f;
    const float sy = fbScale.y > 0.0f ? fbScale.y : 1.0f;

    const double rawX0 = double(logicalPos.x - viewportPos.x) * double(sx);
    const double rawY0 = double(logicalPos.y - viewportPos.y) * double(sy);
    const double rawX1 =
        double(logicalPos.x + logicalSize.x - viewportPos.x) * double(sx);
    const double rawY1 =
        double(logicalPos.y + logicalSize.y - viewportPos.y) * double(sy);

    const long x0 = std::clamp(
        std::lround(rawX0), 0l, static_cast<long>(hostSize.x()));
    const long y0 = std::clamp(
        std::lround(rawY0), 0l, static_cast<long>(hostSize.y()));
    const long x1 = std::clamp(
        std::lround(rawX1), 0l, static_cast<long>(hostSize.x()));
    const long y1 = std::clamp(
        std::lround(rawY1), 0l, static_cast<long>(hostSize.y()));

    if (x1 <= x0 || y1 <= y0)
        return {};

    return CanvasRect {
        static_cast<uint>(x0),
        static_cast<uint>(y0),
        static_cast<uint>(x1 - x0),
        static_cast<uint>(y1 - y0)};
}

} // namespace

MainWindowBase::~MainWindowBase()
{
    // Concrete subclasses should call closePanels() inside their rendering
    // context and shutdownImGuiContext() before this destructor runs. As a
    // defensive fallback, detach any remaining panels and destroy any leftover
    // context so nothing retains dangling pointers.
    for (PanelBase* panel : mPanels) {
        if (panel != nullptr)
            panel->detachFromHost();
    }
    mPanels.clear();
    mFocusedPanel = nullptr;
    mContinuousRedrawPanels.clear();

    if (mContext != nullptr)
        shutdownImGuiContext();
}

void MainWindowBase::addPanel(PanelBase& panel)
{
    panel.attachToHost(this);
}

void MainWindowBase::setFocusedPanel(PanelBase* panel)
{
    if (panel == nullptr || isPanelRegistered(panel))
        mFocusedPanel = panel;
}

std::size_t MainWindowBase::addDockPanel(DockPanel panel)
{
    const std::size_t idx = mDockPanels.size();
    mDockPanels.push_back(std::move(panel));
    requestHostUpdate();
    return idx;
}

DockPanel* MainWindowBase::findDockPanel(const std::string& titleOrLabel)
{
    for (DockPanel& panel : mDockPanels) {
        if (panel.title == titleOrLabel || panel.menuLabel == titleOrLabel ||
            displayLabelFor(panel) == titleOrLabel) {
            return &panel;
        }
    }
    return nullptr;
}

const DockPanel* MainWindowBase::findDockPanel(
    const std::string& titleOrLabel) const
{
    for (const DockPanel& panel : mDockPanels) {
        if (panel.title == titleOrLabel || panel.menuLabel == titleOrLabel ||
            displayLabelFor(panel) == titleOrLabel) {
            return &panel;
        }
    }
    return nullptr;
}

void MainWindowBase::drawViewMenuItems()
{
    bool anyItem = false;
    for (DockPanel& panel : mDockPanels) {
        if (!panel.showInViewMenu)
            continue;
        anyItem = true;
        const std::string label = displayLabelFor(panel);
        if (ImGui::MenuItem(label.c_str(), nullptr, &panel.visible))
            requestHostUpdate();
    }

    if (anyItem)
        ImGui::Separator();

    if (ImGui::MenuItem("Reset Layout"))
        resetLayout();
}

void MainWindowBase::setIniFilename(const std::string& filename)
{
    mIniFilename = filename;
    if (mContext != nullptr) {
        ScopedImGuiContext guard(mContext);
        ImGui::GetIO().IniFilename =
            mIniFilename.empty() ? nullptr : mIniFilename.c_str();
    }
}

void MainWindowBase::setBackgroundColor(const Color& color)
{
    mBackgroundColor = color;
    requestHostUpdate();
}

void MainWindowBase::setMenuBarCallback(std::function<void()> callback)
{
    mMenuBarCallback = std::move(callback);
}

void MainWindowBase::setStatusBarCallback(std::function<void()> callback)
{
    mStatusBarCallback = std::move(callback);
}

void MainWindowBase::setOverlayCallback(std::function<void()> callback)
{
    mOverlayCallback = std::move(callback);
}

void MainWindowBase::setDefaultLayoutBuilder(LayoutBuilderFn builder)
{
    mDefaultLayoutBuilder = std::move(builder);
}

void MainWindowBase::resetLayout()
{
    mResetLayoutRequested = true;
    requestHostUpdate();
}

void MainWindowBase::registerPanel(PanelBase* panel)
{
    if (panel == nullptr || isPanelRegistered(panel))
        return;
    mPanels.push_back(panel);
    if (mFocusedPanel == nullptr)
        mFocusedPanel = panel;
    requestHostUpdate();
}

void MainWindowBase::unregisterPanel(PanelBase* panel)
{
    if (panel == nullptr)
        return;
    std::erase(mPanels, panel);
    if (mFocusedPanel == panel)
        mFocusedPanel = mPanels.empty() ? nullptr : mPanels.front();

    const bool wasContinuous = !mContinuousRedrawPanels.empty();
    std::erase(mContinuousRedrawPanels, panel);
    const bool isContinuous = !mContinuousRedrawPanels.empty();
    if (wasContinuous != isContinuous)
        onContinuousRedrawChanged(isContinuous);

    std::erase_if(mPendingEvents, [panel](const PendingPanelEvent& ev) {
        return ev.panel == panel;
    });
    requestHostUpdate();
}

void MainWindowBase::onPanelContinuousRedrawChanged(
    PanelBase* panel,
    bool       enabled)
{
    if (panel == nullptr)
        return;

    const bool wasContinuous = !mContinuousRedrawPanels.empty();
    if (enabled) {
        if (std::find(
                mContinuousRedrawPanels.begin(),
                mContinuousRedrawPanels.end(),
                panel) == mContinuousRedrawPanels.end()) {
            mContinuousRedrawPanels.push_back(panel);
        }
    }
    else {
        std::erase(mContinuousRedrawPanels, panel);
    }

    const bool isContinuous = !mContinuousRedrawPanels.empty();
    if (wasContinuous != isContinuous)
        onContinuousRedrawChanged(isContinuous);
}

void MainWindowBase::initImGuiContext()
{
    IMGUI_CHECKVERSION();
    mContext = ImGui::CreateContext();
    ImGui::SetCurrentContext(mContext);

    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
    io.IniFilename = mIniFilename.empty() ? nullptr : mIniFilename.c_str();

    setupModernStyle();
    setupModernFonts(16.0f);
}

void MainWindowBase::shutdownImGuiContext()
{
    if (mContext == nullptr)
        return;

    ImGuiContext* previous = ImGui::GetCurrentContext();
    ImGui::SetCurrentContext(mContext);
    ImGui::DestroyContext(mContext);
    if (previous != mContext)
        ImGui::SetCurrentContext(previous);
    mContext = nullptr;
}

void MainWindowBase::closePanels()
{
    std::exception_ptr firstError;

    // Close in reverse registration order while detaching each panel first so
    // an exception or nested destruction cannot double-close or invalidate
    // iterators.
    while (!mPanels.empty()) {
        PanelBase* panel = mPanels.back();
        mPanels.pop_back();
        if (panel == nullptr)
            continue;
        try {
            panel->hostClose();
        }
        catch (...) {
            if (!firstError)
                firstError = std::current_exception();
        }
        panel->detachFromHost();
    }

    mFocusedPanel = nullptr;
    mPendingEvents.clear();
    if (!mContinuousRedrawPanels.empty()) {
        mContinuousRedrawPanels.clear();
        onContinuousRedrawChanged(false);
    }

    if (firstError)
        std::rethrow_exception(firstError);
}

void MainWindowBase::renderFrame()
{
    if (mContext == nullptr)
        return;

    ScopedImGuiContext ctxGuard(mContext);

    ImGuiIO& io    = ImGui::GetIO();
    io.IniFilename = mIniFilename.empty() ? nullptr : mIniFilename.c_str();

    // --- Phase 1: CPU ImGui frame (layout, GUI panels, 3D panel areas & input)
    beginRendererImGuiFrame();
    beginPlatformImGuiFrame();
    ImGui::NewFrame();

    mPendingEvents.clear();
    const ParentSurface hostSurface = hostRenderSurface();
    buildDockUI(hostSurface);

    ImGui::Render();

    // --- Phase 2: Deliver collected panel input events outside Begin/End
    dispatchPendingPanelEvents();

    // --- Phase 3: GPU render pass (background -> 3D panels -> ImGui -> submit)
    clearHostSurface(mBackgroundColor);

    std::vector<PanelBase*> panelsSnapshot = mPanels;
#ifdef VCLIB_RENDER_BACKEND_BGFX
    std::vector<bgfx::ViewId> dockedViews;
    dockedViews.reserve(panelsSnapshot.size());
#endif
    for (PanelBase* panel : panelsSnapshot) {
        if (!isPanelRegistered(panel) || panel->isClosed())
            continue;
        if (!panel->isVisible() || panel->panelArea().empty())
            continue;

        if (!panel->isInitialized())
            panel->hostInit();

        ParentSurface ps;
#ifdef VCLIB_RENDER_BACKEND_BGFX
        if (panel->isFloating()) {
            const bgfx::FrameBufferHandle fbh =
                panel->ensureFloatingSurface(panel->panelArea().size());
            if (!bgfx::isValid(fbh))
                continue;
            ps.size        = panel->panelArea().size();
            ps.area        = {0, 0, ps.size.x(), ps.size.y()};
            ps.frameBuffer = fbh;
        }
        else {
            ps      = hostSurface;
            ps.area = panel->panelArea();
            dockedViews.push_back(panel->hostViewId());
        }
#else
        ps      = hostSurface;
        ps.area = panel->panelArea();
#endif
        panel->hostSetParentSurface(ps);
        panel->hostPaint();
    }

#ifdef VCLIB_RENDER_BACKEND_BGFX
    const bgfx::ViewId bgView = hostBackgroundViewId();
    if (Context::isInitialized() && Context::instance().isValidViewId(bgView))
        Context::instance().orderViewsAfter(bgView, dockedViews);
#endif

    renderImGuiDrawData(ImGui::GetDrawData());
    submitHostFrame();
}

bool MainWindowBase::isPanelRegistered(const PanelBase* panel) const
{
    return std::find(mPanels.begin(), mPanels.end(), panel) != mPanels.end();
}

void MainWindowBase::buildDockUI(const ParentSurface& hostSurface)
{
    const ImGuiViewport* viewport = ImGui::GetMainViewport();

    float topOffset = 0.0f;
    if (mMenuBarCallback) {
        if (ImGui::BeginMainMenuBar()) {
            topOffset = ImGui::GetWindowSize().y;
            mMenuBarCallback();
            ImGui::EndMainMenuBar();
        }
    }

    float bottomOffset = 0.0f;
    if (mStatusBarCallback) {
        const float statusHeight =
            ImGui::GetFrameHeight() + ImGui::GetStyle().WindowPadding.y * 0.5f;
        bottomOffset = statusHeight;

        ImGui::SetNextWindowPos(ImVec2(
            viewport->Pos.x,
            viewport->Pos.y + viewport->Size.y - statusHeight));
        ImGui::SetNextWindowSize(ImVec2(viewport->Size.x, statusHeight));
        ImGui::SetNextWindowViewport(viewport->ID);

        ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(8.0f, 2.0f));
        const ImGuiWindowFlags statusFlags =
            ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
            ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoScrollbar |
            ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoDocking |
            ImGuiWindowFlags_NoBringToFrontOnFocus |
            ImGuiWindowFlags_NoNavFocus;
        if (ImGui::Begin("##MainStatusBar", nullptr, statusFlags)) {
            mStatusBarCallback();
        }
        ImGui::End();
        ImGui::PopStyleVar(3);
    }

    const ImVec2 dockPos(viewport->Pos.x, viewport->Pos.y + topOffset);
    const ImVec2 dockSize(
        std::max(0.0f, viewport->Size.x),
        std::max(0.0f, viewport->Size.y - topOffset - bottomOffset));

    drawDockSpace(dockPos, dockSize);

    // Draw registered dockable GUI panels by index (safe against additions
    // during draw callbacks, preserves stateful mutable lambdas in place).
    for (std::size_t i = 0; i < mDockPanels.size(); ++i) {
        DockPanel& panel = mDockPanels[i];
        if (!panel.visible)
            continue;

        bool* openPtr = panel.closable ? &panel.visible : nullptr;
        if (ImGui::Begin(panel.title.c_str(), openPtr, panel.windowFlags)) {
            if (panel.drawCallback)
                panel.drawCallback();
        }
        ImGui::End();
    }

    // Draw embedded 3D panels and collect their mouse/wheel events.
    bool                    anyPanelItemActive = false;
    std::vector<PanelBase*> panelsSnapshot     = mPanels;
    for (PanelBase* panel : panelsSnapshot) {
        if (!isPanelRegistered(panel) || panel->isClosed())
            continue;
        if (drawEmbeddedPanelWindow(*panel, hostSurface))
            anyPanelItemActive = true;
    }

    // Keep focused panel pointing to a visible panel when possible so keyboard
    // shortcuts work immediately on startup without requiring an initial click.
    if (mFocusedPanel == nullptr || !isPanelRegistered(mFocusedPanel) ||
        !mFocusedPanel->isVisible()) {
        mFocusedPanel = nullptr;
        for (PanelBase* panel : mPanels) {
            if (panel != nullptr && panel->isVisible()) {
                mFocusedPanel = panel;
                break;
            }
        }
    }

    if (mOverlayCallback)
        mOverlayCallback();

    pollKeyboardEvents(anyPanelItemActive);
}

void MainWindowBase::drawDockSpace(
    const ImVec2& dockPos,
    const ImVec2& dockSize)
{
    const ImGuiViewport* viewport = ImGui::GetMainViewport();

    ImGui::SetNextWindowPos(dockPos);
    ImGui::SetNextWindowSize(dockSize);
    ImGui::SetNextWindowViewport(viewport->ID);

    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
    ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));

    const ImGuiWindowFlags hostFlags =
        ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoCollapse |
        ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoNavFocus |
        ImGuiWindowFlags_NoDocking | ImGuiWindowFlags_NoBackground;

    ImGui::Begin("##MainDockSpaceHost", nullptr, hostFlags);
    ImGui::PopStyleColor();
    ImGui::PopStyleVar(3);

    const ImGuiID dockSpaceId = ImGui::GetID("##MainDockSpace");

    if (dockSize.x > 1.0f && dockSize.y > 1.0f) {
        const bool hasExistingNode =
            ImGui::DockBuilderGetNode(dockSpaceId) != nullptr;
        if (mResetLayoutRequested ||
            (!mLayoutInitialized && !hasExistingNode)) {
            if (mDefaultLayoutBuilder)
                mDefaultLayoutBuilder(dockSpaceId, dockSize);
            else
                buildDefaultLayout(dockSpaceId, dockSize);
            mLayoutInitialized    = true;
            mResetLayoutRequested = false;
        }
        else if (!mLayoutInitialized && hasExistingNode) {
            mLayoutInitialized = true;
        }
    }

    // Transparent DockSpace background so docked 3D canvases show through.
    ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
    ImGui::PushStyleColor(
        ImGuiCol_DockingEmptyBg, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
    ImGui::DockSpace(dockSpaceId, ImVec2(0.0f, 0.0f), ImGuiDockNodeFlags_None);
    ImGui::PopStyleColor(2);

    ImGui::End();
}

void MainWindowBase::buildDefaultLayout(
    ImGuiID       dockSpaceId,
    const ImVec2& dockSize)
{
    ImGui::DockBuilderRemoveNode(dockSpaceId);
    ImGui::DockBuilderAddNode(dockSpaceId, ImGuiDockNodeFlags_DockSpace);
    ImGui::DockBuilderSetNodeSize(dockSpaceId, dockSize);

    auto hasArea = [&](DockArea area) {
        for (const DockPanel& p : mDockPanels) {
            if (p.defaultArea == area)
                return true;
        }
        for (const PanelBase* p : mPanels) {
            if (p != nullptr && p->defaultDockArea() == area)
                return true;
        }
        return false;
    };

    ImGuiID centerId = dockSpaceId;
    ImGuiID topId    = 0;
    ImGuiID bottomId = 0;
    ImGuiID leftId   = 0;
    ImGuiID rightId  = 0;

    if (hasArea(DockArea::TOP)) {
        ImGui::DockBuilderSplitNode(
            centerId, ImGuiDir_Up, 0.12f, &topId, &centerId);
    }
    if (hasArea(DockArea::LEFT)) {
        ImGui::DockBuilderSplitNode(
            centerId, ImGuiDir_Left, 0.22f, &leftId, &centerId);
    }
    if (hasArea(DockArea::RIGHT)) {
        ImGui::DockBuilderSplitNode(
            centerId, ImGuiDir_Right, 0.30f, &rightId, &centerId);
    }
    if (hasArea(DockArea::BOTTOM)) {
        ImGui::DockBuilderSplitNode(
            centerId, ImGuiDir_Down, 0.22f, &bottomId, &centerId);
    }

    auto nodeFor = [&](DockArea area) -> ImGuiID {
        switch (area) {
        case DockArea::CENTER: return centerId;
        case DockArea::LEFT: return leftId;
        case DockArea::RIGHT: return rightId;
        case DockArea::TOP: return topId;
        case DockArea::BOTTOM: return bottomId;
        case DockArea::FLOATING: return 0;
        }
        return 0;
    };

    for (const DockPanel& p : mDockPanels) {
        const ImGuiID node = nodeFor(p.defaultArea);
        if (node != 0)
            ImGui::DockBuilderDockWindow(p.title.c_str(), node);
    }
    for (const PanelBase* p : mPanels) {
        if (p == nullptr)
            continue;
        const ImGuiID node = nodeFor(p->defaultDockArea());
        if (node != 0)
            ImGui::DockBuilderDockWindow(p->panelTitle().c_str(), node);
    }

    ImGui::DockBuilderFinish(dockSpaceId);
}

bool MainWindowBase::drawEmbeddedPanelWindow(
    PanelBase&           panel,
    const ParentSurface& hostSurface)
{
    if (!panel.mOpen) {
        panel.mVisible  = false;
        panel.mFloating = false;
        panel.mArea     = {};
        panel.clearInputState();
#ifdef VCLIB_RENDER_BACKEND_BGFX
        panel.releaseFloatingSurface();
#endif
        return false;
    }

    ImGuiWindowFlags flags =
        ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse;
#ifdef VCLIB_RENDER_BACKEND_BGFX
    // Docked panels are transparent so the direct-to-backbuffer 3D render
    // shows through; floating panels draw an opaque ImGui::Image instead.
    if (!panel.mFloating)
        flags |= ImGuiWindowFlags_NoBackground;
#else
    flags |= ImGuiWindowFlags_NoBackground;
#endif

    ImGui::SetNextWindowSize(ImVec2(480.0f, 360.0f), ImGuiCond_FirstUseEver);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
    bool*      openPtr     = panel.mClosable ? &panel.mOpen : nullptr;
    const bool windowShown = ImGui::Begin(panel.mTitle.c_str(), openPtr, flags);

    bool itemActive = false;
    if (!windowShown || !panel.mOpen) {
        panel.mVisible  = false;
        panel.mFloating = !ImGui::IsWindowDocked();
        panel.mArea     = {};
        panel.clearInputState();
#ifdef VCLIB_RENDER_BACKEND_BGFX
        panel.releaseFloatingSurface();
#endif
    }
    else {
        const bool isFloating = !ImGui::IsWindowDocked();
        panel.mFloating       = isFloating;

        const ImVec2 contentPos  = ImGui::GetCursorScreenPos();
        const ImVec2 contentSize = ImGui::GetContentRegionAvail();
        const ImGuiViewport* vp  = ImGui::GetMainViewport();
        const ImGuiIO&       io  = ImGui::GetIO();

        const CanvasRect area = logicalRectToPhysical(
            contentPos,
            contentSize,
            vp->Pos,
            io.DisplayFramebufferScale,
            hostSurface.size);

        panel.mArea    = area;
        panel.mVisible = !area.empty();

#ifdef VCLIB_RENDER_BACKEND_BGFX
        if (isFloating && panel.mVisible) {
            const bgfx::FrameBufferHandle fbh =
                panel.ensureFloatingSurface(area.size());
            if (bgfx::isValid(fbh)) {
                const bgfx::TextureHandle tex = panel.floatingColorTexture();
                if (bgfx::isValid(tex)) {
                    const bool   flipY = bgfx::getCaps()->originBottomLeft;
                    const ImVec2 uv0 =
                        flipY ? ImVec2(0.0f, 1.0f) : ImVec2(0.0f, 0.0f);
                    const ImVec2 uv1 =
                        flipY ? ImVec2(1.0f, 0.0f) : ImVec2(1.0f, 1.0f);
                    ImGui::Image(
                        tex, IMGUI_FLAGS_NONE, 0, contentSize, uv0, uv1);
                    ImGui::SetCursorScreenPos(contentPos);
                }
            }
        }
        else {
            panel.releaseFloatingSurface();
        }
#endif

        if (panel.mVisible && contentSize.x > 0.0f && contentSize.y > 0.0f) {
            ImGui::InvisibleButton(
                "##CanvasInput",
                contentSize,
                ImGuiButtonFlags_MouseButtonLeft |
                    ImGuiButtonFlags_MouseButtonRight |
                    ImGuiButtonFlags_MouseButtonMiddle);

            const bool hovered = ImGui::IsItemHovered();
            const bool active  = ImGui::IsItemActive();
            itemActive         = active || panel.mHeldButtons != 0;

            if (ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows))
                mFocusedPanel = &panel;

            const float sx = io.DisplayFramebufferScale.x > 0.0f ?
                                 io.DisplayFramebufferScale.x :
                                 1.0f;
            const float sy = io.DisplayFramebufferScale.y > 0.0f ?
                                 io.DisplayFramebufferScale.y :
                                 1.0f;

            const double localX =
                double(io.MousePos.x - contentPos.x) * double(sx);
            const double localY =
                double(io.MousePos.y - contentPos.y) * double(sy);
            const KeyModifiers mods = modifiersFromImGui(io);

            for (int b = 0; b < 3; ++b) {
                const uint8_t bit = static_cast<uint8_t>(1u << b);
                const auto    btn = fromImGui(b);

                if (hovered && ImGui::IsMouseDoubleClicked(b)) {
                    mFocusedPanel = &panel;
                    panel.mHeldButtons |= bit;
                    mPendingEvents.push_back(
                        {&panel,
                         EventKind::MOUSE_DOUBLE_CLICK,
                         mods,
                         btn,
                         Key::UNKNOWN,
                         localX,
                         localY});
                }
                else if (hovered && ImGui::IsMouseClicked(b)) {
                    mFocusedPanel = &panel;
                    panel.mHeldButtons |= bit;
                    mPendingEvents.push_back(
                        {&panel,
                         EventKind::MOUSE_PRESS,
                         mods,
                         btn,
                         Key::UNKNOWN,
                         localX,
                         localY});
                }

                if ((panel.mHeldButtons & bit) != 0 &&
                    ImGui::IsMouseReleased(b)) {
                    panel.mHeldButtons &= static_cast<uint8_t>(~bit);
                    mPendingEvents.push_back(
                        {&panel,
                         EventKind::MOUSE_RELEASE,
                         mods,
                         btn,
                         Key::UNKNOWN,
                         localX,
                         localY});
                }
            }

            const bool trackingMouse =
                hovered || active || panel.mHeldButtons != 0;
            if (trackingMouse && ImGui::IsMousePosValid(&io.MousePos)) {
                if (!panel.mHasLastLocalMouse ||
                    localX != panel.mLastLocalMouseX ||
                    localY != panel.mLastLocalMouseY) {
                    panel.mLastLocalMouseX   = localX;
                    panel.mLastLocalMouseY   = localY;
                    panel.mHasLastLocalMouse = true;
                    mPendingEvents.push_back(
                        {&panel,
                         EventKind::MOUSE_MOVE,
                         mods,
                         MouseButton::NO_BUTTON,
                         Key::UNKNOWN,
                         localX,
                         localY});
                }
            }

            if (trackingMouse &&
                (io.MouseWheel != 0.0f || io.MouseWheelH != 0.0f)) {
                constexpr double SCROLL_TO_PIXEL_FACTOR = 10.0;
                mPendingEvents.push_back(
                    {&panel,
                     EventKind::MOUSE_SCROLL,
                     mods,
                     MouseButton::NO_BUTTON,
                     Key::UNKNOWN,
                     double(io.MouseWheelH) * SCROLL_TO_PIXEL_FACTOR,
                     double(io.MouseWheel) * SCROLL_TO_PIXEL_FACTOR});
            }
        }
        else {
            panel.clearInputState();
        }
    }

    ImGui::End();
    ImGui::PopStyleVar();
    return itemActive;
}

void MainWindowBase::pollKeyboardEvents(bool anyPanelItemActive)
{
    if (mFocusedPanel == nullptr || !isPanelRegistered(mFocusedPanel) ||
        !mFocusedPanel->isVisible()) {
        return;
    }

    const ImGuiIO& io = ImGui::GetIO();
    if (io.WantTextInput)
        return;
    if (ImGui::IsAnyItemActive() && !anyPanelItemActive)
        return;
    if (ImGui::IsPopupOpen(
            "",
            ImGuiPopupFlags_AnyPopupId | ImGuiPopupFlags_AnyPopupLevel)) {
        return;
    }

    const KeyModifiers mods = modifiersFromImGui(io);
    for (ImGuiKey ik : mappedImGuiKeys()) {
        if (ImGui::IsKeyPressed(ik, true)) {
            mPendingEvents.push_back(
                {mFocusedPanel,
                 EventKind::KEY_PRESS,
                 mods,
                 MouseButton::NO_BUTTON,
                 fromImGui(ik),
                 0.0,
                 0.0});
        }
        if (ImGui::IsKeyReleased(ik)) {
            mPendingEvents.push_back(
                {mFocusedPanel,
                 EventKind::KEY_RELEASE,
                 mods,
                 MouseButton::NO_BUTTON,
                 fromImGui(ik),
                 0.0,
                 0.0});
        }
    }
}

void MainWindowBase::dispatchPendingPanelEvents()
{
    // Take a local snapshot so an event callback adding/removing panels cannot
    // invalidate iteration.
    std::vector<PendingPanelEvent> events;
    events.swap(mPendingEvents);

    for (const PendingPanelEvent& ev : events) {
        if (ev.panel == nullptr || !isPanelRegistered(ev.panel) ||
            !ev.panel->isInitialized() || ev.panel->isClosed()) {
            continue;
        }

        ev.panel->hostSetModifiers(ev.mods);
        switch (ev.kind) {
        case EventKind::MOUSE_MOVE:
            ev.panel->hostMouseMove(ev.x, ev.y);
            break;
        case EventKind::MOUSE_PRESS:
            ev.panel->hostMousePress(ev.button, ev.x, ev.y);
            break;
        case EventKind::MOUSE_RELEASE:
            ev.panel->hostMouseRelease(ev.button, ev.x, ev.y);
            break;
        case EventKind::MOUSE_DOUBLE_CLICK:
            ev.panel->hostMouseDoubleClick(ev.button, ev.x, ev.y);
            break;
        case EventKind::MOUSE_SCROLL:
            ev.panel->hostMouseScroll(ev.x, ev.y);
            break;
        case EventKind::KEY_PRESS:
            ev.panel->hostKeyPress(ev.key);
            break;
        case EventKind::KEY_RELEASE:
            ev.panel->hostKeyRelease(ev.key);
            break;
        }
    }
}

std::string MainWindowBase::displayLabelFor(const DockPanel& panel)
{
    if (!panel.menuLabel.empty())
        return panel.menuLabel;
    const std::size_t sep = panel.title.find("###");
    return sep == std::string::npos ? panel.title : panel.title.substr(0, sep);
}

} // namespace vcl::imgui
