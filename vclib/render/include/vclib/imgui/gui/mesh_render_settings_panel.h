// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_IMGUI_GUI_MESH_RENDER_SETTINGS_PANEL_H
#define VCL_IMGUI_GUI_MESH_RENDER_SETTINGS_PANEL_H

#include "mesh_render_settings_frame/edges_frame.h"
#include "mesh_render_settings_frame/points_frame.h"
#include "mesh_render_settings_frame/surface_frame.h"
#include "mesh_render_settings_frame/wireframe_frame.h"

#include <vclib/render/drawable/abstract_drawable_mesh.h>
#include <vclib/render/drawable/drawable_object_vector.h>

#include <imgui/imgui.h>

#include <array>
#include <functional>
#include <memory>

namespace vcl::imgui {

/**
 * @brief Dockable ImGui panel for editing `MeshRenderSettings` (Points,
 * Surface, Wireframe, Edges) of the currently selected mesh or all meshes in a
 * `DrawableObjectVector`.
 *
 * This is the ImGui counterpart of `vcl::qt::MeshRenderSettingsFrame`:
 * - Delegates each tab to its dedicated frame class under
 *   `gui/mesh_render_settings_frame/`.
 * - Focuses the default tab by priority: **Surface → Edges → Points** (so
 *   surface meshes open on Surface, edge-only meshes on Edges, and point clouds
 *   on Points).
 * - Places `Apply to all meshes` below the tab bar. When enabled, all
 *   capabilities are temporarily unlocked (`setAllCapabilities(true)`) so
 *   heterogeneous scenes (e.g., mixed point clouds and surface meshes) can be
 *   edited uniformly via `updateIfCapable()`; unchecking restores the selected
 *   mesh's own settings and capabilities.
 */
class MeshRenderSettingsPanel
{
    enum class Tab { POINTS = 0, SURFACE = 1, WIREFRAME = 2, EDGES = 3 };

    std::shared_ptr<vcl::DrawableObjectVector> mDrawList;
    bool                                       mApplyToAll = false;
    vcl::MeshRenderSettings                    mApplyToAllSettings;
    Tab                                        mCurrentTab      = Tab::SURFACE;
    bool                                       mPendingTabReset = true;
    std::function<void()>                      mOnSettingsUpdated;

    PointsFrame    mPointsFrame;
    SurfaceFrame   mSurfaceFrame;
    WireframeFrame mWireframeFrame;
    EdgesFrame     mEdgesFrame;

public:
    MeshRenderSettingsPanel() = default;

    /**
     * @brief Constructs a panel bound to the given `DrawableObjectVector`.
     * @param[in] drawList: Shared drawable object list whose selected mesh is
     * edited.
     */
    explicit MeshRenderSettingsPanel(
        std::shared_ptr<vcl::DrawableObjectVector> drawList) :
            mDrawList(std::move(drawList))
    {
    }

    /**
     * @brief Binds the panel to a `DrawableObjectVector`.
     */
    void setDrawableObjectVector(
        std::shared_ptr<vcl::DrawableObjectVector> drawList)
    {
        mDrawList        = std::move(drawList);
        mPendingTabReset = true;
    }

    /**
     * @brief Sets a callback invoked whenever render settings are modified.
     */
    void setOnSettingsUpdatedCallback(std::function<void()> callback)
    {
        mOnSettingsUpdated = std::move(callback);
    }

    /**
     * @brief Requests re-evaluating the active tab on the next draw using the
     * default priority (`Surface` → `Edges` → `Points`).
     */
    void selectDefaultTab() { mPendingTabReset = true; }

    /// Returns true if edits are propagated to all meshes in the bound list.
    bool applyToAll() const { return mApplyToAll; }

    /// Enables or disables propagating setting changes to all meshes.
    void setApplyToAll(bool applyToAll)
    {
        if (mApplyToAll == applyToAll)
            return;

        mApplyToAll = applyToAll;
        if (mApplyToAll) {
            auto selected = selectedMesh();
            initApplyToAllSettings(selected.get());
        }
    }

    /**
     * @brief Draws the render settings for the selected mesh in the bound
     * `DrawableObjectVector`.
     *
     * @return `true` if any mesh render setting was modified.
     */
    bool draw()
    {
        auto drawable = selectedMesh();
        if (!drawable) {
            if (!mDrawList || mDrawList->empty() ||
                mDrawList->selectedObjectId() >= mDrawList->size()) {
                ImGui::TextDisabled("No mesh selected");
            }
            else {
                ImGui::TextDisabled("Selected object is not a mesh");
            }
            return false;
        }

        bool changed = false;

        if (mApplyToAll) {
            changed = drawTabbedSettings(mApplyToAllSettings);
            if (changed) {
                propagateToAllMeshes(mApplyToAllSettings);
            }
        }
        else {
            vcl::MeshRenderSettings newSettings = drawable->renderSettings();
            changed = drawTabbedSettings(newSettings);
            if (changed) {
                drawable->setRenderSettings(newSettings);
            }
        }

        ImGui::Spacing();
        ImGui::Separator();

        bool       applyToAll   = mApplyToAll;
        const bool applyToggled =
            ImGui::Checkbox("Apply to all meshes", &applyToAll);
        if (applyToggled) {
            mApplyToAll = applyToAll;
            if (mApplyToAll) {
                initApplyToAllSettings(drawable.get());
                propagateToAllMeshes(mApplyToAllSettings);
                changed = true;
            }
            else if (!isTabCapable(mCurrentTab, drawable->renderSettings())) {
                mPendingTabReset = true;
            }
        }

        if (changed) {
            if (mOnSettingsUpdated)
                mOnSettingsUpdated();
            return true;
        }
        return false;
    }

