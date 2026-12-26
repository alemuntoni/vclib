// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_IMGUI_MESH_VIEWER_H
#define VCL_IMGUI_MESH_VIEWER_H

#ifdef VCLIB_WITH_GLFW
#include <vclib/glfw/window_manager.h>
#endif

#include <vclib/imgui/dock_window.h>
#include <vclib/imgui/file_dialog.h>
#include <vclib/imgui/gui/drawable_object_vector_panel.h>
#include <vclib/imgui/gui/editor_frame.h>
#include <vclib/imgui/gui/file_dialog_fallback_modal.h>
#include <vclib/imgui/gui/logger_panel.h>
#include <vclib/imgui/gui/mesh_render_settings_panel.h>
#include <vclib/imgui/gui/screenshot_modal.h>
#include <vclib/imgui/gui/settings_dialog.h>
#include <vclib/imgui/gui/settings_dialog/editor_settings_tab_impl.h>
#include <vclib/imgui/gui/settings_dialog/mesh_render_settings_tab_impl.h>
#include <vclib/imgui/gui/settings_dialog/settings_dialog_data.h>
#include <vclib/imgui/gui/settings_dialog/shortcuts_settings_tab.h>
#include <vclib/imgui/gui/settings_dialog/viewer_settings_tab_impl.h>
#include <vclib/imgui/gui/toolbar_frames/bounding_box_editor_frame.h>
#include <vclib/imgui/gui/toolbar_frames/info_editor_frame.h>
#include <vclib/imgui/gui/toolbar_frames/selection_editor_frame.h>
#include <vclib/imgui/gui/toolbar_frames/show_normals_editor_frame.h>
#include <vclib/imgui/gui/toolbar_panel.h>
#include <vclib/imgui/gui/viewer_settings_panel.h>
#include <vclib/imgui/icons_codicons.h>
#include <vclib/imgui/viewer_widget.h>
#include <vclib/render/concepts/drawable_object.h>
#include <vclib/render/drawable/drawable_object_vector.h>
#include <vclib/render/editors/object_selector_editor.h>
#include <vclib/render/settings.h>
#include <vclib/render/settings/dialog_directories.h>
#include <vclib/render/settings/render_mode.h>
#include <vclib/render/settings/render_settings_io.h>
#include <vclib/render/settings/viewer_settings.h>
#include <vclib/render/undo_redo.h>

#include <vclib/base/system.h>
#include <vclib/io/camera.h>

#include <imgui/imgui.h>
#include <imgui/imgui_internal.h>

#include <nlohmann/json.hpp>

#include <algorithm>
#include <filesystem>
#include <iterator>
#include <memory>
#include <ranges>
#include <string>

namespace vcl::imgui {

/**
 * @brief A dockable ImGui mesh viewer hosted in a GLFW window or a Qt widget.
 *
 * Mirrors vcl::qt::MeshViewer by hosting an embedded vcl::imgui::ViewerWidget
 * inside a vcl::imgui::DockWindowT together with dockable panels (Toolbar,
 * Meshes, Mesh Render Settings, Logger, Viewer Settings).
 *
 * @tparam WindowManagerT The OS window manager used by the host DockWindowT
 * (e.g. vcl::glfw::WindowManager or vcl::qt::WidgetManager).
 */
template<template<typename> typename WindowManagerT>
class MeshViewerT
{
public:
    /**
     * @brief Built-in default docking arrangements for `MeshViewerT`.
     */
    enum class LayoutPreset {
        /// Viewport center, Toolbar top, Meshes + Render Settings right,
        /// Logger bottom (VS Code style).
        VSCODE,
        /// Viewport center, Toolbar top, Meshes + Render Settings + Logger
        /// stacked on the right (Qt MeshViewer style).
        QT_LIKE,
    };

    /// Underlying viewer drawer type (required by `MeshViewerConcept`).
    using ViewerType = ViewerWidget::ViewerType;

    /// Signature for custom DockBuilder layout callbacks.
    using LayoutBuilderFn = typename DockWindowT<WindowManagerT>::LayoutBuilderFn;

private:
    static constexpr const char* VIEWPORT_TITLE = "Viewport###Viewport";
    static constexpr const char* TOOLBAR_TITLE =
        ICON_CI_TOOLS " Toolbar###Toolbar";
    static constexpr const char* MESHES_TITLE =
        ICON_CI_LAYERS " Meshes###Meshes";
    static constexpr const char* MESH_SETTINGS_TITLE =
        ICON_CI_SYMBOL_COLOR " Mesh Render Settings###MeshRenderSettings";
    static constexpr const char* LOGGER_TITLE =
        ICON_CI_INFO " Logger###Logger";
    static constexpr const char* VIEWER_SETTINGS_TITLE =
        ICON_CI_SETTINGS_GEAR " Viewer Settings###ViewerSettings";

    // Declaration order guarantees mWindow outlives mViewer and all panels.
    DockWindowT<WindowManagerT>                mWindow;
    std::shared_ptr<vcl::DrawableObjectVector> mDrawableObjectVector;
    ViewerWidget                               mViewer;

    DrawableObjectVectorPanel mMeshListPanel;
    MeshRenderSettingsPanel   mMeshRenderSettingsPanel;
    ViewerSettingsPanel       mViewerSettingsPanel;
    ToolbarPanel              mToolbarPanel;
    LoggerPanel               mLoggerPanel;
    ScreenshotModal           mScreenshotModal;
    FileDialogFallbackModal   mFileDialogFallback;
    SettingsDialogData        mSettingsData;
    SettingsDialog            mSettingsDialog;

