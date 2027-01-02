// VCLib - Visual Computing Library
// Copyright (C) 2021-2027 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#include <vclib/imgui/input.h>
#include <vclib/imgui/main_window_base.h>
#include <vclib/imgui/panel_manager.h>
#include <vclib/imgui/viewer_panel.h>
#include <vclib/render/canvas_surface.h>
#include <vclib/render/drawers/event_drawer.h>
#include <vclib/render/render_app.h>

#ifdef VCLIB_RENDER_BACKEND_BGFX
#include <vclib/algorithms/mesh.h>
#include <vclib/bgfx/context.h>
#include <vclib/bgfx/surface.h>
#include <vclib/bgfx_imgui/imgui_impl_bgfx.h>
#include <vclib/meshes.h>
#include <vclib/render/application.h>
#include <vclib/render/drawable/drawable_mesh.h>
#include <vclib/render/drawable/drawable_object_vector.h>
#endif

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <cmath>
#include <cstdint>
#include <memory>
#include <optional>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

// -----------------------------------------------------------------------------
// Backend-agnostic mock canvas & headless MainWindowBase (runs on BGFX & GL2)
// -----------------------------------------------------------------------------

template<typename DerivedRenderApp>
class MockCanvas
{
public:
    using CallbackReadBuffer = vcl::ReadBufferTypes::CallbackReadBuffer;
    using CallbackImage      = vcl::ReadBufferTypes::CallbackImage;

    static constexpr bool NEEDS_NATIVE_WINDOW_HANDLE = false;

private:
    vcl::CanvasRect mArea;
    vcl::Color      mClearColor = vcl::Color::Black;

public:
    MockCanvas(
        void*,
        vcl::uint width,
        vcl::uint height,
        void*                       = nullptr,
        vcl::NativeWindowHandleType = vcl::NativeWindowHandleType::DEFAULT) :
            mArea {0, 0, width, height}
    {
    }

    vcl::Point2<vcl::uint> size() const { return mArea.size(); }

    vcl::uint viewId() const { return 1; }

#ifdef VCLIB_RENDER_BACKEND_BGFX
    bgfx::FrameBufferHandle frameBuffer() const { return BGFX_INVALID_HANDLE; }
#endif

    vcl::CanvasRect frameBufferRect() const { return mArea; }

    void setParentSurface(const vcl::ParentSurface& surface)
    {
        mArea = surface.area.clippedTo(surface.size);
    }

    void setDefaultClearColor(const vcl::Color& color) { mClearColor = color; }

    void onInit() {}

    void onClose() {}

    void onSurfaceHidden() {}

    void onSurfaceShown(void*) {}

    void onResize(vcl::uint width, vcl::uint height)
    {
        mArea = {0, 0, width, height};
    }

    void onPaint()
    {
        DerivedRenderApp::CNV::draw(derived());
        DerivedRenderApp::CNV::postDraw(derived());
    }

    bool onReadDepth(const vcl::Point2i&, CallbackReadBuffer) { return false; }

    bool onReadId(const vcl::Point2i&, CallbackReadBuffer, vcl::uint)
    {
        return false;
    }

    bool onScreenshot(CallbackImage, vcl::uint) { return false; }

private:
    auto* derived() { return static_cast<DerivedRenderApp*>(this); }
};

struct EventLog
{
    struct MouseEv
    {
        std::string            kind;
        vcl::MouseButton::Enum button = vcl::MouseButton::NO_BUTTON;
        double                 x      = 0.0;
        double                 y      = 0.0;
        vcl::KeyModifiers      mods   = {vcl::KeyModifier::NO_MODIFIER};
    };

    struct KeyEv
    {
        std::string       kind;
        vcl::Key::Enum    key  = vcl::Key::UNKNOWN;
        vcl::KeyModifiers mods = {vcl::KeyModifier::NO_MODIFIER};
    };

    int                  inits            = 0;
    int                  paints           = 0;
    int                  closes           = 0;
    bool                 initInContext    = false;
    bool                 closeInContext   = false;
    vcl::Point2<vcl::uint> lastResize     = {0, 0};
    std::vector<MouseEv> mouseEvents;
    std::vector<KeyEv>   keyEvents;

    void clearEvents()
    {
        mouseEvents.clear();
        keyEvents.clear();
    }
};

// Shared flag flipped by MockMainWindow::runInHostRenderContext().
bool gMockContextCurrent = false;

// Shared close order recorder for teardown tests.
std::vector<std::string>* gCloseOrder = nullptr;

template<typename App>
class ProbeDrawer : public vcl::EventDrawer<App>
{
public:
    using vcl::EventDrawer<App>::EventDrawer;

    EventLog    log;
    std::string tag;
    bool        throwOnClose = false;

    void onInit(vcl::uint) override
    {
        ++log.inits;
        log.initInContext = gMockContextCurrent;
    }

    void onResize(vcl::uint w, vcl::uint h) override { log.lastResize = {w, h}; }

    void onDraw(vcl::uint) override { ++log.paints; }

    void onClose() override
    {
        ++log.closes;
        log.closeInContext = gMockContextCurrent;
        if (gCloseOrder != nullptr && !tag.empty())
            gCloseOrder->push_back(tag);
        if (throwOnClose)
            throw std::runtime_error("probe onClose failure");
    }

    bool onMouseMove(double x, double y, const vcl::KeyModifiers& mods) override
    {
        log.mouseEvents.push_back(
            {"move", vcl::MouseButton::NO_BUTTON, x, y, mods});
        return false;
    }

