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

#include <algorithm>
#include <functional>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace vcl::imgui {

/**
 * @brief Dockable ImGui panel displaying a `DrawableObjectVector` as a
 * 3-column tree (`Name`, `Value`, optional `Icon`) with per-object visibility
 * toggles (including Ctrl+Click visibility isolation), selection, expandable
 * mesh info / transform matrix / materials, customizable icon badges, and a
 * right-click context menu (`Rename`, `Delete`, and custom actions).
 *
 * This is the ImGui counterpart of `vcl::qt::DrawableObjectVectorTree`.
 */
class DrawableObjectVectorPanel
{
public:
    using IconFunction = DrawableObjectItem::IconFunction;
    using RenameFunction = std::function<
        void(std::shared_ptr<vcl::DrawableObject>, const std::string&)>;
    using DeleteFunction =
        std::function<void(std::shared_ptr<vcl::DrawableObject>)>;
    using CustomActionFunction =
        std::function<void(std::shared_ptr<vcl::DrawableObject>)>;

private:
    struct RenameState
    {
        std::weak_ptr<vcl::DrawableObject> target;
        std::string                        buffer;
        bool                               focusNextFrame = false;
        bool                               wasActive      = false;

        void reset()
        {
            target.reset();
            buffer.clear();
            focusNextFrame = false;
            wasActive      = false;
        }
    };

    std::shared_ptr<vcl::DrawableObjectVector> mDrawList;

    IconFunction   mIconFunction;
    RenameFunction mRenameFunction;
    DeleteFunction mDeleteFunction;
    std::vector<std::pair<std::string, CustomActionFunction>> mCustomActions;

    std::function<void()>     mOnVisibilityChanged;
    std::function<void(uint)> mOnSelectionChanged;

    RenameState mRename;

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
        mRename.reset();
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
     * @brief Sets the callback invoked when an object is renamed inline.
     */
    void setRenameFunction(RenameFunction f) { mRenameFunction = std::move(f); }

    /**
     * @brief Sets the callback invoked when an object is deleted from the
     * context menu.
     */
    void setDeleteFunction(DeleteFunction f) { mDeleteFunction = std::move(f); }

    /**
     * @brief Appends a custom action to the per-object right-click context
     * menu.
     */
    void addCustomContextMenuAction(
        const std::string&   name,
        CustomActionFunction f)
    {
        mCustomActions.emplace_back(name, std::move(f));
    }

    /**
     * @brief Removes all custom actions from the per-object context menu.
     */
    void clearCustomContextMenuActions() { mCustomActions.clear(); }