    std::string             mSettingsFilePath;
    vcl::MeshRenderSettings mDefaultMeshRenderSettings;
    LayoutPreset            mLayoutPreset = LayoutPreset::VSCODE;

public:
    /**
     * @brief Constructs a dockable ImGui mesh viewer with default panels,
     * menu bar, and VS Code layout preset.
     *
     * @param[in] title: Title of the host OS window.
     * @param[in] settingsFilePath: Path to the shared `render_settings.json`
     * file. If empty, `vcl::defaultRenderSettingsFilePath()` is used.
     */
    explicit MeshViewerT(
        const std::string& title            = "VCLib Mesh Viewer",
        const std::string& settingsFilePath = "") :
            mWindow(title, 1280, 800),
            mDrawableObjectVector(
                std::make_shared<vcl::DrawableObjectVector>()),
            mViewer(VIEWPORT_TITLE, 800, 600, &mWindow),
            mMeshListPanel(mDrawableObjectVector),
            mMeshRenderSettingsPanel(mDrawableObjectVector),
            mSettingsFilePath(settingsFilePath)
    {
        setupIniPersistence();
        setupViewer();
        loadInitialSettings();
        setupSettingsDialog();
        setupPanels();
        setupOverlays();
        setupMenuBar();
        applyPresetLayoutBuilder();
    }

    ~MeshViewerT() = default;

    MeshViewerT(const MeshViewerT&)            = delete;
    MeshViewerT& operator=(const MeshViewerT&) = delete;
    MeshViewerT(MeshViewerT&&)                 = delete;
    MeshViewerT& operator=(MeshViewerT&&)      = delete;

    /**
     * @brief Returns the path to the shared render settings JSON file.
     */
    const std::string& settingsFilePath() const { return mSettingsFilePath; }

    /**
     * @brief Sets the path to the shared render settings JSON file.
     */
    void setSettingsFilePath(const std::string& path)
    {
        mSettingsFilePath = path;
    }

    /**
     * @brief Returns the underlying DockWindowT host for custom panels, menus,
     * status bar, or layout customization.
     *
     * The layout presets dock the panels and viewports added to the host
     * according to their default DockArea.
     */
    DockWindowT<WindowManagerT>& dockWindow() { return mWindow; }

    const DockWindowT<WindowManagerT>& dockWindow() const { return mWindow; }

    /**
     * @brief Returns a const reference to the embedded 3D ViewerWidget.
     */
    const ViewerWidget& viewer() const { return mViewer; }

    /**
     * @brief Returns the embedded vcl::Logger panel.
     */
    LoggerPanel& logger() { return mLoggerPanel; }

    /**
     * @brief Selects a built-in default layout preset.
     *
     * The default layout is used when there is no saved one: a layout saved by
     * a previous run wins over the preset. Call resetLayout() to apply the
     * preset in any case (e.g. to switch preset while the viewer is running).
     */
    void setLayoutPreset(LayoutPreset preset)
    {
        mLayoutPreset = preset;
        applyPresetLayoutBuilder();
    }

    /// Returns the currently selected default `LayoutPreset`.
    LayoutPreset layoutPreset() const { return mLayoutPreset; }

    /**
     * @brief Overrides the default DockBuilder layout routine with a custom
     * builder.
     */
    void setDefaultLayoutBuilder(LayoutBuilderFn builder)
    {
        mWindow.setDefaultLayoutBuilder(std::move(builder));
    }

    /**
     * @brief Rebuilds the active default layout on the next frame.
     */
    void resetLayout() { mWindow.resetLayout(); }

    /**
     * @brief Shows or hides the right-side mesh panels (Meshes + Mesh Render
     * Settings).
     */
    void setRightAreaVisible(bool visible)
    {
        if (DockPanel* meshes = mWindow.findDockPanel(MESHES_TITLE)) {
            meshes->visible = visible;
        }
        if (DockPanel* settings = mWindow.findDockPanel(MESH_SETTINGS_TITLE)) {
            settings->visible = visible;
        }
        mWindow.requestLayoutSettle(2);
    }

    /// Returns true if either the Meshes or Mesh Render Settings panel is
    /// currently visible.
    bool isRightAreaVisible() const
    {
        const DockPanel* meshes   = mWindow.findDockPanel(MESHES_TITLE);
        const DockPanel* settings = mWindow.findDockPanel(MESH_SETTINGS_TITLE);
        return (meshes && meshes->visible) || (settings && settings->visible);
    }

    /**
     * @brief Returns the ID of the currently selected drawable object.
     */
    uint selectedDrawableObject() const
    {
        return mDrawableObjectVector->selectedObjectId();
    }

    /**
     * @brief Returns a shared pointer to the i-th drawable object.
     * @param i The index of the object.
     */
    std::shared_ptr<vcl::DrawableObject> drawableObject(uint i)
    {
        return mDrawableObjectVector->at(i);
    }

    /**
     * @brief Returns a const shared pointer to the i-th drawable object.
     * @param i The index of the object.
     */
    std::shared_ptr<const vcl::DrawableObject> drawableObject(uint i) const
    {
        return mDrawableObjectVector->at(i);
    }

    /**
     * @brief Returns the number of drawable objects currently in the scene.
     */
    uint drawableObjectsCount() const { return mDrawableObjectVector->size(); }

    /**
     * @brief Returns a const reference to the underlying DrawableObjectVector.
     */
    const vcl::DrawableObjectVector& drawableObjects() const
    {
        return *mDrawableObjectVector;
    }

    /**
     * @brief Replaces the shared `DrawableObjectVector` displayed by the
     * viewer and rebinds all panels and editors to it.
     *
     * Passing a null pointer binds a fresh empty `DrawableObjectVector` so
     * scene queries remain valid.
     *
     * @param[in] v: Shared drawable object vector to bind.
     */
    void setDrawableObjectVector(
        const std::shared_ptr<vcl::DrawableObjectVector>& v)
    {
        mDrawableObjectVector =
            v ? v : std::make_shared<vcl::DrawableObjectVector>();
        mViewer.setDrawableObjectVector(mDrawableObjectVector);
        mMeshListPanel.setDrawableObjectVector(mDrawableObjectVector);
        mMeshRenderSettingsPanel.setDrawableObjectVector(mDrawableObjectVector);
        mViewer.refreshEditors();
        mWindow.requestLayoutSettle(2);
        updateGUI();
    }