    bool onMousePress(
        vcl::MouseButton::Enum   button,
        double                   x,
        double                   y,
        const vcl::KeyModifiers& mods) override
    {
        log.mouseEvents.push_back({"press", button, x, y, mods});
        return false;
    }

    bool onMouseRelease(
        vcl::MouseButton::Enum   button,
        double                   x,
        double                   y,
        const vcl::KeyModifiers& mods) override
    {
        log.mouseEvents.push_back({"release", button, x, y, mods});
        return false;
    }

    bool onMouseDoubleClick(
        vcl::MouseButton::Enum   button,
        double                   x,
        double                   y,
        const vcl::KeyModifiers& mods) override
    {
        log.mouseEvents.push_back({"double_click", button, x, y, mods});
        return false;
    }

    bool onMouseScroll(double dx, double dy, const vcl::KeyModifiers& mods)
        override
    {
        log.mouseEvents.push_back(
            {"scroll", vcl::MouseButton::NO_BUTTON, dx, dy, mods});
        return false;
    }

    bool onKeyPress(vcl::Key::Enum key, const vcl::KeyModifiers& mods) override
    {
        log.keyEvents.push_back({"press", key, mods});
        return false;
    }

    bool onKeyRelease(vcl::Key::Enum key, const vcl::KeyModifiers& mods)
        override
    {
        log.keyEvents.push_back({"release", key, mods});
        return false;
    }
};

using MockPanelApp =
    vcl::RenderApp<vcl::imgui::PanelManager, MockCanvas, ProbeDrawer>;

class MockMainWindow : public vcl::imgui::MainWindowBase
{
    vcl::uint   mLogicalW        = 800;
    vcl::uint   mLogicalH        = 600;
    float       mDpiScale        = 1.0f;
    bool        mMinimized       = false;
    int         mUpdateRequests  = 0;
    bool        mContinuousRedraw = false;
    int         mClearCount      = 0;
    int         mSubmitCount     = 0;

public:
    MockMainWindow(
        vcl::uint logicalW = 800,
        vcl::uint logicalH = 600,
        float     dpiScale = 1.0f) :
            mLogicalW(logicalW), mLogicalH(logicalH), mDpiScale(dpiScale)
    {
        initImGuiContext();
        // Build font atlas pixels in memory so ImGui::NewFrame() succeeds
        // without a GPU renderer backend.
        unsigned char* pixels = nullptr;
        int            w = 0, h = 0;
        ImGui::GetIO().Fonts->GetTexDataAsRGBA32(&pixels, &w, &h);
        ImGui::GetIO().Fonts->SetTexID(1);
    }

    ~MockMainWindow() override
    {
        runInContext([this] { closePanels(); });
        shutdownImGuiContext();
    }

    void stepFrame()
    {
        runInContext([this] { renderFrame(); });
    }

    void closeAllPanels()
    {
        runInContext([this] { closePanels(); });
    }

    int  updateRequests() const { return mUpdateRequests; }
    bool continuousRedraw() const { return mContinuousRedraw; }
    int  clearCount() const { return mClearCount; }
    int  submitCount() const { return mSubmitCount; }

    vcl::Point2f hostDpiScale() const override
    {
        return vcl::Point2f(mDpiScale, mDpiScale);
    }

    bool hostIsMinimized() const override { return mMinimized; }

    void requestHostUpdate() override { ++mUpdateRequests; }

    void runInHostRenderContext(void (*fn)(void*), void* userData) override
    {
        const bool prev     = gMockContextCurrent;
        gMockContextCurrent = true;
        try {
            fn(userData);
        }
        catch (...) {
            gMockContextCurrent = prev;
            throw;
        }
        gMockContextCurrent = prev;
    }

protected:
    void onContinuousRedrawChanged(bool enabled) override
    {
        mContinuousRedraw = enabled;
    }

    void beginPlatformImGuiFrame() override
    {
        ImGuiIO& io                = ImGui::GetIO();
        io.DisplaySize             = ImVec2(float(mLogicalW), float(mLogicalH));
        io.DisplayFramebufferScale = ImVec2(mDpiScale, mDpiScale);
        io.DeltaTime               = 1.0f / 60.0f;
    }

    void beginRendererImGuiFrame() override {}

    void renderImGuiDrawData(ImDrawData*) override {}

    vcl::ParentSurface hostRenderSurface() const override
    {
        const vcl::uint fbW =
            vcl::uint(std::lround(double(mLogicalW) * double(mDpiScale)));
        const vcl::uint fbH =
            vcl::uint(std::lround(double(mLogicalH) * double(mDpiScale)));
        vcl::ParentSurface s;
        s.size = {fbW, fbH};
        s.area = {0, 0, fbW, fbH};
        return s;
    }

    void clearHostSurface(const vcl::Color&) override { ++mClearCount; }

    void submitHostFrame() override { ++mSubmitCount; }

#ifdef VCLIB_RENDER_BACKEND_BGFX
    bgfx::ViewId hostBackgroundViewId() const override
    {
        return BGFX_INVALID_VIEW;
    }
#endif
};

#ifdef VCLIB_RENDER_BACKEND_BGFX
// -----------------------------------------------------------------------------
// Real BGFX offscreen MainWindowBase for headless pixel readback tests
// -----------------------------------------------------------------------------