    /**
     * @brief Starts inline renaming for @p obj on the next frame.
     */
    void startRename(const std::shared_ptr<vcl::DrawableObject>& obj)
    {
        if (!obj)
            return;
        mRename.target         = obj;
        mRename.buffer         = obj->name();
        mRename.focusNextFrame = true;
        mRename.wasActive      = false;
    }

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
            mRename.reset();
            ImGui::TextDisabled("No objects loaded");
            return;
        }

        if (mDrawList->selectedObjectId() >= mDrawList->size()) {
            mDrawList->setSelectedObjectId(mDrawList->size() - 1);
        }

        const uint selectedId = mDrawList->selectedObjectId();

        auto renameTarget = mRename.target.lock();
        if (!renameTarget) {
            mRename.reset();
        }

        // Support F2 shortcut to start inline rename when this panel is focused
        if (!renameTarget &&
            ImGui::IsWindowFocused(ImGuiFocusedFlags_ChildWindows) &&
            ImGui::IsKeyPressed(ImGuiKey_F2) &&
            selectedId < mDrawList->size()) {
            startRename(mDrawList->at(selectedId));
            renameTarget = mRename.target.lock();
        }

        static constexpr ImGuiTableFlags TABLE_FLAGS =
            ImGuiTableFlags_BordersH | ImGuiTableFlags_RowBg |
            ImGuiTableFlags_Resizable | ImGuiTableFlags_ScrollY;

        bool visibilityChanged = false;
        uint newSelectedId     = UINT_NULL;

        std::shared_ptr<vcl::DrawableObject> pendingStartRename;
        std::shared_ptr<vcl::DrawableObject> pendingCommitRename;
        std::string                          pendingCommitName;
        bool                                 pendingCancelRename = false;
        std::shared_ptr<vcl::DrawableObject> pendingDelete;
        std::pair<CustomActionFunction, std::shared_ptr<vcl::DrawableObject>>
            pendingCustomAction;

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

            for (uint i = 0; i < mDrawList->size(); ++i) {
                const auto& obj = mDrawList->at(i);

                DrawableObjectItem::RenameContext renameCtx {
                    mRename.buffer, mRename.focusNextFrame, mRename.wasActive};
                DrawableObjectItem::RenameContext* activeRenameCtx =
                    (renameTarget && obj == renameTarget) ? &renameCtx :
                                                            nullptr;

                auto drawContextMenu = [&]() {
                    if (ImGui::MenuItem("Rename", "F2")) {
                        pendingStartRename = obj;
                    }
                    if (ImGui::MenuItem("Delete")) {
                        pendingDelete = obj;
                    }
                    if (!mCustomActions.empty()) {
                        ImGui::Separator();
                        for (const auto& [actionName, actionFn] :
                             mCustomActions) {
                            if (ImGui::MenuItem(actionName.c_str())) {
                                pendingCustomAction = {actionFn, obj};
                            }
                        }
                    }
                };

                const auto res = DrawableObjectItem::draw(
                    obj,
                    selectedId == i,
                    mIconFunction,
                    activeRenameCtx,
                    drawContextMenu);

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

                if (res.renameRequested) {
                    pendingStartRename = obj;
                }
                else if (res.renameCommitted) {
                    pendingCommitRename = obj;
                    pendingCommitName   = mRename.buffer;
                }
                else if (res.renameCancelled) {
                    pendingCancelRename = true;
                }
            }

            ImGui::EndTable();
        }

        // Apply deferred actions safely outside the table iteration loop.
        if (pendingCancelRename) {
            mRename.reset();
        }
        else if (pendingCommitRename) {
            mRename.reset();
            if (!pendingCommitName.empty() &&
                pendingCommitName != pendingCommitRename->name()) {
                if (mRenameFunction) {
                    mRenameFunction(pendingCommitRename, pendingCommitName);
                }
                else {
                    pendingCommitRename->name() = pendingCommitName;
                }
            }
        }

        if (pendingStartRename) {
            startRename(pendingStartRename);
        }

        if (newSelectedId != UINT_NULL && newSelectedId < mDrawList->size()) {
            mDrawList->setSelectedObjectId(newSelectedId);
            if (mOnSelectionChanged)
                mOnSelectionChanged(newSelectedId);
        }

        if (visibilityChanged && mOnVisibilityChanged) {
            mOnVisibilityChanged();
        }

        if (pendingDelete) {
            if (mRename.target.lock() == pendingDelete) {
                mRename.reset();
            }
            if (mDeleteFunction) {
                mDeleteFunction(pendingDelete);
            }
            else {
                auto it = std::find(
                    mDrawList->begin(), mDrawList->end(), pendingDelete);
                if (it != mDrawList->end()) {
                    const uint idx = static_cast<uint>(
                        std::distance(mDrawList->begin(), it));
                    mDrawList->erase(idx);
                    if (!mDrawList->empty() &&
                        mDrawList->selectedObjectId() >= mDrawList->size()) {
                        mDrawList->setSelectedObjectId(mDrawList->size() - 1);
                    }
                }
            }
        }

        if (pendingCustomAction.first && pendingCustomAction.second) {
            pendingCustomAction.first(pendingCustomAction.second);
        }
    }
};

} // namespace vcl::imgui

#endif // VCL_IMGUI_GUI_DRAWABLE_OBJECT_VECTOR_PANEL_H