    /**
     * @brief Adds a drawable object to the end of the scene.
     * @param[in] obj: The drawable object to add.
     * @param[in] applyDefaultRenderSettings: If true, applies the viewer's
     * default mesh render settings to the added object.
     * @return The ID assigned to the new object.
     */
    template<vcl::DrawableObjectConcept ObjType>
    uint pushDrawableObject(
        ObjType&& obj,
        bool      applyDefaultRenderSettings = true)
    {
        const uint id = mViewer.pushDrawableObject(std::forward<ObjType>(obj));
        if (applyDefaultRenderSettings) {
            vcl::applyDefaultMeshRenderSettings(
                mDrawableObjectVector->at(id), mDefaultMeshRenderSettings);
        }
        mMeshRenderSettingsPanel.selectDefaultTab();
        mWindow.requestLayoutSettle(2);
        updateGUI();
        return id;
    }

    /**
     * @brief Adds a shared_ptr to a drawable object to the end of the scene.
     * @param[in] obj: The drawable object to add.
     * @param[in] applyDefaultRenderSettings: If true, applies the viewer's
     * default mesh render settings to the added object.
     * @return The ID assigned to the new object.
     */
    uint pushDrawableObject(
        std::shared_ptr<vcl::DrawableObject> obj,
        bool                                 applyDefaultRenderSettings = true)
    {
        const uint id = mViewer.pushDrawableObject(std::move(obj));
        if (applyDefaultRenderSettings) {
            vcl::applyDefaultMeshRenderSettings(
                mDrawableObjectVector->at(id), mDefaultMeshRenderSettings);
        }
        mMeshRenderSettingsPanel.selectDefaultTab();
        mWindow.requestLayoutSettle(2);
        updateGUI();
        return id;
    }

    /**
     * @brief Adds a collection/range of drawable objects to the end of the
     * scene.
     * @param[in] objs: The range of objects to add.
     * @param[in] applyDefaultRenderSettings: If true, applies the viewer's
     * default mesh render settings to each added object.
     * @return The starting ID assigned to the new objects.
     */
    template<typename R>
    requires std::ranges::input_range<R>
    uint pushDrawableObjects(
        R&&  objs,
        bool applyDefaultRenderSettings = true)
    {
        const uint startId =
            mViewer.pushDrawableObjects(std::forward<R>(objs));
        if (applyDefaultRenderSettings) {
            for (uint i = startId; i < mDrawableObjectVector->size(); ++i) {
                vcl::applyDefaultMeshRenderSettings(
                    mDrawableObjectVector->at(i), mDefaultMeshRenderSettings);
            }
        }
        mMeshRenderSettingsPanel.selectDefaultTab();
        mWindow.requestLayoutSettle(2);
        updateGUI();
        return startId;
    }

    /**
     * @brief Removes a drawable object from the scene by its ID.
     * @param id The ID of the object to remove.
     * @return True if the object was successfully removed, false otherwise.
     */
    bool removeDrawableObject(uint id)
    {
        const bool ok = mViewer.removeDrawableObject(id);
        if (ok) {
            mMeshRenderSettingsPanel.selectDefaultTab();
            mWindow.requestLayoutSettle(2);
            updateGUI();
        }
        return ok;
    }

    /**
     * @brief Inserts a drawable object at a specific position in the scene.
     * @param[in] pos: The position to insert the object at.
     * @param[in] obj: The object to insert.
     * @param[in] applyDefaultRenderSettings: If true, applies the viewer's
     * default mesh render settings to the inserted object.
     * @return True if the insertion was successful, false otherwise.
     */
    template<vcl::DrawableObjectConcept ObjType>
    bool insertDrawableObject(
        uint      pos,
        ObjType&& obj,
        bool      applyDefaultRenderSettings = true)
    {
        const bool ok =
            mViewer.insertDrawableObject(pos, std::forward<ObjType>(obj));
        if (ok) {
            if (applyDefaultRenderSettings) {
                vcl::applyDefaultMeshRenderSettings(
                    mDrawableObjectVector->at(pos), mDefaultMeshRenderSettings);
            }
            mMeshRenderSettingsPanel.selectDefaultTab();
            mWindow.requestLayoutSettle(2);
            updateGUI();
        }
        return ok;
    }

    /**
     * @brief Inserts a shared_ptr to a drawable object at a specific position
     * in the scene.
     * @param[in] pos: The position to insert the object at.
     * @param[in] obj: The object to insert.
     * @param[in] applyDefaultRenderSettings: If true, applies the viewer's
     * default mesh render settings to the inserted object.
     * @return True if the insertion was successful, false otherwise.
     */
    bool insertDrawableObject(
        uint                                 pos,
        std::shared_ptr<vcl::DrawableObject> obj,
        bool                                 applyDefaultRenderSettings = true)
    {
        const bool ok = mViewer.insertDrawableObject(pos, std::move(obj));
        if (ok) {
            if (applyDefaultRenderSettings) {
                vcl::applyDefaultMeshRenderSettings(
                    mDrawableObjectVector->at(pos), mDefaultMeshRenderSettings);
            }
            mMeshRenderSettingsPanel.selectDefaultTab();
            mWindow.requestLayoutSettle(2);
            updateGUI();
        }
        return ok;
    }

    /**
     * @brief Clears all drawable objects from the scene.
     */
    void clearDrawableObjects()
    {
        mViewer.clearDrawableObjects();
        mMeshRenderSettingsPanel.selectDefaultTab();
        mWindow.requestLayoutSettle(2);
        updateGUI();
    }