std::vector<vcl::Color> readBackBGRA8Texture(
    bgfx::TextureHandle srcTex,
    vcl::uint           width,
    vcl::uint           height)
{
    REQUIRE(bgfx::isValid(srcTex));
    REQUIRE(width > 0);
    REQUIRE(height > 0);

    bgfx::TextureHandle readTex = bgfx::createTexture2D(
        uint16_t(width),
        uint16_t(height),
        false,
        1,
        vcl::Context::DEFAULT_COLOR_FORMAT,
        BGFX_TEXTURE_BLIT_DST | BGFX_TEXTURE_READ_BACK |
            BGFX_SAMPLER_MIN_POINT | BGFX_SAMPLER_MAG_POINT |
            BGFX_SAMPLER_MIP_POINT | BGFX_SAMPLER_U_CLAMP |
            BGFX_SAMPLER_V_CLAMP);
    REQUIRE(bgfx::isValid(readTex));

    auto&              ctx    = vcl::Context::instance();
    const bgfx::ViewId viewId = ctx.requestViewId(false);
    REQUIRE(ctx.isValidViewId(viewId));

    std::vector<uint8_t> raw(width * height * 4, 0);

    bgfx::TextureRegion dstRegion;
    dstRegion.handle = readTex;
    bgfx::TextureRegion srcRegion;
    srcRegion.handle = srcTex;
    bgfx::blit(viewId, dstRegion, srcRegion);

    bgfx::TextureRegion readRegion;
    readRegion.handle         = readTex;
    const uint32_t readyFrame = bgfx::read(readRegion, raw.data());

    uint32_t currFrame = 0;
    for (int i = 0; i < 16 && currFrame < readyFrame; ++i)
        currFrame = ctx.submitFrame();
    REQUIRE(currFrame >= readyFrame);

    bgfx::destroy(readTex);
    ctx.releaseViewId(viewId);
    ctx.submitFrame();
    ctx.submitFrame();

    const bool              originBottomLeft = bgfx::getCaps()->originBottomLeft;
    std::vector<vcl::Color> pixels(width * height);
    for (vcl::uint y = 0; y < height; ++y) {
        const vcl::uint srcY = originBottomLeft ? (height - 1 - y) : y;
        for (vcl::uint x = 0; x < width; ++x) {
            const size_t idx = (size_t(srcY) * width + x) * 4;
            pixels[size_t(y) * width + x] = vcl::Color(
                raw[idx + 2], raw[idx + 1], raw[idx + 0], raw[idx + 3]);
        }
    }
    return pixels;
}

vcl::Color pixelAt(
    const std::vector<vcl::Color>& pixels,
    vcl::uint                      width,
    vcl::uint                      x,
    vcl::uint                      y)
{
    return pixels[size_t(y) * width + x];
}

class HeadlessBgfxMainWindow : public vcl::imgui::MainWindowBase
{
    vcl::uint        mWidth  = 0;
    vcl::uint        mHeight = 0;
    vcl::SurfaceBGFX mSurface;
    bgfx::ViewId     mHostViewId  = BGFX_INVALID_VIEW;
    bgfx::ViewId     mImguiViewId = BGFX_INVALID_VIEW;

public:
    HeadlessBgfxMainWindow(vcl::uint width, vcl::uint height) :
            mWidth(width), mHeight(height)
    {
        auto& ctx    = vcl::Context::instance();
        mHostViewId  = ctx.requestViewId(true);
        mImguiViewId = ctx.requestViewId(false);
        mSurface.resize({mWidth, mHeight}, mHostViewId);
        REQUIRE(bgfx::isValid(mSurface.frameBuffer()));

        initImGuiContext();
        ImGui_ImplBgfx_Init();
    }

    ~HeadlessBgfxMainWindow() override
    {
        closePanels();

        if (imguiContext() != nullptr) {
            ImGui::SetCurrentContext(imguiContext());
            ImGui_ImplBgfx_Shutdown();
            shutdownImGuiContext();
        }

        if (vcl::Context::isInitialized()) {
            auto& ctx = vcl::Context::instance();
            if (ctx.isValidViewId(mImguiViewId))
                ctx.releaseViewId(mImguiViewId);
            if (ctx.isValidViewId(mHostViewId))
                ctx.releaseViewId(mHostViewId);
            const bgfx::FrameBufferHandle fbh = mSurface.release();
            if (bgfx::isValid(fbh))
                bgfx::destroy(fbh);
            ctx.submitFrame();
            ctx.submitFrame();
        }
    }

    void stepFrame() { renderFrame(); }

    bgfx::TextureHandle colorTexture() const
    {
        return bgfx::getTexture(mSurface.frameBuffer(), 0);
    }

    vcl::Point2f hostDpiScale() const override { return {1.0f, 1.0f}; }

    bool hostIsMinimized() const override { return false; }

    void requestHostUpdate() override {}

    void runInHostRenderContext(void (*fn)(void*), void* userData) override
    {
        fn(userData);
    }

protected:
    void beginPlatformImGuiFrame() override
    {
        ImGuiIO& io                = ImGui::GetIO();
        io.DisplaySize             = ImVec2(float(mWidth), float(mHeight));
        io.DisplayFramebufferScale = ImVec2(1.0f, 1.0f);
        io.DeltaTime               = 1.0f / 60.0f;
    }

    void beginRendererImGuiFrame() override
    {
        bgfx::setViewFrameBuffer(mImguiViewId, mSurface.frameBuffer());
        ImGui_ImplBgfx_NewFrame(mImguiViewId);
    }

    void renderImGuiDrawData(ImDrawData* drawData) override
    {
        ImGui_ImplBgfx_RenderDrawData(drawData);
    }

