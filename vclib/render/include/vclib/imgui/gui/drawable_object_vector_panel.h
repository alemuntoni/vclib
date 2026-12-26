// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_IMGUI_GUI_DRAWABLE_OBJECT_VECTOR_PANEL_H
#define VCL_IMGUI_GUI_DRAWABLE_OBJECT_VECTOR_PANEL_H

#include "drawable_object_item.h"

#include <vclib/render/drawable/drawable_object_vector.h>

#include <imgui/imgui.h>

#include <functional>
#include <memory>

namespace vcl::imgui {

/**
 * @brief Dockable ImGui panel displaying a `DrawableObjectVector` as a
 * 3-column tree (`Name`, `Value`, optional `Icon`) with per-object visibility
 * toggles (including Ctrl+Click visibility isolation), selection, expandable
 * mesh info / transform matrix / materials, and customizable icon badges.
 *
 * This is the ImGui counterpart of `vcl::qt::DrawableObjectVectorTree`.
 */
class DrawableObjectVectorPanel
{
public:
    using IconFunction = DrawableObjectItem::IconFunction;

private:
    std::shared_ptr<vcl::DrawableObjectVector> mDrawList;

    IconFunction              mIconFunction;
    std::function<void()>     mOnVisibilityChanged;
    std::function<void(uint)> mOnSelectionChanged;

public:
    DrawableObjectVectorPanel() = default;

    /**
     * @brief Constructs a panel bound to the given `DrawableObjectVector`.
     * @param[in] drawList: Shared drawable object list to display and edit.
     */
    explicit DrawableObjectVectorPanel(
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
        mDrawList = std::move(drawList);
    }

    /// Returns the currently bound `DrawableObjectVector`.
    const std::shared_ptr<vcl::DrawableObjectVector>& drawableObjectVector()
        const
    {
        return mDrawList;
    }

    /**
     * @brief Sets the callback that supplies an `IconBadge` (and optional
     * tooltip) for column 2 of each drawable object row.
     */
    void setIconFunction(IconFunction f) { mIconFunction = std::move(f); }

    /**
     * @brief Sets a callback invoked whenever an object's visibility checkbox
     * is toggled (including Ctrl+Click isolation).
     */
    void setOnVisibilityChangedCallback(std::function<void()> callback)
    {
        mOnVisibilityChanged = std::move(callback);
    }

    /**
     * @brief Sets a callback invoked when the user selects an object row.
     *
     * The callback receives the newly selected object's index.
     */
    void setOnSelectionChangedCallback(std::function<void(uint)> callback)
    {
        mOnSelectionChanged = std::move(callback);
    }

    /**
     * @brief Draws the object tree inside the current ImGui window.
     */
    void draw()
    {
        if (!mDrawList || mDrawList->empty()) {
            ImGui::TextDisabled("No objects loaded");
            return;
        }

        const uint selectedId = mDrawList->selectedObjectId();

        static constexpr ImGuiTableFlags TABLE_FLAGS =
            ImGuiTableFlags_BordersH | ImGuiTableFlags_RowBg |
            ImGuiTableFlags_Resizable | ImGuiTableFlags_ScrollY;

        if (ImGui::BeginTable("##DrawableObjectTable", 3, TABLE_FLAGS)) {
            ImGui::TableSetupColumn(
                "##Name", ImGuiTableColumnFlags_WidthStretch, 0.52f);
            ImGui::TableSetupColumn(
                "##Value", ImGuiTableColumnFlags_WidthStretch, 0.48f);

            ImGuiTableColumnFlags iconColFlags =
                ImGuiTableColumnFlags_WidthFixed |
                ImGuiTableColumnFlags_NoResize;
            if (!mIconFunction)
                iconColFlags |= ImGuiTableColumnFlags_Disabled;
            ImGui::TableSetupColumn("##Icon", iconColFlags, scaled(26.0f));

            bool visibilityChanged = false;
            uint newSelectedId     = UINT_NULL;

            for (uint i = 0; i < mDrawList->size(); ++i) {
                const auto& obj = mDrawList->at(i);
                const auto  res = DrawableObjectItem::draw(
                    obj, selectedId == i, mIconFunction);

                if (res.isolateVisibility) {
                    for (uint j = 0; j < mDrawList->size(); ++j) {
                        if (auto& other = mDrawList->at(j)) {
                            other->setVisibility(j == i);
                        }
                    }
                    visibilityChanged = true;
                }
                else if (res.visibilityToggled) {
                    visibilityChanged = true;
                }

                if (res.selected) {
                    newSelectedId = i;
                }
            }

            ImGui::EndTable();

            if (newSelectedId != UINT_NULL) {
                mDrawList->setSelectedObjectId(newSelectedId);
                if (mOnSelectionChanged)
                    mOnSelectionChanged(newSelectedId);
            }
            if (visibilityChanged && mOnVisibilityChanged) {
                mOnVisibilityChanged();
            }
        }
    }
};

} // namespace vcl::imgui

#endif // VCL_IMGUI_GUI_DRAWABLE_OBJECT_VECTOR_PANEL_H