    /**
     * @brief Attaches an editor of type @p EditorT to the embedded 3D viewer
     * and registers its matching ImGui toolbar frame (if any).
     *
     * @tparam EditorT Editor template class (e.g. `vcl::SelectionEditor`).
     * @param[in] active: Whether the editor starts active.
     * @return Shared pointer to the newly created editor.
     */
    template<template<typename> typename EditorT>
    auto pushEditor(bool active = false)
    {
        const nlohmann::json j =
            vcl::loadRenderSettingsJson(mSettingsFilePath);

        auto editor = mViewer.template pushEditor<EditorT>(active, j);

        if constexpr (std::is_same_v<
                          EditorT<ViewerType>,
                          vcl::ObjectSelectorEditor<ViewerType>>) {
            editor->setOnObjectSelectedFunction([this](uint id) {
                mDrawableObjectVector->setSelectedObjectId(id);
                mViewer.refreshEditors();
                mWindow.update();
            });
        }

        using SettingsFrame =
            typename EditorFrameTraits<EditorT, ViewerType>::SettingsFrameType;
        if constexpr (!std::is_same_v<SettingsFrame, void>) {
            mSettingsData.addTab(
                std::make_shared<
                    EditorSettingsTabImpl<EditorT<ViewerType>, SettingsFrame>>(
                    editor, editor->name()));
        }

        using ToolbarFrameType =
            typename EditorFrameTraits<EditorT, ViewerType>::ToolbarFrameType;
        if constexpr (!std::is_same_v<ToolbarFrameType, void>) {
            mToolbarPanel.addEditorFrame(
                std::make_shared<ToolbarFrameType>(editor));
        }

        return editor;
    }

    /// Synchronizes selection callbacks and requests a repaint of the host
    /// window and its ImGui panels.
    void updateGUI()
    {
        for (auto& obj : *mDrawableObjectVector) {
            auto mesh = std::dynamic_pointer_cast<AbstractDrawableMesh>(obj);
            if (mesh) {
                mesh->setOnSelectionUpdatedCallback(
                    [this]() { mWindow.update(); });
            }
        }
        mWindow.update();
    }

    /**
     * @brief Sets the icon callback used by the mesh list panel's icon column
     * to display per-object `IconBadge`s and tooltips.
     */
    void setDrawVectorIconFunction(
        const DrawableObjectVectorPanel::IconFunction& f)
    {
        mMeshListPanel.setIconFunction(f);
        updateGUI();
    }

    /// Notifies all attached editors to synchronize with the current scene.
    void refreshEditors() { mViewer.refreshEditors(); }

    /// Returns a copy of the embedded 3D viewer's current camera.
    Camera<float> camera() const { return mViewer.camera(); }

    /// Sets the embedded 3D viewer's camera and requests a repaint.
    void setCamera(const Camera<float>& c)
    {
        mViewer.setCamera(c);
        updateGUI();
    }

    /// Fits the camera to the bounding box of all visible objects in the scene.
    void fitScene()
    {
        mViewer.fitScene();
        updateGUI();
    }

    /// Fits the camera view to the currently selected/active scene bounds.
    void fitView()
    {
        mViewer.fitView();
        updateGUI();
    }

    /**
     * @brief Opens the "Save Screenshot" modal dialog (with multiplier and
     * native file picker).
     */
    void openScreenshotDialog()
    {
        mScreenshotModal.open(
            vcl::dialogDirectory("SaveScreenshot", mSettingsFilePath));
        updateGUI();
    }

    /**
     * @brief Opens the global Settings modal dialog.
     */
    void openSettings()
    {
        mSettingsDialog.open(mSettingsData, mSettingsFilePath);
        updateGUI();
    }

    /**
     * @brief Opens a file dialog to load a camera view from a `.gltf` / `.glb`
     * file and applies it to the viewer.
     */
    void loadCameraView()
    {
        FileDialogOptions opts;
        opts.title = "Load Camera View";
        opts.defaultPath =
            vcl::dialogDirectory("LoadCamera", mSettingsFilePath);
        opts.filters      = {{"glTF Files", "gltf,glb"}};
        opts.parentWindow = mWindow.nativeParentWindow();

        if (hasNativeFileDialog()) {
            mWindow.deferAction([this, opts = std::move(opts)]() {
                const auto res = openFileDialog(opts);
                if (res) {
                    applyLoadedCameraFile(res.path);
                }
                else if (res.status == FileDialogStatus::UNAVAILABLE) {
                    mFileDialogFallback.open(
                        opts, [this](const std::string& selected) {
                            applyLoadedCameraFile(selected);
                        });
                    updateGUI();
                }
            });
        }
        else {
            mFileDialogFallback.open(
                opts, [this](const std::string& selected) {
                    applyLoadedCameraFile(selected);
                });
            updateGUI();
        }
    }

    /**
     * @brief Opens a file dialog to save the current camera view to a
     * `.gltf` / `.glb` file.
     */
    void saveCameraView()
    {
        FileDialogOptions opts;
        opts.title = "Save Camera View";
        opts.defaultPath =
            vcl::dialogDirectory("SaveCamera", mSettingsFilePath);
        opts.defaultName  = "camera.gltf";
        opts.filters      = {{"glTF Files", "gltf,glb"}};
        opts.parentWindow = mWindow.nativeParentWindow();

        if (hasNativeFileDialog()) {
            mWindow.deferAction([this, opts = std::move(opts)]() {
                const auto res = saveFileDialog(opts);
                if (res) {
                    applySavedCameraFile(res.path);
                }
                else if (res.status == FileDialogStatus::UNAVAILABLE) {
                    mFileDialogFallback.open(
                        opts, [this](const std::string& selected) {
                            applySavedCameraFile(selected);
                        });
                    updateGUI();
                }
            });
        }
        else {
            mFileDialogFallback.open(
                opts, [this](const std::string& selected) {
                    applySavedCameraFile(selected);
                });
            updateGUI();
        }
    }

    /// Shows the host OS window.
    void show() { mWindow.show(); }

    /// Shows the host OS window maximized.
    void showMaximized() { mWindow.showMaximized(); }

    /// Updates the embedded 3D viewer's render/environment settings.
    void setViewerSettings(const ViewerSettings& settings)
    {
        mViewer.setViewerSettings(settings);
        updateGUI();
    }

    /// Returns the embedded 3D viewer's current `ViewerSettings`.
    const ViewerSettings& viewerSettings() const
    {
        return mViewer.viewerSettings();
    }

    /**
     * @brief Changes the current zoom (scale) of the trackball.
     * @param[in] factor: Positive value to zoom in, negative to zoom out.
     */
    void trackballZoom(float factor) { mViewer.trackballZoom(factor); }