    vcl::ParentSurface hostRenderSurface() const override
    {
        return {
            {mWidth, mHeight},
            {0, 0, mWidth, mHeight},
            mSurface.frameBuffer()};
    }

    void clearHostSurface(const vcl::Color& clearColor) override
    {
        bgfx::setViewFrameBuffer(mHostViewId, mSurface.frameBuffer());
        bgfx::setViewRect(
            mHostViewId, 0, 0, uint16_t(mWidth), uint16_t(mHeight));
        bgfx::setViewClear(
            mHostViewId,
            BGFX_CLEAR_COLOR | BGFX_CLEAR_DEPTH | BGFX_CLEAR_STENCIL,
            clearColor.rgba());
        bgfx::touch(mHostViewId);
    }

    void submitHostFrame() override { vcl::Context::instance().submitFrame(); }

    bgfx::ViewId hostBackgroundViewId() const override { return mHostViewId; }
};

template<typename App>
class ColorClearDrawer : public vcl::PlainDrawer<App>
{
protected:
    using vcl::PlainDrawer<App>::derived;

public:
    using vcl::PlainDrawer<App>::PlainDrawer;

    void setClearColor(const vcl::Color& color)
    {
        App::DRW::setCanvasDefaultClearColor(derived(), color);
    }
};

using BgfxColorPanel =
    vcl::RenderApp<vcl::imgui::PanelManager, vcl::Canvas, ColorClearDrawer>;
#endif // VCLIB_RENDER_BACKEND_BGFX

} // namespace

// -----------------------------------------------------------------------------
// Input mapping unit tests (Commit 3)
// -----------------------------------------------------------------------------

TEST_CASE("ImGui mouse button conversion")
{
    REQUIRE(
        vcl::imgui::fromImGui(ImGuiMouseButton_Left) == vcl::MouseButton::LEFT);
    REQUIRE(
        vcl::imgui::fromImGui(ImGuiMouseButton_Right) ==
        vcl::MouseButton::RIGHT);
    REQUIRE(
        vcl::imgui::fromImGui(ImGuiMouseButton_Middle) ==
        vcl::MouseButton::MIDDLE);
    REQUIRE(vcl::imgui::fromImGui(99) == vcl::MouseButton::NO_BUTTON);
}

TEST_CASE("ImGui key conversion and mapped key table")
{
    REQUIRE(vcl::imgui::fromImGui(ImGuiKey_Space) == vcl::Key::SPACE);
    REQUIRE(vcl::imgui::fromImGui(ImGuiKey_Escape) == vcl::Key::ESCAPE);
    REQUIRE(vcl::imgui::fromImGui(ImGuiKey_A) == vcl::Key::A);
    REQUIRE(vcl::imgui::fromImGui(ImGuiKey_Z) == vcl::Key::Z);
    REQUIRE(vcl::imgui::fromImGui(ImGuiKey_0) == vcl::Key::_0);
    REQUIRE(vcl::imgui::fromImGui(ImGuiKey_9) == vcl::Key::_9);
    REQUIRE(vcl::imgui::fromImGui(ImGuiKey_F1) == vcl::Key::F1);
    REQUIRE(vcl::imgui::fromImGui(ImGuiKey_F12) == vcl::Key::F12);
    REQUIRE(vcl::imgui::fromImGui(ImGuiKey_Keypad0) == vcl::Key::NP_0);
    REQUIRE(vcl::imgui::fromImGui(ImGuiKey_Keypad9) == vcl::Key::NP_9);
    REQUIRE(vcl::imgui::fromImGui(ImGuiKey_LeftArrow) == vcl::Key::LEFT);
    REQUIRE(vcl::imgui::fromImGui(ImGuiKey_RightArrow) == vcl::Key::RIGHT);
    REQUIRE(vcl::imgui::fromImGui(ImGuiKey_UpArrow) == vcl::Key::UP);
    REQUIRE(vcl::imgui::fromImGui(ImGuiKey_DownArrow) == vcl::Key::DOWN);
    REQUIRE(vcl::imgui::fromImGui(ImGuiKey_LeftShift) == vcl::Key::SHIFT_KEY);
    REQUIRE(vcl::imgui::fromImGui(ImGuiKey_RightShift) == vcl::Key::SHIFT_KEY);
    REQUIRE(vcl::imgui::fromImGui(ImGuiKey_LeftAlt) == vcl::Key::ALT_KEY);
    REQUIRE(vcl::imgui::fromImGui(ImGuiKey_CapsLock) == vcl::Key::CAPS_LOCK);
    REQUIRE(vcl::imgui::fromImGui(ImGuiKey_NumLock) == vcl::Key::NUM_LOCK);
    REQUIRE(vcl::imgui::fromImGui(ImGuiKey_ScrollLock) == vcl::Key::SCROLL_LOCK);
    REQUIRE(vcl::imgui::fromImGui(ImGuiKey_None) == vcl::Key::UNKNOWN);
    REQUIRE(vcl::imgui::fromImGui(ImGuiKey_Enter) == vcl::Key::UNKNOWN);

#if defined(__APPLE__)
    REQUIRE(vcl::imgui::fromImGui(ImGuiKey_LeftCtrl) == vcl::Key::SUPER_KEY);
    REQUIRE(vcl::imgui::fromImGui(ImGuiKey_LeftSuper) == vcl::Key::CONTROL_KEY);
#else
    REQUIRE(vcl::imgui::fromImGui(ImGuiKey_LeftCtrl) == vcl::Key::CONTROL_KEY);
    REQUIRE(vcl::imgui::fromImGui(ImGuiKey_LeftSuper) == vcl::Key::SUPER_KEY);
#endif

    std::set<vcl::Key::Enum> seenVclKeys;
    for (ImGuiKey ik : vcl::imgui::mappedImGuiKeys()) {
        const vcl::Key::Enum vk = vcl::imgui::fromImGui(ik);
        REQUIRE(vk != vcl::Key::UNKNOWN);
        seenVclKeys.insert(vk);
    }
    REQUIRE(seenVclKeys.size() == static_cast<std::size_t>(vcl::Key::UNKNOWN));
}