    /**
     * @brief Draws the tabbed render settings directly for a given mesh.
     *
     * @return `true` if the mesh's render settings were modified.
     */
    static bool draw(vcl::AbstractDrawableMesh& drawable)
    {
        const vcl::MeshRenderSettings settings    = drawable.renderSettings();
        vcl::MeshRenderSettings       newSettings = settings;

        PointsFrame    pointsFrame;
        SurfaceFrame   surfaceFrame;
        WireframeFrame wireframeFrame;
        EdgesFrame     edgesFrame;

        const std::array<GenericMeshRenderSettingsFrame*, 4> frames = {
            &pointsFrame, &surfaceFrame, &wireframeFrame, &edgesFrame};

        if (ImGui::BeginTabBar("##MeshRenderSettingsTabs")) {
            for (GenericMeshRenderSettingsFrame* frame : frames) {
                if (frame->isCapable(newSettings) &&
                    ImGui::BeginTabItem(frame->title())) {
                    frame->draw(newSettings);
                    ImGui::EndTabItem();
                }
            }
            ImGui::EndTabBar();
        }

        if (newSettings != settings) {
            drawable.setRenderSettings(newSettings);
            return true;
        }
        return false;
    }

private:
    std::shared_ptr<vcl::AbstractDrawableMesh> selectedMesh() const
    {
        if (!mDrawList || mDrawList->empty())
            return nullptr;
        const uint meshIndex = mDrawList->selectedObjectId();
        if (meshIndex >= mDrawList->size())
            return nullptr;
        return std::dynamic_pointer_cast<vcl::AbstractDrawableMesh>(
            mDrawList->at(meshIndex));
    }

    static Tab defaultTabFor(const vcl::MeshRenderSettings& settings)
    {
        using MRI = vcl::MeshRenderInfo;
        if (settings.canSurface(MRI::Surface::VISIBLE))
            return Tab::SURFACE;
        if (settings.canEdges(MRI::Edges::VISIBLE))
            return Tab::EDGES;
        if (settings.canPoints(MRI::Points::VISIBLE))
            return Tab::POINTS;
        return Tab::WIREFRAME;
    }

    bool isTabCapable(Tab tab, const vcl::MeshRenderSettings& settings) const
    {
        switch (tab) {
        case Tab::POINTS: return mPointsFrame.isCapable(settings);
        case Tab::SURFACE: return mSurfaceFrame.isCapable(settings);
        case Tab::WIREFRAME: return mWireframeFrame.isCapable(settings);
        case Tab::EDGES: return mEdgesFrame.isCapable(settings);
        }
        return false;
    }

    void initApplyToAllSettings(const vcl::AbstractDrawableMesh* referenceMesh)
    {
        vcl::MeshRenderSettings base;
        base.setAllCapabilities(true);
        base.setDefaultSettingsFromCapability();
        if (referenceMesh) {
            base.updateIfCapable(referenceMesh->renderSettings());
        }
        mApplyToAllSettings = base;
    }

    void propagateToAllMeshes(const vcl::MeshRenderSettings& targetSettings)
    {
        if (!mDrawList)
            return;
        for (uint i = 0; i < mDrawList->size(); ++i) {
            auto mesh = std::dynamic_pointer_cast<vcl::AbstractDrawableMesh>(
                mDrawList->at(i));
            if (mesh) {
                vcl::MeshRenderSettings rs = mesh->renderSettings();
                rs.updateIfCapable(targetSettings);
                mesh->setRenderSettings(rs);
            }
        }
    }

    bool drawTabbedSettings(vcl::MeshRenderSettings& settings)
    {
        const std::array<std::pair<Tab, GenericMeshRenderSettingsFrame*>, 4>
            tabs = {
                {{Tab::POINTS, &mPointsFrame},
                 {Tab::SURFACE, &mSurfaceFrame},
                 {Tab::WIREFRAME, &mWireframeFrame},
                 {Tab::EDGES, &mEdgesFrame}}};

        const bool needSelect =
            mPendingTabReset || !isTabCapable(mCurrentTab, settings);
        const Tab tabToSelect =
            needSelect ? defaultTabFor(settings) : mCurrentTab;

        bool changed = false;

        if (ImGui::BeginTabBar("##MeshRenderSettingsTabs")) {
            for (const auto& [tab, frame] : tabs) {
                if (!frame->isCapable(settings))
                    continue;

                ImGuiTabItemFlags flags = ImGuiTabItemFlags_None;
                if (needSelect && tab == tabToSelect)
                    flags |= ImGuiTabItemFlags_SetSelected;

                if (ImGui::BeginTabItem(frame->title(), nullptr, flags)) {
                    if (!needSelect)
                        mCurrentTab = tab;
                    if (frame->draw(settings))
                        changed = true;
                    ImGui::EndTabItem();
                }
            }
            ImGui::EndTabBar();
        }

        if (needSelect) {
            mCurrentTab      = tabToSelect;
            mPendingTabReset = false;
        }

        return changed;
    }
};

} // namespace vcl::imgui

#endif // VCL_IMGUI_GUI_MESH_RENDER_SETTINGS_PANEL_H