    /**
     * @brief Pans the current view in the camera coordinate system.
     * @param[in] translation: 3D translation vector.
     */
    void trackballPan(const Point3f& translation)
    {
        mViewer.trackballPan(translation);
    }

    /**
     * @brief Rotates the trackball around an arbitrary axis.
     * @param[in] axis: Rotation axis.
     * @param[in] angleRad: Rotation angle in radians.
     */
    void trackballRotate(const Point3f& axis, float angleRad)
    {
        mViewer.trackballRotate(axis, angleRad);
    }

    /**
     * @brief Rolls the trackball around the camera view axis.
     * @param[in] angleRad: Rotation angle in radians.
     */
    void trackballRoll(float angleRad) { mViewer.trackballRoll(angleRad); }

protected:
    /**
     * @brief Returns a mutable reference to the embedded 3D ViewerWidget for
     * subclasses.
     */
    ViewerWidget& mutableViewer() { return mViewer; }

    /**
     * @brief Returns a mutable reference to the drawable object list panel for
     * subclasses (mirroring `qt::MeshViewer::drawableObjectVectorTree()`).
     */
    DrawableObjectVectorPanel& drawableObjectVectorPanel()
    {
        return mMeshListPanel;
    }

    /**
     * @brief Returns a const reference to the drawable object list panel for
     * subclasses.
     */
    const DrawableObjectVectorPanel& drawableObjectVectorPanel() const
    {
        return mMeshListPanel;
    }

    /**
     * @brief Registers a custom tab in the global `SettingsDialog` (mirroring
     * `qt::MeshViewer::addSettingsTab()`).
     */
    void addSettingsTab(std::shared_ptr<SettingsDialogTab> tab)
    {
        mSettingsData.addTab(std::move(tab));
    }

private:
    void setupIniPersistence()
    {
        if (mSettingsFilePath.empty()) {
            mSettingsFilePath = vcl::defaultRenderSettingsFilePath();
        }

        try {
            const std::filesystem::path configDir =
                vcl::appConfigDirectory("vclib");
            std::filesystem::create_directories(configDir);
            mWindow.setIniFilename(
                (configDir / "imgui_mesh_viewer.ini").string());
        }
        catch (...) {
            // Fall back to disabled persistence if config dir is unavailable.
            mWindow.setIniFilename("");
        }
    }

    void loadInitialSettings()
    {
        const nlohmann::json j =
            vcl::loadRenderSettingsJson(mSettingsFilePath);
        if (!j.empty()) {
            try {
                mViewer.loadSettings(j);
                setViewerSettings(mViewer.viewerSettings());
            }
            catch (...) {
                // Ignore malformed Viewer/Editors settings to avoid crashes.
            }
        }

        mDefaultMeshRenderSettings = vcl::loadDefaultMeshRenderSettings(j);
    }

    void setupSettingsDialog()
    {
        mSettingsData.addTab(
            std::make_shared<ViewerSettingsTabImpl>(
                [this]() { return mViewer.viewerSettings(); },
                [this](const ViewerSettings& s) { setViewerSettings(s); },
                [this](std::function<void(const std::string&)> onPicked) {
                    browsePanoramaFile(std::move(onPicked));
                }));
        mSettingsData.addTab(
            std::make_shared<ShortcutsSettingsTab>(
                [this]() { return mViewer.actionMapGroups(); }));
        setupMeshRenderSettingsTabs(mSettingsData, mDefaultMeshRenderSettings);

        mSettingsDialog.setOnAppliedCallback([this]() { mWindow.update(); });
        mSettingsDialog.setOnSaveErrorCallback([this](const std::string& msg) {
            mLoggerPanel.log(LoggerPanel::ERROR_LOG, msg);
        });

        mToolbarPanel.setOnSettingsClickedCallback(
            [this]() { openSettings(); });
    }

    void setupViewer()
    {
        mViewer.setDefaultDockArea(DockArea::CENTER);
        mViewer.setClosable(false);
        mViewer.setDrawableObjectVector(mDrawableObjectVector);

        mViewer.registerGlobalAction(
            "Take Screenshot",
            {Key::S, {KeyModifier::CONTROL}},
            [this]() { openScreenshotDialog(); });

        mViewer.registerGlobalAction(
            "Toggle Sidebar",
            {Key::B, {KeyModifier::CONTROL}},
            [this]() { setRightAreaVisible(!isRightAreaVisible()); });
    }

