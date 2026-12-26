// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#include "window_test.h"

// include imgui BEFORE glfw (on linux/x11)
#include <vclib/imgui/mesh_viewer.h>

#include <vclib/glfw/application.h>
#include <vclib/glfw/window_manager.h>
#include <vclib/render/canvas.h>
#include <vclib/render/render_app.h>

#include <imgui/imgui_internal.h>

#include <cstdio>
#include <iostream>

using Window = vcl::RenderApp<
    vcl::glfw::WindowManager,
    vcl::Canvas,
    vcl::imgui::ImGuiDockDrawer>;

bool testScreenshot()
{
    Window window("Dock", 400, 300);
    window.setIniFilename("");

    unsigned panelDraws = 0;

    vcl::imgui::DockPanel panel;
    panel.title        = "Panel";
    panel.drawCallback = [&] {
        ++panelDraws;
    };
    window.addDockPanel(std::move(panel));

    vcl::Image screenshot;
    window.screenshot(screenshot);

    const unsigned paints = 5;
    for (unsigned i = 0; i < paints; ++i)
        window.paint();

    if (screenshot.isNull()) {
        std::cerr << "The screenshot was not taken\n";
        return false;
    }
    if (panelDraws != paints) {
        std::cerr << "The panel was drawn " << panelDraws << " times in "
                  << paints << " paints\n";
        return false;
    }
    return true;
}

// runs the viewer until its fifth frame, calls check there and closes it
void runViewer(
    vcl::glfw::Application& app,
    vcl::imgui::MeshViewer& viewer,
    auto&&                  check)
{
    unsigned frames = 0;
    viewer.dockWindow().setStatusBarCallback([&] {
        if (++frames != 5)
            return;
        check();
        glfwSetWindowShouldClose(
            static_cast<GLFWwindow*>(
                ImGui::GetMainViewport()->PlatformHandle),
            GLFW_TRUE);
    });
    app.exec();
}

bool testMeshViewerLayout(
    vcl::glfw::Application&               app,
    vcl::imgui::MeshViewer::LayoutPreset preset)
{
    using vcl::imgui::DockArea;

    vcl::imgui::MeshViewer viewer;
    // do not read nor write the layout saved by the user
    viewer.dockWindow().setIniFilename("");
    viewer.setLayoutPreset(preset);

    for (auto [title, area] :
         {std::pair {"Left", DockArea::LEFT},
          std::pair {"Right", DockArea::RIGHT},
          std::pair {"Bottom", DockArea::BOTTOM}}) {
        vcl::imgui::DockPanel panel;
        panel.title       = title;
        panel.defaultArea = area;
        viewer.dockWindow().addDockPanel(std::move(panel));
    }
    // same default title: the host must tell them apart
    vcl::imgui::ViewerWidget second(&viewer.dockWindow());
    vcl::imgui::ViewerWidget third(&viewer.dockWindow());
    if (second.windowTitle() == third.windowTitle()) {
        std::cerr << "Two viewports share the title " << second.windowTitle()
                  << "\n";
        return false;
    }

    bool docked = false;
    runViewer(app, viewer, [&] {
        docked = true;
        for (const std::string& title :
             {std::string("Left"),
              std::string("Right"),
              std::string("Bottom"),
              second.windowTitle(),
              third.windowTitle()}) {
            const ImGuiWindow* window = ImGui::FindWindowByName(title.c_str());
            if (!window || window->DockId == 0) {
                std::cerr << title << " was not docked\n";
                docked = false;
            }
        }
    });
    return docked;
}

bool testSavedLayout(vcl::glfw::Application& app)
{
    using Preset = vcl::imgui::MeshViewer::LayoutPreset;

    const char* ini = "018_layout.ini";
    std::remove(ini);

    struct Run
    {
        Preset preset;
        bool   reset;
        bool   loggerOnRight; // expected
    };

    for (const Run& run :
         {Run {Preset::VSCODE, false, false}, // saves its layout
          Run {Preset::QT_LIKE, false, false},
          Run {Preset::QT_LIKE, true, true}}) {
        vcl::imgui::MeshViewer viewer;
        viewer.dockWindow().setIniFilename(ini);
        viewer.setLayoutPreset(run.preset);
        if (run.reset)
            viewer.resetLayout();

        bool ok = false;
        runViewer(app, viewer, [&] {
            // the logger is below the viewport in VSCODE, beside it in QT_LIKE
            const auto* logger   = ImGui::FindWindowByName("###Logger");
            const auto* viewport = ImGui::FindWindowByName("###Viewport");
            ok = logger && viewport &&
                 (logger->Pos.x > viewport->Pos.x) == run.loggerOnRight;
        });
        if (!ok) {
            std::cerr << "Unexpected layout with preset " << int(run.preset)
                      << (run.reset ? " and reset" : "") << "\n";
            return false;
        }
    }
    std::remove(ini);
    return true;
}