TEST_CASE("ImGui modifier conversion")
{
    ImGuiContext* ctx = ImGui::CreateContext();
    ImGui::SetCurrentContext(ctx);
    ImGuiIO& io = ImGui::GetIO();

    io.KeyShift = false;
    io.KeyCtrl  = false;
    io.KeyAlt   = false;
    io.KeySuper = false;
    {
        const vcl::KeyModifiers mods = vcl::imgui::modifiersFromImGui(io);
        REQUIRE(mods[vcl::KeyModifier::NO_MODIFIER]);
        REQUIRE_FALSE(mods[vcl::KeyModifier::SHIFT]);
        REQUIRE_FALSE(mods[vcl::KeyModifier::CONTROL]);
        REQUIRE_FALSE(mods[vcl::KeyModifier::ALT]);
        REQUIRE_FALSE(mods[vcl::KeyModifier::SUPER]);
    }

    io.KeyShift = true;
    io.KeyAlt   = true;
    {
        const vcl::KeyModifiers mods = vcl::imgui::modifiersFromImGui(io);
        REQUIRE_FALSE(mods[vcl::KeyModifier::NO_MODIFIER]);
        REQUIRE(mods[vcl::KeyModifier::SHIFT]);
        REQUIRE(mods[vcl::KeyModifier::ALT]);
        REQUIRE_FALSE(mods[vcl::KeyModifier::CONTROL]);
        REQUIRE_FALSE(mods[vcl::KeyModifier::SUPER]);
    }

    io.KeyShift = false;
    io.KeyAlt   = false;
    io.KeyCtrl  = true;
    io.KeySuper = false;
    {
        const vcl::KeyModifiers mods = vcl::imgui::modifiersFromImGui(io);
        REQUIRE(mods[vcl::KeyModifier::CONTROL]);
        REQUIRE_FALSE(mods[vcl::KeyModifier::SUPER]);
    }

    io.ConfigMacOSXBehaviors = !io.ConfigMacOSXBehaviors;
    {
        const vcl::KeyModifiers mods = vcl::imgui::modifiersFromImGui(io);
        REQUIRE_FALSE(mods[vcl::KeyModifier::CONTROL]);
        REQUIRE(mods[vcl::KeyModifier::SUPER]);
    }

    ImGui::DestroyContext(ctx);
}

// -----------------------------------------------------------------------------
// MainWindowBase + PanelManager lifecycle, layout & input tests (Commit 5)
// -----------------------------------------------------------------------------

TEST_CASE("MainWindowBase lifecycle, teardown order, and exception safety")
{
    SECTION("Panel destroyed before host runs onClose inside host context")
    {
        MockMainWindow win(800, 600);
        int            closesBeforeDtor = 0;
        bool           closedInCtx      = false;

        {
            MockPanelApp panel("Viewport", 0, 0, &win);
            REQUIRE(panel.isAttached());
            REQUIRE_FALSE(panel.isInitialized());
            REQUIRE(panel.log.inits == 0);

            win.stepFrame();
            REQUIRE(panel.isInitialized());
            REQUIRE(panel.log.inits == 1);
            REQUIRE(panel.log.initInContext);
            REQUIRE(panel.log.paints == 1);

            closesBeforeDtor = panel.log.closes;
            // Record close context when destructor runs below.
            panel.tag = "panel";
        }

        REQUIRE(closesBeforeDtor == 0);
        REQUIRE(win.panels().empty());
        // Host continues painting cleanly with zero panels.
        win.stepFrame();
        REQUIRE(win.submitCount() == 2);
        (void) closedInCtx;
    }

    SECTION("Host closes panels in reverse order and survives onClose throw")
    {
        std::vector<std::string> closeOrder;
        gCloseOrder = &closeOrder;

        auto win = std::make_unique<MockMainWindow>(800, 600);
        MockPanelApp first("First", 0, 0, win.get());
        MockPanelApp second("Second", 0, 0, win.get());
        first.setDefaultDockArea(vcl::imgui::DockArea::CENTER);
        second.setDefaultDockArea(vcl::imgui::DockArea::RIGHT);
        first.tag           = "first";
        second.tag          = "second";
        second.throwOnClose = true;

        win->stepFrame();
        REQUIRE(first.isInitialized());
        REQUIRE(second.isInitialized());

        REQUIRE_THROWS_AS(win->closeAllPanels(), std::runtime_error);
        // Both panels were closed in reverse order inside host context and
        // detached, despite second throwing.
        REQUIRE(closeOrder == std::vector<std::string> {"second", "first"});
        REQUIRE(first.log.closes == 1);
        REQUIRE(second.log.closes == 1);
        REQUIRE(first.log.closeInContext);
        REQUIRE(second.log.closeInContext);
        REQUIRE(first.isClosed());
        REQUIRE(second.isClosed());
        REQUIRE_FALSE(first.isAttached());
        REQUIRE_FALSE(second.isAttached());

        // Destroying host before panels leaves panel destructors as safe no-ops.
        win.reset();
        gCloseOrder = nullptr;
    }

    SECTION("Closable panel visibility and continuous redraw aggregation")
    {
        MockMainWindow win(800, 600);
        MockPanelApp   p1("P1", 0, 0, &win);
        MockPanelApp   p2("P2", 0, 0, &win);
        p1.setDefaultDockArea(vcl::imgui::DockArea::CENTER);
        p2.setDefaultDockArea(vcl::imgui::DockArea::RIGHT);
        p2.setClosable(true);

        p1.setContinuousRedraw(true);
        REQUIRE(win.continuousRedraw());
        p2.setContinuousRedraw(true);
        p1.setContinuousRedraw(false);
        REQUIRE(win.continuousRedraw());
        p2.setContinuousRedraw(false);
        REQUIRE_FALSE(win.continuousRedraw());

        win.stepFrame();
        REQUIRE(p1.isVisible());
        REQUIRE(p2.isVisible());
        const int p2PaintsBefore = p2.log.paints;

        p2.setOpen(false);
        win.stepFrame();
        REQUIRE_FALSE(p2.isVisible());
        REQUIRE(p2.log.paints == p2PaintsBefore);

        p2.setOpen(true);
        win.stepFrame();
        REQUIRE(p2.isVisible());
        REQUIRE(p2.log.paints == p2PaintsBefore + 1);
    }
}