    void setupPanels()
    {
        mMeshListPanel.setOnVisibilityChangedCallback([this]() {
            mViewer.refreshEditors();
            mWindow.update();
        });
        mMeshListPanel.setOnSelectionChangedCallback([this](uint) {
            mViewer.refreshEditors();
            mWindow.requestLayoutSettle(2);
            mWindow.update();
        });
        mMeshListPanel.setRenameFunction(
            [this](
                std::shared_ptr<vcl::DrawableObject> obj,
                const std::string&                   newName) {
                if (obj && obj->name() != newName) {
                    auto action = std::make_unique<
                        vcl::RenameDrawableObjectAction<MeshViewerT>>(
                        this, obj, obj->name());
                    mViewer.pushUndoRedoAction(std::move(action));

                    obj->name() = newName;
                    updateGUI();
                }
            });
        mMeshListPanel.setDeleteFunction(
            [this](std::shared_ptr<vcl::DrawableObject> obj) {
                if (!obj)
                    return;
                const auto& vector = drawableObjects();
                auto it = std::find(vector.begin(), vector.end(), obj);
                if (it != vector.end()) {
                    const uint index = static_cast<uint>(
                        std::distance(vector.begin(), it));
                    auto action = std::make_unique<
                        vcl::DeleteDrawableObjectAction<MeshViewerT>>(
                        this, index, obj);
                    mViewer.pushUndoRedoAction(std::move(action));

                    removeDrawableObject(index);
                }
            });
        mMeshRenderSettingsPanel.setOnSettingsUpdatedCallback(
            [this]() { mWindow.update(); });
        mViewerSettingsPanel.setOnBrowsePanoramaCallback([this]() {
            openPanoramaDialog();
        });
        mLoggerPanel.setOnUpdatedCallback([this]() { mWindow.update(); });

        // Toolbar (dockable, top by default)
        DockPanel toolbarPanel;
        toolbarPanel.title         = TOOLBAR_TITLE;
        toolbarPanel.menuLabel     = "Toolbar";
        toolbarPanel.defaultArea   = DockArea::TOP;
        toolbarPanel.visible       = true;
        toolbarPanel.closable      = true;
        toolbarPanel.windowPadding = {6.0f, 4.0f};
        toolbarPanel.windowFlags =
            ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse;
        toolbarPanel.drawCallback = [this]() { mToolbarPanel.draw(mViewer); };
        mWindow.addDockPanel(std::move(toolbarPanel));

        // Meshes list
        DockPanel meshesPanel;
        meshesPanel.title        = MESHES_TITLE;
        meshesPanel.menuLabel    = "Meshes";
        meshesPanel.defaultArea  = DockArea::RIGHT;
        meshesPanel.visible      = true;
        meshesPanel.closable     = true;
        meshesPanel.drawCallback = [this]() { mMeshListPanel.draw(); };
        mWindow.addDockPanel(std::move(meshesPanel));

        // Mesh Render Settings
        DockPanel meshSettingsPanel;
        meshSettingsPanel.title        = MESH_SETTINGS_TITLE;
        meshSettingsPanel.menuLabel    = "Mesh Render Settings";
        meshSettingsPanel.defaultArea  = DockArea::RIGHT;
        meshSettingsPanel.visible      = true;
        meshSettingsPanel.closable     = true;
        meshSettingsPanel.drawCallback = [this]() {
            mMeshRenderSettingsPanel.draw();
        };
        mWindow.addDockPanel(std::move(meshSettingsPanel));

        // Logger
        DockPanel loggerPanel;
        loggerPanel.title        = LOGGER_TITLE;
        loggerPanel.menuLabel    = "Logger";
        loggerPanel.defaultArea  = DockArea::BOTTOM;
        loggerPanel.visible      = true;
        loggerPanel.closable     = true;
        loggerPanel.drawCallback = [this]() { mLoggerPanel.draw(); };
        mWindow.addDockPanel(std::move(loggerPanel));

        // Viewer Settings (floating / hidden by default, matching qt::MeshViewer)
        DockPanel viewerSettingsPanel;
        viewerSettingsPanel.title        = VIEWER_SETTINGS_TITLE;
        viewerSettingsPanel.menuLabel    = "Viewer Settings";
        viewerSettingsPanel.defaultArea  = DockArea::FLOATING;
        viewerSettingsPanel.visible      = false;
        viewerSettingsPanel.closable     = true;
        viewerSettingsPanel.drawCallback = [this]() {
            ViewerSettings settings = mViewer.viewerSettings();
            if (mViewerSettingsPanel.draw(settings)) {
                mViewer.setViewerSettings(settings);
                mWindow.update();
            }
        };
        mWindow.addDockPanel(std::move(viewerSettingsPanel));
    }

    void openPanoramaDialog()
    {
        browsePanoramaFile([this](const std::string& selected) {
            applyPanoramaFile(selected);
        });
    }

    void browsePanoramaFile(std::function<void(const std::string&)> onSelected)
    {
        FileDialogOptions opts;
        opts.title = "Load Panorama";
        opts.defaultPath =
            vcl::dialogDirectory("LoadPanorama", mSettingsFilePath);
        opts.filters      = {{"HDR Images", "hdr,exr,ktx,dds"}};
        opts.parentWindow = mWindow.nativeParentWindow();

        auto handlePicked = [this, cb = std::move(onSelected)](
                                const std::string& selected) {
            if (selected.empty())
                return;
            const std::filesystem::path p(selected);
            if (p.has_parent_path()) {
                vcl::setDialogDirectory(
                    "LoadPanorama",
                    p.parent_path().string(),
                    mSettingsFilePath);
            }
            if (cb)
                cb(selected);
            mWindow.update();
        };

        if (hasNativeFileDialog()) {
            mWindow.deferAction(
                [this,
                 opts         = std::move(opts),
                 handlePicked = std::move(handlePicked)]() mutable {
                    const auto res = openFileDialog(opts);
                    if (res) {
                        handlePicked(res.path);
                    }
                    else if (res.status == FileDialogStatus::UNAVAILABLE) {
                        mFileDialogFallback.open(opts, std::move(handlePicked));
                        updateGUI();
                    }
                });
        }
        else {
            mFileDialogFallback.open(opts, std::move(handlePicked));
            updateGUI();
        }
    }

    void applyPanoramaFile(const std::string& filename)
    {
        if (filename.empty())
            return;

        const std::filesystem::path p(filename);
        if (p.has_parent_path()) {
            vcl::setDialogDirectory(
                "LoadPanorama", p.parent_path().string(), mSettingsFilePath);
        }

        ViewerSettings settings = mViewer.viewerSettings();
        settings.panoramaPath   = filename;
        mViewer.setViewerSettings(settings);
        mWindow.update();
    }

    void applyLoadedCameraFile(const std::string& filename)
    {
        if (filename.empty())
            return;

        const std::filesystem::path p(filename);
        if (p.has_parent_path()) {
            vcl::setDialogDirectory(
                "LoadCamera", p.parent_path().string(), mSettingsFilePath);
        }

        try {
            const vcl::Camera<float> c = vcl::loadCamera<>(filename);
            mViewer.setCamera(c);
            mWindow.update();
        }
        catch (const std::exception& e) {
            mLoggerPanel.log(
                LoggerPanel::ERROR_LOG,
                "Error loading camera: " + std::string(e.what()));
        }
    }

    void applySavedCameraFile(const std::string& filename)
    {
        if (filename.empty())
            return;

        const std::filesystem::path p(filename);
        if (p.has_parent_path()) {
            vcl::setDialogDirectory(
                "SaveCamera", p.parent_path().string(), mSettingsFilePath);
        }

        try {
            vcl::saveCamera(mViewer.camera(), filename);
        }
        catch (const std::exception& e) {
            mLoggerPanel.log(
                LoggerPanel::ERROR_LOG,
                "Error saving camera: " + std::string(e.what()));
        }
    }

