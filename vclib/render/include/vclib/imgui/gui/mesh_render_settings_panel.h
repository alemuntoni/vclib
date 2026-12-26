// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_IMGUI_GUI_MESH_RENDER_SETTINGS_PANEL_H
#define VCL_IMGUI_GUI_MESH_RENDER_SETTINGS_PANEL_H

#include "../style.h"
#include "mesh_render_settings_frame/edges_frame.h"
#include "mesh_render_settings_frame/points_frame.h"
#include "mesh_render_settings_frame/surface_frame.h"
#include "mesh_render_settings_frame/wireframe_frame.h"

#include <vclib/render/drawable/abstract_drawable_mesh.h>
#include <vclib/render/drawable/drawable_object_vector.h>

#include <imgui/imgui.h>

#include <algorithm>
#include <array>
#include <cmath>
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

        const std::array<std::pair<Tab, GenericMeshRenderSettingsFrame*>, 4>
            tabs = {
                {{Tab::POINTS, &pointsFrame},
                 {Tab::SURFACE, &surfaceFrame},
                 {Tab::WIREFRAME, &wireframeFrame},
                 {Tab::EDGES, &edgesFrame}}};

        ImGuiStorage* storage = ImGui::GetStateStorage();
        const ImGuiID tabKey  = ImGui::GetID("##StaticMeshRenderTab");
        const int     stored  = storage->GetInt(tabKey, -1);
        Tab           activeTab =
            (stored >= 0 && stored <= 3) ? static_cast<Tab>(stored) :
                                           defaultTabFor(newSettings);
        if (!isTabCapableIn(activeTab, newSettings, tabs)) {
            activeTab = defaultTabFor(newSettings);
        }

        drawTabsWithCheckboxes(newSettings, activeTab, tabs);
        storage->SetInt(tabKey, static_cast<int>(activeTab));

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

    static bool isTabCapableIn(
        Tab                            tab,
        const vcl::MeshRenderSettings& settings,
        const std::array<std::pair<Tab, GenericMeshRenderSettingsFrame*>, 4>&
            tabs)
    {
        for (const auto& [t, frame] : tabs) {
            if (t == tab) {
                return frame->isCapable(settings);
            }
        }
        return false;
    }

    static bool drawTabsWithCheckboxes(
        vcl::MeshRenderSettings& settings,
        Tab&                     activeTab,
        const std::array<std::pair<Tab, GenericMeshRenderSettingsFrame*>, 4>&
            tabs)
    {
        const ImGuiStyle& style    = ImGui::GetStyle();
        const float       textH    = ImGui::GetTextLineHeight();
        const float       cbPad    = std::max(1.0f, scaled(1.0f));
        const float       cbSize   = textH + cbPad * 2.0f;
        const float       tabH     = std::max(
            textH + style.FramePadding.y * 2.0f, cbSize + scaled(6.0f));
        const float cbOffsetY   = std::floor((tabH - cbSize) * 0.5f);
        const float textOffsetY = std::floor((tabH - textH) * 0.5f);
        const float padLeft     = scaled(6.0f);
        const float innerGap    = scaled(5.0f);
        const float padRight    = scaled(8.0f);
        const float tabGap      = scaled(3.0f);
        const float rowGap      = scaled(3.0f);
        const float rounding    = style.TabRounding;
        const float overlineH =
            std::max(scaled(2.0f), style.TabBarOverlineSize);

        const ImVec2 origin = ImGui::GetCursorScreenPos();
        const float  availW = std::max(1.0f, ImGui::GetContentRegionAvail().x);
        float        curX   = origin.x;
        float        curY   = origin.y;
        uint         col    = 0;
        bool         anyTab = false;
        bool         changed = false;

        struct TabVisual
        {
            Tab    tab     = Tab::SURFACE;
            ImVec2 min     = ImVec2(0.0f, 0.0f);
            ImVec2 max     = ImVec2(0.0f, 0.0f);
            bool   hovered = false;
        };

        std::array<TabVisual, 4> visuals;
        std::size_t              visualCount = 0;

        ImDrawList* drawList = ImGui::GetWindowDrawList();
        // Channel 0: tab backgrounds & selected overline; Channel 1: controls.
        drawList->ChannelsSplit(2);
        drawList->ChannelsSetCurrent(1);

        ImGui::PushID("##MeshRenderSettingsTabs");
        for (const auto& [tab, frame] : tabs) {
            if (!frame->isCapable(settings))
                continue;

            anyTab = true;
            const char*  title    = frame->title();
            const ImVec2 textSize = ImGui::CalcTextSize(title);
            const float  tabW     = padLeft + cbSize + innerGap + textSize.x +
                               padRight;

            if (col > 0 && (curX - origin.x) + tabW > availW) {
                curX = origin.x;
                curY += tabH + rowGap;
                col = 0;
            }

            const ImVec2 tabMin(curX, curY);
            const ImVec2 tabMax(curX + tabW, curY + tabH);

            ImGui::PushID(title);

            // Compact visibility checkbox inside the tab (toggles layer
            // visibility without switching the active tab, matching Qt).
            ImGui::SetCursorScreenPos(
                ImVec2(tabMin.x + padLeft, tabMin.y + cbOffsetY));
            ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(cbPad, cbPad));
            bool vis = frame->isVisible(settings);
            if (ImGui::Checkbox("##TabVis", &vis)) {
                frame->setVisible(settings, vis);
                changed = true;
            }
            ImGui::PopStyleVar();
            if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayShort)) {
                ImGui::SetTooltip("Toggle %s visibility", title);
            }

            // Clickable label area covering the rest of the tab (no overlap
            // with the checkbox).
            const float labelAreaX = tabMin.x + padLeft + cbSize;
            const float labelAreaW = std::max(1.0f, tabMax.x - labelAreaX);
            ImGui::SetCursorScreenPos(ImVec2(labelAreaX, tabMin.y));
            if (ImGui::InvisibleButton("##TabSelect", ImVec2(labelAreaW, tabH))) {
                activeTab = tab;
            }
            const bool tabHovered = ImGui::IsItemHovered();

            drawList->AddText(
                ImVec2(labelAreaX + innerGap, tabMin.y + textOffsetY),
                ImGui::GetColorU32(ImGuiCol_Text),
                title);

            visuals[visualCount++] = TabVisual {tab, tabMin, tabMax, tabHovered};

            ImGui::PopID();

            curX += tabW + tabGap;
            ++col;
        }
        ImGui::PopID();

        // Draw tab backgrounds & selected overline on Channel 0 after all clicks
        // are resolved so the active highlight switches cleanly on the same
        // frame without any two-tab flash.
        drawList->ChannelsSetCurrent(0);
        for (std::size_t i = 0; i < visualCount; ++i) {
            const TabVisual& tv         = visuals[i];
            const bool       isSelected = (activeTab == tv.tab);
            const ImU32      bgCol      = ImGui::GetColorU32(
                isSelected ? ImGuiCol_TabSelected :
                tv.hovered ? ImGuiCol_TabHovered :
                             ImGuiCol_Tab);
            drawList->AddRectFilled(
                tv.min, tv.max, bgCol, rounding, ImDrawFlags_RoundCornersTop);

            if (isSelected && overlineH > 0.0f) {
                drawList->AddRectFilled(
                    tv.min,
                    ImVec2(tv.max.x, tv.min.y + overlineH),
                    ImGui::GetColorU32(ImGuiCol_TabSelectedOverline),
                    rounding,
                    ImDrawFlags_RoundCornersTop);
            }
        }

        drawList->ChannelsMerge();

        if (!anyTab)
            return false;

        GenericMeshRenderSettingsFrame* activeFrame = nullptr;
        for (const auto& [tab, frame] : tabs) {
            if (tab == activeTab && frame->isCapable(settings)) {
                activeFrame = frame;
                break;
            }
        }

        // Bottom border separating the tab strip from the active tab body.
        const float borderY = curY + tabH;
        drawList->AddLine(
            ImVec2(origin.x, borderY),
            ImVec2(origin.x + availW, borderY),
            ImGui::GetColorU32(ImGuiCol_Border),
            std::max(1.0f, style.TabBarBorderSize));

        // Commit cursor position below the tab strip via Dummy (avoids ImGui
        // SetCursorPos boundary assertion).
        ImGui::SetCursorScreenPos(ImVec2(origin.x, borderY));
        ImGui::Dummy(ImVec2(0.0f, scaled(4.0f)));

        if (activeFrame) {
            ImGui::PushID(activeFrame->title());
            if (activeFrame->draw(
                    settings, "Visible", /*showVisibilityCheckbox=*/false)) {
                changed = true;
            }
            ImGui::PopID();
        }

        return changed;
    }

    bool drawTabbedSettings(vcl::MeshRenderSettings& settings)
    {
        const std::array<std::pair<Tab, GenericMeshRenderSettingsFrame*>, 4>
            tabs = {
                {{Tab::POINTS, &mPointsFrame},
                 {Tab::SURFACE, &mSurfaceFrame},
                 {Tab::WIREFRAME, &mWireframeFrame},
                 {Tab::EDGES, &mEdgesFrame}}};

        if (mPendingTabReset || !isTabCapable(mCurrentTab, settings)) {
            mCurrentTab      = defaultTabFor(settings);
            mPendingTabReset = false;
        }

        return drawTabsWithCheckboxes(settings, mCurrentTab, tabs);
    }
};

} // namespace vcl::imgui

#endif // VCL_IMGUI_GUI_MESH_RENDER_SETTINGS_PANEL_H