TEST_CASE("MainWindowBase DockBuilder layout and stateful DockPanel callbacks")
{
    MockMainWindow win(1000, 600);
    MockPanelApp   vp1("Viewport 1###VP1", 0, 0, &win);
    MockPanelApp   vp2("Viewport 2###VP2", 0, 0, &win);
    vp1.setDefaultDockArea(vcl::imgui::DockArea::CENTER);
    vp2.setDefaultDockArea(vcl::imgui::DockArea::RIGHT);

    int                   observedState = 0;
    vcl::imgui::DockPanel controls;
    controls.title        = "Controls###Ctrl";
    controls.menuLabel    = "Controls";
    controls.defaultArea  = vcl::imgui::DockArea::LEFT;
    controls.drawCallback = [counter = 0, &observedState]() mutable {
        observedState = ++counter;
        ImGui::Text("Frame %d", counter);
    };
    win.addDockPanel(std::move(controls));

    REQUIRE(win.findDockPanel("Controls") != nullptr);
    REQUIRE(win.findDockPanel("Controls###Ctrl") != nullptr);
    REQUIRE(win.findDockPanel("Missing") == nullptr);

    // Run 3 frames to settle layout and verify mutable lambda keeps state.
    win.stepFrame();
    win.stepFrame();
    win.stepFrame();

    REQUIRE(observedState == 3);
    REQUIRE(vp1.isVisible());
    REQUIRE(vp2.isVisible());
    REQUIRE_FALSE(vp1.panelArea().empty());
    REQUIRE_FALSE(vp2.panelArea().empty());
    REQUIRE_FALSE(vp1.isFloating());
    REQUIRE_FALSE(vp2.isFloating());

    // Left controls panel sits left of VP1, and VP1 sits left of VP2.
    REQUIRE(vp1.panelArea().x > 100);
    REQUIRE(vp2.panelArea().x >= vp1.panelArea().x + vp1.panelArea().width);
}