    void setupOverlays()
    {
        mScreenshotModal.setOnBrowseCallback([this]() {
            const std::string currentPath = mScreenshotModal.filePath();
            mWindow.deferAction([this, currentPath]() {
                FileDialogOptions opts;
                opts.title = "Save Screenshot";

                const std::filesystem::path p(currentPath);
                if (!currentPath.empty() && p.has_parent_path()) {
                    opts.defaultPath = p.parent_path().string();
                    opts.defaultName = p.filename().string();
                }
                else {
                    opts.defaultPath = vcl::dialogDirectory(
                        "SaveScreenshot", mSettingsFilePath);
                    opts.defaultName = "screenshot.png";
                }
                opts.filters      = {{"Image Files", "png,jpg,jpeg,bmp"}};
                opts.parentWindow = mWindow.nativeParentWindow();

                const auto res = saveFileDialog(opts);
                if (res) {
                    mScreenshotModal.setFilePath(res.path);
                    mWindow.update();
                }
                else if (res.status == FileDialogStatus::UNAVAILABLE) {
                    mFileDialogFallback.open(
                        opts, [this](const std::string& selected) {
                            mScreenshotModal.setFilePath(selected);
                            mWindow.update();
                        });
                    mWindow.update();
                }
            });
        });

        mScreenshotModal.setOnSaveCallback(
            [this](const std::string& filename, uint multiplier) {
                const std::filesystem::path p(filename);
                if (p.has_parent_path()) {
                    vcl::setDialogDirectory(
                        "SaveScreenshot",
                        p.parent_path().string(),
                        mSettingsFilePath);
                }
                mViewer.screenshot(filename, multiplier);
                mWindow.update();
            });

        mWindow.setOverlayCallback([this]() {
            const Point2d pxSize = mViewer.viewportSizePx();
            const uint    vw     = pxSize.x() > 0.0 ?
                                       static_cast<uint>(pxSize.x()) :
                                       mViewer.width();
            const uint    vh     = pxSize.y() > 0.0 ?
                                       static_cast<uint>(pxSize.y()) :
                                       mViewer.height();
            bool fallbackDrawn = false;
            auto drawFallback  = [&]() {
                if (!fallbackDrawn) {
                    mFileDialogFallback.draw();
                    fallbackDrawn = true;
                }
            };
            mScreenshotModal.draw(vw, vh, drawFallback);
            mSettingsDialog.draw(drawFallback);
            if (!fallbackDrawn) {
                mFileDialogFallback.draw();
            }
        });
    }

    void setupMenuBar()
    {
        mWindow.setMenuBarCallback([this]() {
            if (ImGui::BeginMenu("Edit")) {
                if (ImGui::MenuItem("Undo", "Ctrl+Z")) {
                    mViewer.undo();
                    mWindow.update();
                }
                if (ImGui::MenuItem("Redo", "Ctrl+Y")) {
                    mViewer.redo();
                    mWindow.update();
                }
                ImGui::Separator();
                if (ImGui::MenuItem(ICON_CI_SETTINGS_GEAR " Settings...")) {
                    openSettings();
                }
                ImGui::EndMenu();
            }

            if (ImGui::BeginMenu("View")) {
                bool rightVisible = isRightAreaVisible();
                if (ImGui::MenuItem(
                        "Show Right Sidebar", "Ctrl+B", &rightVisible)) {
                    setRightAreaVisible(rightVisible);
                }
                ImGui::Separator();
                mWindow.drawViewMenuItems();
                ImGui::EndMenu();
            }

            if (ImGui::BeginMenu("Render")) {
                ViewerSettings viewerSettings = mViewer.viewerSettings();

                if (ImGui::BeginMenu("Render Mode")) {
                    bool classicChecked =
                        (viewerSettings.renderMode == RenderMode::CLASSIC);
                    if (ImGui::MenuItem("Classic", nullptr, &classicChecked)) {
                        viewerSettings.renderMode = RenderMode::CLASSIC;
                        mViewer.setViewerSettings(viewerSettings);
                        mWindow.update();
                    }
                    bool pbrChecked =
                        (viewerSettings.renderMode == RenderMode::PBR);
                    if (ImGui::MenuItem("PBR", nullptr, &pbrChecked)) {
                        viewerSettings.renderMode = RenderMode::PBR;
                        mViewer.setViewerSettings(viewerSettings);
                        mWindow.update();
                    }
                    ImGui::EndMenu();
                }

                if (ImGui::BeginMenu("Camera View")) {
                    if (ImGui::MenuItem(
                            ICON_CI_FOLDER " Load Camera View...")) {
                        loadCameraView();
                    }
                    if (ImGui::MenuItem(ICON_CI_SAVE " Save Camera View...")) {
                        saveCameraView();
                    }
                    ImGui::EndMenu();
                }

                if (DockPanel* viewerSettingsPanel =
                        mWindow.findDockPanel(VIEWER_SETTINGS_TITLE)) {
                    if (ImGui::MenuItem(
                            ICON_CI_SETTINGS_GEAR " Viewer Settings",
                            nullptr,
                            &viewerSettingsPanel->visible)) {
                        mWindow.requestLayoutSettle(2);
                    }
                }

                ImGui::Separator();
                if (ImGui::MenuItem(
                        ICON_CI_DEVICE_CAMERA " Take Screenshot...",
                        "Ctrl+S")) {
                    openScreenshotDialog();
                }
                if (ImGui::MenuItem("Fit Scene", "R")) {
                    fitScene();
                }

                ImGui::EndMenu();
            }
        });
    }

    void applyPresetLayoutBuilder()
    {
        mWindow.setDefaultLayoutBuilder(
            [this](ImGuiID dockSpaceId, const ImVec2& dockSpaceSize) {
                buildPresetLayout(dockSpaceId, dockSpaceSize);
            });
    }