bool testNestedFileDialogFallback()
{
    // Verify that opening FileDialogFallbackModal while SettingsDialog or
    // ScreenshotModal is open keeps the parent modal alive (nested popup
    // stack depth == 2) instead of closing it.
    struct DummyTab : vcl::imgui::SettingsDialogTab
    {
        unsigned drawCount = 0;

        std::string category() const override { return "Test"; }
        std::string name() const override { return "General"; }
        void        onOpen() override {}
        void        draw() override { ++drawCount; }
        void        resetToDefaults() override {}
        void        applySettings() override {}
        void        saveSettings(nlohmann::json&) const override {}
    };

    // Phase 1: SettingsDialog + nested FileDialogFallbackModal
    {
        Window window("NestedFallbackSettings", 800, 600);
        window.setIniFilename("");

        vcl::imgui::SettingsDialogData settingsData;
        auto                           tab = std::make_shared<DummyTab>();
        settingsData.addTab(tab);
        vcl::imgui::SettingsDialog          settingsDialog;
        vcl::imgui::FileDialogFallbackModal fallbackModal;

        int  stackSize  = 0;
        bool bothActive = false;

        window.setOverlayCallback([&]() {
            bool fallbackDrawn = false;
            auto drawFallback  = [&]() {
                if (!fallbackDrawn) {
                    fallbackModal.draw();
                    fallbackDrawn = true;
                }
            };

            settingsDialog.draw(drawFallback);
            if (!fallbackDrawn) {
                fallbackModal.draw();
            }

            const ImGuiContext* ctx = ImGui::GetCurrentContext();
            stackSize               = ctx->OpenPopupStack.Size;
            const ImGuiWindow* settingsWin =
                ImGui::FindWindowByName("###VCLibSettingsDlg");
            const ImGuiWindow* fbWin =
                ImGui::FindWindowByName("###VCLibFileFallback");
            bothActive =
                settingsWin && settingsWin->Active && fbWin && fbWin->Active;
        });

        settingsDialog.open(settingsData, "");
        window.paint();
        window.paint();
        const unsigned drawsBeforeFallback = tab->drawCount;

        vcl::imgui::FileDialogOptions opts;
        opts.title = "Load Panorama";
        fallbackModal.open(opts, [](const std::string&) {});
        window.paint();
        window.paint();

        if (stackSize != 2 || !bothActive ||
            tab->drawCount <= drawsBeforeFallback) {
            std::cerr << "FileDialogFallbackModal failed to nest over "
                         "SettingsDialog (popup stack="
                      << stackSize << ", bothActive=" << bothActive << ")\n";
            return false;
        }
    }

    // Phase 2: ScreenshotModal + nested FileDialogFallbackModal
    {
        Window window("NestedFallbackScreenshot", 800, 600);
        window.setIniFilename("");

        vcl::imgui::ScreenshotModal         screenshotModal;
        vcl::imgui::FileDialogFallbackModal fallbackModal;

        int  stackSize  = 0;
        bool bothActive = false;

        window.setOverlayCallback([&]() {
            bool fallbackDrawn = false;
            auto drawFallback  = [&]() {
                if (!fallbackDrawn) {
                    fallbackModal.draw();
                    fallbackDrawn = true;
                }
            };

            screenshotModal.draw(800, 600, drawFallback);
            if (!fallbackDrawn) {
                fallbackModal.draw();
            }

            const ImGuiContext* ctx = ImGui::GetCurrentContext();
            stackSize               = ctx->OpenPopupStack.Size;
            const ImGuiWindow* shotWin =
                ImGui::FindWindowByName("###VCLibSaveScreenshot");
            const ImGuiWindow* fbWin =
                ImGui::FindWindowByName("###VCLibFileFallback");
            bothActive = shotWin && shotWin->Active && fbWin && fbWin->Active;
        });

        screenshotModal.open("");
        window.paint();
        window.paint();

        vcl::imgui::FileDialogOptions opts;
        opts.title       = "Save Screenshot";
        opts.defaultName = "screenshot.png";
        fallbackModal.open(opts, [](const std::string&) {});
        window.paint();
        window.paint();

        if (stackSize != 2 || !bothActive) {
            std::cerr << "FileDialogFallbackModal failed to nest over "
                         "ScreenshotModal (popup stack="
                      << stackSize << ", bothActive=" << bothActive << ")\n";
            return false;
        }
    }

    return true;
}

/**
 * @brief Test that the ImGuiDockDrawer draws its UI only in the ImGui frames,
 * not when the canvas draws the scene content (e.g. for a screenshot), that the
 * layouts of the MeshViewer dock the panels and viewports added to it, and that
 * a saved layout wins over the preset selected at startup.
 */
int main(int argc, char** argv)
{
    if (shouldSkipGlfwWindowTest())
        return WINDOW_TEST_SKIP_CODE;

    vcl::glfw::Application app(argc, argv);
    glfwWindowHint(GLFW_VISIBLE, GLFW_FALSE);

    using Preset = vcl::imgui::MeshViewer::LayoutPreset;

    if (!testScreenshot() || !testMeshViewerLayout(app, Preset::VSCODE) ||
        !testMeshViewerLayout(app, Preset::QT_LIKE) || !testSavedLayout(app) ||
        !testNestedFileDialogFallback())
        return 1;
    return 0;
}