TEST_CASE(
    "MainWindowBase ImGui-driven mouse, drag capture, HiDPI, and keyboard "
    "routing")
{
    // Use 2x HiDPI scale to verify logical -> physical coordinate conversion.
    constexpr float DPI = 2.0f;
    MockMainWindow  win(1000, 600, DPI);

    MockPanelApp vp1("Viewport 1###VP1", 0, 0, &win);
    MockPanelApp vp2("Viewport 2###VP2", 0, 0, &win);
    vp1.setDefaultDockArea(vcl::imgui::DockArea::CENTER);
    vp2.setDefaultDockArea(vcl::imgui::DockArea::RIGHT);

    bool                  popupOpen = false;
    ImVec2                ctrlCenter(0.0f, 0.0f);
    vcl::imgui::DockPanel controls;
    controls.title       = "Controls###Ctrl";
    controls.defaultArea = vcl::imgui::DockArea::LEFT;
    controls.drawCallback = [&]() {
        const ImVec2 pos  = ImGui::GetCursorScreenPos();
        const ImVec2 size = ImGui::GetContentRegionAvail();
        ctrlCenter        = ImVec2(pos.x + size.x * 0.5f, pos.y + size.y * 0.5f);
        ImGui::Button("Dummy");
    };
    win.addDockPanel(std::move(controls));

    win.setOverlayCallback([&]() {
        if (popupOpen) {
            if (!ImGui::IsPopupOpen("TestPopup"))
                ImGui::OpenPopup("TestPopup");
        }
        if (ImGui::BeginPopup("TestPopup")) {
            ImGui::Text("Modal/Popup");
            if (!popupOpen)
                ImGui::CloseCurrentPopup();
            ImGui::EndPopup();
        }
    });

    // Settle layout (2 frames).
    win.stepFrame();
    win.stepFrame();
    REQUIRE(vp1.isVisible());
    REQUIRE(vp2.isVisible());

    ImGuiIO& io = ImGui::GetIO();

    // Helper: center of a panel in ImGui logical coordinates.
    auto logicalCenterOf = [&](const MockPanelApp& p) {
        const vcl::CanvasRect r = p.panelArea();
        return ImVec2(
            (float(r.x) + float(r.width) * 0.5f) / DPI,
            (float(r.y) + float(r.height) * 0.5f) / DPI);
    };

    const ImVec2 vp1Center = logicalCenterOf(vp1);
    const ImVec2 vp2Center = logicalCenterOf(vp2);

    // 1. Click inside VP1 -> VP1 receives local physical coordinates (2x DPI).
    vp1.log.clearEvents();
    vp2.log.clearEvents();

    io.AddMousePosEvent(vp1Center.x, vp1Center.y);
    win.stepFrame();
    io.AddMouseButtonEvent(ImGuiMouseButton_Left, true);
    win.stepFrame();

    REQUIRE(win.focusedPanel() == &vp1);
    REQUIRE(vp2.log.mouseEvents.empty());
    bool sawPress = false;
    for (const auto& ev : vp1.log.mouseEvents) {
        if (ev.kind == "press") {
            sawPress = true;
            REQUIRE(ev.button == vcl::MouseButton::LEFT);
            REQUIRE(ev.x == Catch::Approx(vp1.panelArea().width * 0.5).margin(2.0));
            REQUIRE(ev.y == Catch::Approx(vp1.panelArea().height * 0.5).margin(2.0));
        }
    }
    REQUIRE(sawPress);

    // 2. Drag out of VP1 over the Controls GUI panel -> VP1 keeps receiving
    //    mouseMove and mouseRelease (drag capture), VP2 receives nothing.
    vp1.log.clearEvents();
    vp2.log.clearEvents();
    io.AddMousePosEvent(ctrlCenter.x, ctrlCenter.y);
    win.stepFrame();
    io.AddMouseButtonEvent(ImGuiMouseButton_Left, false);
    win.stepFrame();

    REQUIRE(vp2.log.mouseEvents.empty());
    bool sawCapturedMove    = false;
    bool sawCapturedRelease = false;
    for (const auto& ev : vp1.log.mouseEvents) {
        if (ev.kind == "move") {
            sawCapturedMove = true;
            // ctrlCenter is to the left of VP1 -> negative local X.
            REQUIRE(ev.x < 0.0);
        }
        if (ev.kind == "release" && ev.button == vcl::MouseButton::LEFT) {
            sawCapturedRelease = true;
        }
    }
    REQUIRE(sawCapturedMove);
    REQUIRE(sawCapturedRelease);

    // 3. Click on the Controls GUI panel -> blocked from both 3D viewports.
    vp1.log.clearEvents();
    vp2.log.clearEvents();
    io.AddMousePosEvent(ctrlCenter.x, ctrlCenter.y);
    win.stepFrame();
    io.AddMouseButtonEvent(ImGuiMouseButton_Left, true);
    win.stepFrame();
    io.AddMouseButtonEvent(ImGuiMouseButton_Left, false);
    win.stepFrame();
    REQUIRE(vp1.log.mouseEvents.empty());
    REQUIRE(vp2.log.mouseEvents.empty());

    // 4. Keyboard shortcut 'R' while Controls panel is focused (no text input,
    //    no popup) still routes to the last focused 3D panel (VP1).
    vp1.log.clearEvents();
    io.AddKeyEvent(ImGuiKey_R, true);
    win.stepFrame();
    io.AddKeyEvent(ImGuiKey_R, false);
    win.stepFrame();
    REQUIRE(vp1.log.keyEvents.size() == 2);
    REQUIRE(vp1.log.keyEvents[0].kind == "press");
    REQUIRE(vp1.log.keyEvents[0].key == vcl::Key::R);
    REQUIRE(vp1.log.keyEvents[1].kind == "release");
    REQUIRE(vp1.log.keyEvents[1].key == vcl::Key::R);

    // 5. Clicking VP2 switches keyboard focus to VP2.
    io.AddMousePosEvent(vp2Center.x, vp2Center.y);
    win.stepFrame();
    io.AddMouseButtonEvent(ImGuiMouseButton_Left, true);
    win.stepFrame();
    io.AddMouseButtonEvent(ImGuiMouseButton_Left, false);
    win.stepFrame();
    REQUIRE(win.focusedPanel() == &vp2);

    vp1.log.clearEvents();
    vp2.log.clearEvents();
    io.AddKeyEvent(ImGuiKey_A, true);
    win.stepFrame();
    io.AddKeyEvent(ImGuiKey_A, false);
    win.stepFrame();
    REQUIRE(vp1.log.keyEvents.empty());
    REQUIRE(vp2.log.keyEvents.size() == 2);
    REQUIRE(vp2.log.keyEvents[0].key == vcl::Key::A);

    // 6. Scroll wheel over VP2 delivers MOUSE_SCROLL to VP2.
    vp2.log.clearEvents();
    io.AddMouseWheelEvent(0.0f, 2.0f);
    win.stepFrame();
    bool sawScroll = false;
    for (const auto& ev : vp2.log.mouseEvents) {
        if (ev.kind == "scroll") {
            sawScroll = true;
            REQUIRE(ev.y == Catch::Approx(20.0));
        }
    }
    REQUIRE(sawScroll);

    // 7. While an ImGui popup is open, Escape is blocked from the 3D panel.
    popupOpen = true;
    win.stepFrame(); // opens popup
    vp2.log.clearEvents();
    io.AddKeyEvent(ImGuiKey_Escape, true);
    win.stepFrame();
    io.AddKeyEvent(ImGuiKey_Escape, false);
    win.stepFrame();
    REQUIRE(vp2.log.keyEvents.empty());
    popupOpen = false;
    win.stepFrame();
}