    void buildPresetLayout(ImGuiID dockSpaceId, const ImVec2& dockSpaceSize)
    {
        ImGui::DockBuilderRemoveNode(dockSpaceId);
        ImGui::DockBuilderAddNode(dockSpaceId, ImGuiDockNodeFlags_DockSpace);
        ImGui::DockBuilderSetNodeSize(dockSpaceId, dockSpaceSize);

        ImGuiID centerId = dockSpaceId;
        ImGuiID topId    = 0;
        ImGuiID rightId  = 0;

        // Top dockable toolbar right below the menu bar
        const float topRatio = std::clamp(
            scaled(42.0f) / std::max(1.0f, dockSpaceSize.y), 0.04f, 0.16f);
        ImGui::DockBuilderSplitNode(
            centerId, ImGuiDir_Up, topRatio, &topId, &centerId);
        if (ImGuiDockNode* topNode = ImGui::DockBuilderGetNode(topId)) {
            topNode->LocalFlags |= ImGuiDockNodeFlags_AutoHideTabBar;
        }

        // Right sidebar
        ImGui::DockBuilderSplitNode(
            centerId, ImGuiDir_Right, 0.26f, &rightId, &centerId);

        // Left sidebar, only for user windows (no built-in one goes there)
        ImGuiID leftId = 0;
        if (hasUserWindowIn(DockArea::LEFT)) {
            ImGui::DockBuilderSplitNode(
                centerId, ImGuiDir_Left, 0.22f, &leftId, &centerId);
        }

        // Bottom strip: in the QT_LIKE preset only for user windows
        ImGuiID bottomId = 0;
        if (mLayoutPreset == LayoutPreset::VSCODE ||
            hasUserWindowIn(DockArea::BOTTOM)) {
            ImGui::DockBuilderSplitNode(
                centerId, ImGuiDir_Down, 0.20f, &bottomId, &centerId);
        }

        // the node of the right sidebar that receives the user windows
        ImGuiID userRightId = 0;

        if (mLayoutPreset == LayoutPreset::VSCODE) {
            // VS Code style: Logger at bottom under the viewport, Meshes +
            // Render Settings stacked on the right.
            ImGuiID rightTopId    = 0;
            ImGuiID rightBottomId = 0;

            ImGui::DockBuilderSplitNode(
                rightId, ImGuiDir_Down, 0.62f, &rightBottomId, &rightTopId);
            userRightId = rightBottomId;

            ImGui::DockBuilderDockWindow(TOOLBAR_TITLE, topId);
            ImGui::DockBuilderDockWindow(VIEWPORT_TITLE, centerId);
            ImGui::DockBuilderDockWindow(MESHES_TITLE, rightTopId);
            ImGui::DockBuilderDockWindow(MESH_SETTINGS_TITLE, rightBottomId);
            ImGui::DockBuilderDockWindow(LOGGER_TITLE, bottomId);
        }
        else {
            // Qt MeshViewer style: Meshes, Mesh Render Settings, and Logger
            // all stacked vertically on the right.
            ImGuiID rightTopId    = 0;
            ImGuiID rightMidId    = 0;
            ImGuiID rightBottomId = 0;

            ImGui::DockBuilderSplitNode(
                rightId, ImGuiDir_Down, 0.70f, &rightMidId, &rightTopId);
            ImGui::DockBuilderSplitNode(
                rightMidId, ImGuiDir_Down, 0.30f, &rightBottomId, &rightMidId);
            userRightId = rightMidId;

            ImGui::DockBuilderDockWindow(TOOLBAR_TITLE, topId);
            ImGui::DockBuilderDockWindow(VIEWPORT_TITLE, centerId);
            ImGui::DockBuilderDockWindow(MESHES_TITLE, rightTopId);
            ImGui::DockBuilderDockWindow(MESH_SETTINGS_TITLE, rightMidId);
            ImGui::DockBuilderDockWindow(LOGGER_TITLE, rightBottomId);
        }

        forEachUserWindow([&](const std::string& title, DockArea area) {
            ImGuiID nodeId = 0;
            switch (area) {
            case DockArea::CENTER: nodeId = centerId; break;
            case DockArea::LEFT: nodeId = leftId; break;
            case DockArea::RIGHT: nodeId = userRightId; break;
            case DockArea::TOP: nodeId = topId; break;
            case DockArea::BOTTOM: nodeId = bottomId; break;
            case DockArea::FLOATING: break;
            }
            if (nodeId != 0) {
                ImGui::DockBuilderDockWindow(title.c_str(), nodeId);
            }
        });

        if (ImGuiDockNode* centerNode = ImGui::DockBuilderGetNode(centerId)) {
            centerNode->LocalFlags |= ImGuiDockNodeFlags_AutoHideTabBar;
        }

        ImGui::DockBuilderFinish(dockSpaceId);
    }

    // calls fn(title, area) for the panels and viewports added by the user
    void forEachUserWindow(auto&& fn) const
    {
        for (const DockPanel& panel : mWindow.dockPanels()) {
            const std::string& title = panel.title;
            if (title != TOOLBAR_TITLE && title != MESHES_TITLE &&
                title != MESH_SETTINGS_TITLE && title != LOGGER_TITLE &&
                title != VIEWER_SETTINGS_TITLE) {
                fn(title, panel.defaultArea);
            }
        }
        for (const WidgetBase* widget : mWindow.dockWidgets()) {
            if (widget->widgetTitle() != VIEWPORT_TITLE) {
                fn(widget->widgetTitle(), widget->defaultDockArea());
            }
        }
    }

    bool hasUserWindowIn(DockArea area) const
    {
        bool found = false;
        forEachUserWindow([&](const std::string&, DockArea a) {
            found = found || a == area;
        });
        return found;
    }
};

#ifdef VCLIB_WITH_GLFW
/**
 * @brief Convenience alias for a GLFW-backed dockable ImGui mesh viewer.
 */
using MeshViewer = MeshViewerT<glfw::WindowManager>;
#endif

} // namespace vcl::imgui

#endif // VCL_IMGUI_MESH_VIEWER_H