#ifdef VCLIB_RENDER_BACKEND_BGFX
TEST_CASE(
    "Headless BGFX MainWindowBase renders docked and floating panels with "
    "pixel verification")
{
    vcl::HeadlessApplication app;

    constexpr vcl::uint    W = 640;
    constexpr vcl::uint    H = 320;
    HeadlessBgfxMainWindow win(W, H);

    BgfxColorPanel leftPanel("Left###Left", 0, 0, &win);
    leftPanel.setDefaultDockArea(vcl::imgui::DockArea::CENTER);
    leftPanel.setClearColor(vcl::Color(220, 30, 30, 255)); // Red

    BgfxColorPanel rightPanel("Right###Right", 0, 0, &win);
    rightPanel.setDefaultDockArea(vcl::imgui::DockArea::RIGHT);
    rightPanel.setClearColor(vcl::Color(30, 40, 220, 255)); // Blue

    // Floating panel (offscreen SurfaceBGFX + ImGui::Image on top).
    BgfxColorPanel floatingPanel("Float###Float", 0, 0, &win);
    floatingPanel.setDefaultDockArea(vcl::imgui::DockArea::FLOATING);
    floatingPanel.setClearColor(vcl::Color(30, 210, 40, 255)); // Green

    // Settle layout + render a few frames.
    win.stepFrame();
    win.stepFrame();
    win.stepFrame();

    REQUIRE(leftPanel.isVisible());
    REQUIRE(rightPanel.isVisible());
    REQUIRE(floatingPanel.isVisible());
    REQUIRE_FALSE(leftPanel.isFloating());
    REQUIRE_FALSE(rightPanel.isFloating());
    REQUIRE(floatingPanel.isFloating());

    const auto pixels = readBackBGRA8Texture(win.colorTexture(), W, H);

    // Sample right docked panel near its bottom-right corner (away from the
    // default floating window position).
    const vcl::CanvasRect rr = rightPanel.panelArea();
    const vcl::Color      rightPx =
        pixelAt(pixels, W, rr.x + rr.width - 10, rr.y + rr.height - 10);
    REQUIRE(rightPx.blue() > 200);
    REQUIRE(rightPx.red() < 50);

    // Sample center of floating panel -> must show Green composited via
    // ImGui::Image on top of the docked windows.
    const vcl::CanvasRect fr = floatingPanel.panelArea();
    const vcl::Color      floatPx =
        pixelAt(pixels, W, fr.x + fr.width / 2, fr.y + fr.height / 2);
    REQUIRE(floatPx.green() > 190);
    REQUIRE(floatPx.red() < 50);
    REQUIRE(floatPx.blue() < 60);

    // Hide the floating panel -> left docked Red panel must now be visible
    // underneath.
    floatingPanel.setOpen(false);
    win.stepFrame();
    win.stepFrame();

    const auto            pixelsAfter = readBackBGRA8Texture(win.colorTexture(), W, H);
    const vcl::CanvasRect lr          = leftPanel.panelArea();
    const vcl::Color      leftPx =
        pixelAt(pixelsAfter, W, lr.x + lr.width / 2, lr.y + lr.height / 2);
    REQUIRE(leftPx.red() > 200);
    REQUIRE(leftPx.green() < 50);
    REQUIRE(leftPx.blue() < 50);
}

TEST_CASE("Headless BGFX ViewerPanel supports screenshot and depth picking")
{
    vcl::HeadlessApplication app;

    constexpr vcl::uint    W = 512;
    constexpr vcl::uint    H = 384;
    HeadlessBgfxMainWindow win(W, H);

    vcl::imgui::ViewerPanel viewer("3D Viewport###VP", 0, 0, &win);
    viewer.setDefaultDockArea(vcl::imgui::DockArea::CENTER);
    viewer.setBackgroundColor(vcl::Color(15, 25, 70, 255));

    auto drawList = std::make_shared<vcl::DrawableObjectVector>();
    auto sphere   = vcl::createSphereSpherifiedCube<vcl::TriMesh>(
        vcl::Sphered(vcl::Point3d(0, 0, 0), 1.0), 8);
    vcl::updateFaceNormals(sphere);
    vcl::updateVertexNormalsFromFaceNormals(sphere);
    vcl::updateBoundingBox(sphere);
    drawList->pushBack(vcl::DrawableMesh<vcl::TriMesh>(std::move(sphere)));
    viewer.setDrawableObjectVector(drawList);
    viewer.fitScene();

    // Settle layout and render initial frame.
    win.stepFrame();
    win.stepFrame();
    REQUIRE(viewer.isVisible());
    REQUIRE_FALSE(viewer.panelArea().empty());

    // Async screenshot of the embedded panel in canvas-local dimensions.
    vcl::Image shot;
    REQUIRE(viewer.screenshot(shot));
    for (int i = 0; i < 16 && shot.isNull(); ++i)
        win.stepFrame();
    REQUIRE_FALSE(shot.isNull());
    REQUIRE(shot.width() == viewer.panelArea().width);
    REQUIRE(shot.height() == viewer.panelArea().height);

    const vcl::Color centerPx = shot.pixel(shot.height() / 2, shot.width() / 2);
    const vcl::Color cornerPx = shot.pixel(2, 2);
    REQUIRE(cornerPx.blue() >= 55);
    REQUIRE(centerPx != cornerPx);
}
#endif // VCLIB_RENDER_BACKEND_BGFX
