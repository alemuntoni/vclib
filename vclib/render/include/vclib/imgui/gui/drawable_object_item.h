// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_IMGUI_GUI_DRAWABLE_OBJECT_ITEM_H
#define VCL_IMGUI_GUI_DRAWABLE_OBJECT_ITEM_H

#include "../icons.h"
#include "../imgui_helpers.h"

#include <vclib/render/drawable/abstract_drawable_mesh.h>

#include <imgui/imgui.h>

#include <cfloat>
#include <cstdio>
#include <functional>
#include <memory>
#include <string>

namespace vcl::imgui {

/**
 * @brief Renders a single `vcl::DrawableObject` entry (and its expandable
 * `Mesh Info`, `Transform Matrix`, and `Materials` sub-tree when it is an
 * `AbstractDrawableMesh`) inside a 3-column ImGui table (`Name`, `Value`,
 * `Icon`).
 *
 * This is the ImGui counterpart of `vcl::qt::DrawableObjectItem`.
 */
class DrawableObjectItem
{
public:
    using IconFunction = std::function<IconBadge(const vcl::DrawableObject&)>;

    /**
     * @brief Active inline-rename state passed when this row is currently being
     * renamed.
     */
    struct RenameContext
    {
        std::string& buffer;
        bool&        focusNextFrame;
        bool&        wasActive;
    };

    struct DrawResult
    {
        bool selected          = false;
        bool visibilityToggled = false;
        bool isolateVisibility = false;
        bool renameRequested   = false;
        bool renameCommitted   = false;
        bool renameCancelled   = false;
    };

    /**
     * @brief Draws the top-level row and (if expanded) child property rows for
     * @p obj inside an active 3-column ImGui table.
     *
     * @param[in] obj: The drawable object to render (must be non-null).
     * @param[in] isSelected: Whether this top-level row is currently selected.
     * @param[in] iconFunction: Optional callback returning an `IconBadge` for
     * column 2.
     * @param[in] renameCtx: Non-null only while this row is in inline-rename
     * mode.
     * @param[in] contextMenuDrawer: Optional callback invoked inside the
     * right-click context menu popup for this top-level row.
     * @return Interaction result (selection, visibility toggle, Ctrl+Click
     * isolation, rename commit/cancel).
     */
    static DrawResult draw(
        const std::shared_ptr<vcl::DrawableObject>& obj,
        bool                                        isSelected,
        const IconFunction&                         iconFunction = nullptr,
        RenameContext*                              renameCtx    = nullptr,
        const std::function<void()>&                contextMenuDrawer = nullptr)
    {
        DrawResult result;
        if (!obj)
            return result;

        auto mesh = std::dynamic_pointer_cast<vcl::AbstractDrawableMesh>(obj);

        // Key the ImGui ID stack by object pointer so expanded/collapsed
        // states survive insertions, deletions, and reordering.
        ImGui::PushID(obj.get());

        ImGui::TableNextRow();
        ImGui::TableSetColumnIndex(0);

        ImGuiTreeNodeFlags nodeFlags =
            ImGuiTreeNodeFlags_SpanAllColumns | ImGuiTreeNodeFlags_OpenOnArrow |
            ImGuiTreeNodeFlags_FramePadding | ImGuiTreeNodeFlags_AllowOverlap;

        if (isSelected)
            nodeFlags |= ImGuiTreeNodeFlags_Selected;
        if (!mesh)
            nodeFlags |=
                ImGuiTreeNodeFlags_Leaf | ImGuiTreeNodeFlags_NoTreePushOnOpen;

        const bool nodeOpen        = ImGui::TreeNodeEx("##ObjNode", nodeFlags);
        const bool nodeToggledOpen = ImGui::IsItemToggledOpen();
        const bool nodeClicked =
            ImGui::IsItemClicked(ImGuiMouseButton_Left) && !nodeToggledOpen;
        const bool nodeDoubleClicked =
            ImGui::IsItemHovered() &&
            ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left) &&
            !nodeToggledOpen;
        const bool nodeHovered =
            ImGui::IsItemHovered(ImGuiHoveredFlags_ForTooltip);

        if (contextMenuDrawer &&
            ImGui::BeginPopupContextItem("##RowContextMenu")) {
            contextMenuDrawer();
            ImGui::EndPopup();
        }

        ImGui::SameLine(0.0f, 0.0f);

        bool       visible    = obj->isVisible();
        const bool cbClicked  = ImGui::Checkbox("##Visible", &visible);
        const bool cbHovered  = ImGui::IsItemHovered();
        const bool cbCtrlHeld = ImGui::GetIO().KeyCtrl;

        if (cbClicked) {
            if (cbCtrlHeld) {
                result.isolateVisibility = true;
            }
            else {
                obj->setVisibility(visible);
                result.visibilityToggled = true;
            }
        }

        ImGui::SameLine();

        bool inputHovered = false;
        if (renameCtx) {
            ImGui::SetNextItemWidth(-FLT_MIN);
            if (renameCtx->focusNextFrame) {
                ImGui::SetKeyboardFocusHere();
                renameCtx->focusNextFrame = false;
                renameCtx->wasActive      = false;
            }

            char buf[256];
            std::snprintf(buf, sizeof(buf), "%s", renameCtx->buffer.c_str());

            const bool enterPressed = ImGui::InputText(
                "##RenameInput",
                buf,
                sizeof(buf),
                ImGuiInputTextFlags_EnterReturnsTrue |
                    ImGuiInputTextFlags_AutoSelectAll);
            renameCtx->buffer = buf;

            inputHovered        = ImGui::IsItemHovered();
            const bool isActive = ImGui::IsItemActive();
            if (isActive) {
                renameCtx->wasActive = true;
            }

            if (enterPressed) {
                result.renameCommitted = true;
            }
            else if (ImGui::IsKeyPressed(ImGuiKey_Escape)) {
                result.renameCancelled = true;
            }
            else if (renameCtx->wasActive && !isActive) {
                // Lost focus / clicked outside after editing -> commit
                result.renameCommitted = true;
            }
        }
        else {
            ImGui::AlignTextToFramePadding();
            ImGui::TextUnformatted(obj->name().c_str());
        }

        if (nodeClicked && !cbClicked && !cbHovered && !inputHovered) {
            result.selected = true;
        }

        // Column 1 is empty on the top-level object row (used by child rows).
        ImGui::TableSetColumnIndex(1);

        // Column 2: customizable icon badge + tooltip.
        bool badgeHovered = false;
        if (iconFunction) {
            ImGui::TableSetColumnIndex(2);
            const IconBadge badge = iconFunction(*obj);
            if (!badge.isEmpty()) {
                const float iconSize = 16.0f;
                const float rowH     = ImGui::GetFrameHeight();
                const float drawH    = scaled(iconSize);
                if (badge.kind != IconBadge::Kind::GLYPH && rowH > drawH) {
                    ImGui::SetCursorPosY(
                        ImGui::GetCursorPosY() + (rowH - drawH) * 0.5f);
                }
                else if (badge.kind == IconBadge::Kind::GLYPH) {
                    ImGui::AlignTextToFramePadding();
                }
                ImGui::DrawIconBadge(badge, iconSize);
                badgeHovered = ImGui::IsItemHovered();
            }
        }

        if (!renameCtx && nodeDoubleClicked && !cbClicked && !cbHovered &&
            !badgeHovered) {
            result.renameRequested = true;
        }

        if (nodeHovered && !cbHovered && !inputHovered && !badgeHovered &&
            !obj->info().empty()) {
            ImGui::BeginTooltip();
            ImGui::TextUnformatted(obj->info().c_str());
            ImGui::EndTooltip();
        }

        if (mesh && nodeOpen) {
            drawMeshInfoItem(*mesh);
            drawTransformMatrixItem(*mesh);
            drawMaterialsItem(*mesh);
            ImGui::TreePop();
        }

        ImGui::PopID();
        return result;
    }

private:
    static constexpr ImGuiTreeNodeFlags CHILD_GROUP_FLAGS =
        ImGuiTreeNodeFlags_SpanAllColumns | ImGuiTreeNodeFlags_NoAutoOpenOnLog;

    static constexpr ImGuiTreeNodeFlags CHILD_LEAF_FLAGS =
        ImGuiTreeNodeFlags_Leaf | ImGuiTreeNodeFlags_NoTreePushOnOpen |
        ImGuiTreeNodeFlags_SpanAllColumns;

    static std::string formatCount(uint count)
    {
        std::string s = std::to_string(count);
        for (int pos = static_cast<int>(s.size()) - 3; pos > 0; pos -= 3) {
            s.insert(static_cast<std::size_t>(pos), ",");
        }
        return s;
    }

    static std::string formatElementCount(uint count, uint selectedCount)
    {
        if (selectedCount == 0) {
            return formatCount(count);
        }
        return formatCount(count) + " (" + formatCount(selectedCount) +
               " selected)";
    }

    static void drawLeafRow(const char* label, const std::string& value)
    {
        ImGui::TableNextRow();
        ImGui::TableSetColumnIndex(0);
        ImGui::TreeNodeEx(label, CHILD_LEAF_FLAGS);
        ImGui::TableSetColumnIndex(1);
        ImGui::TextUnformatted(value.c_str());
    }

    static void drawMeshInfoItem(const vcl::AbstractDrawableMesh& mesh)
    {
        ImGui::TableNextRow();
        ImGui::TableSetColumnIndex(0);
        if (ImGui::TreeNodeEx("Mesh Info", CHILD_GROUP_FLAGS)) {
            const auto& mp = mesh.meshProvider();

            drawLeafRow(
                "# Vertices",
                formatElementCount(mp.vertexCount(), mp.selectedVertexCount()));

            if (mp.faceCount() > 0) {
                drawLeafRow(
                    "# Faces",
                    formatElementCount(mp.faceCount(), mp.selectedFaceCount()));
            }

            if (mp.edgeCount() > 0) {
                drawLeafRow(
                    "# Edges",
                    formatElementCount(mp.edgeCount(), mp.selectedEdgeCount()));
            }

            ImGui::TreePop();
        }
    }

    static void drawTransformMatrixItem(const vcl::AbstractDrawableMesh& mesh)
    {
        ImGui::TableNextRow();
        ImGui::TableSetColumnIndex(0);
        if (ImGui::TreeNodeEx("Transform Matrix", CHILD_GROUP_FLAGS)) {
            const auto& m = mesh.meshProvider().transformMatrix();
            for (int r = 0; r < 4; ++r) {
                ImGui::TableNextRow();
                ImGui::TableSetColumnIndex(0);
                ImGui::PushID(r);
                ImGui::TreeNodeEx("##MatRow", CHILD_LEAF_FLAGS);
                ImGui::TableSetColumnIndex(1);

                char buf[128];
                std::snprintf(
                    buf,
                    sizeof(buf),
                    "%.3f   %.3f   %.3f   %.3f",
                    static_cast<double>(m(r, 0)),
                    static_cast<double>(m(r, 1)),
                    static_cast<double>(m(r, 2)),
                    static_cast<double>(m(r, 3)));
                ImGui::TextUnformatted(buf);
                ImGui::PopID();
            }
            ImGui::TreePop();
        }
    }

    static void drawMaterialsItem(const vcl::AbstractDrawableMesh& mesh)
    {
        const auto& materials = mesh.meshProvider().materials();
        if (materials.empty())
            return;

        ImGui::TableNextRow();
        ImGui::TableSetColumnIndex(0);
        if (ImGui::TreeNodeEx("Materials", CHILD_GROUP_FLAGS)) {
            uint i = 0;
            for (const auto& material : materials) {
                ImGui::TableNextRow();
                ImGui::TableSetColumnIndex(0);
                ImGui::PushID(static_cast<int>(i));

                const std::string idxLabel = std::to_string(i);
                const bool        matOpen =
                    ImGui::TreeNodeEx(idxLabel.c_str(), CHILD_GROUP_FLAGS);

                ImGui::TableSetColumnIndex(1);
                std::string name = material.name();
                if (name.empty()) {
                    name = "material_" + std::to_string(i);
                }
                ImGui::TextUnformatted(name.c_str());

                if (matOpen) {
                    drawMaterialData(mesh, material);
                    ImGui::TreePop();
                }

                ImGui::PopID();
                ++i;
            }
            ImGui::TreePop();
        }
    }

    static void drawMaterialData(
        const vcl::AbstractDrawableMesh& mesh,
        const vcl::Material&             material)
    {
        using enum vcl::Material::TextureType;

        // Base Color (with swatch + RGBA tuple)
        {
            const vcl::Color bc = material.baseColor();
            ImGui::TableNextRow();
            ImGui::TableSetColumnIndex(0);
            ImGui::TreeNodeEx("Base Color", CHILD_LEAF_FLAGS);
            ImGui::TableSetColumnIndex(1);

            const ImVec4 col(bc.redF(), bc.greenF(), bc.blueF(), bc.alphaF());
            const float  swatchSz = ImGui::GetTextLineHeight();
            ImGui::ColorButton(
                "##BaseColorSwatch",
                col,
                ImGuiColorEditFlags_NoTooltip | ImGuiColorEditFlags_NoPicker,
                ImVec2(swatchSz, swatchSz));
            ImGui::SameLine();
            ImGui::Text(
                "(%u, %u, %u, %u)",
                static_cast<uint>(bc.red()),
                static_cast<uint>(bc.green()),
                static_cast<uint>(bc.blue()),
                static_cast<uint>(bc.alpha()));
        }

        // Metallic & Roughness
        {
            char buf[32];
            std::snprintf(
                buf,
                sizeof(buf),
                "%.3f",
                static_cast<double>(material.metallic()));
            drawLeafRow("Metallic", buf);

            std::snprintf(
                buf,
                sizeof(buf),
                "%.3f",
                static_cast<double>(material.roughness()));
            drawLeafRow("Roughness", buf);
        }

        // Emissive Color
        if (material.emissiveColor() != vcl::Color::Black) {
            const vcl::Color ec = material.emissiveColor();
            ImGui::TableNextRow();
            ImGui::TableSetColumnIndex(0);
            ImGui::TreeNodeEx("Emissive Color", CHILD_LEAF_FLAGS);
            ImGui::TableSetColumnIndex(1);

            const ImVec4 col(ec.redF(), ec.greenF(), ec.blueF(), 1.0f);
            const float  swatchSz = ImGui::GetTextLineHeight();
            ImGui::ColorButton(
                "##EmissiveSwatch",
                col,
                ImGuiColorEditFlags_NoTooltip | ImGuiColorEditFlags_NoPicker |
                    ImGuiColorEditFlags_NoAlpha,
                ImVec2(swatchSz, swatchSz));
            ImGui::SameLine();
            ImGui::Text(
                "(%u, %u, %u)",
                static_cast<uint>(ec.red()),
                static_cast<uint>(ec.green()),
                static_cast<uint>(ec.blue()));
        }

        // Alpha Mode
        if (material.alphaMode() != vcl::Material::AlphaMode::ALPHA_OPAQUE) {
            const char* alphaModeStr = "OPAQUE";
            switch (material.alphaMode()) {
            case vcl::Material::AlphaMode::ALPHA_OPAQUE:
                alphaModeStr = "OPAQUE";
                break;
            case vcl::Material::AlphaMode::ALPHA_MASK:
                alphaModeStr = "MASK";
                break;
            case vcl::Material::AlphaMode::ALPHA_BLEND:
                alphaModeStr = "BLEND";
                break;
            }
            drawLeafRow("Alpha Mode", alphaModeStr);
        }

        // Alpha Cutoff
        if (material.alphaMode() == vcl::Material::AlphaMode::ALPHA_MASK) {
            char buf[32];
            std::snprintf(
                buf,
                sizeof(buf),
                "%.3f",
                static_cast<double>(material.alphaCutoff()));
            drawLeafRow("Alpha Cutoff", buf);
        }

        // Textures
        auto drawTextureRow = [&](const vcl::TextureDescriptor& txt,
                                  const char*                   txtName) {
            if (txt.isNull())
                return;

            std::string text  = txt.path();
            const auto& image = mesh.meshProvider().textureImage(txt.path());
            text += " (";
            if (image.isNull()) {
                text += "not loaded";
            }
            else {
                text += std::to_string(image.width()) + " x " +
                        std::to_string(image.height());
            }
            text += ")";
            drawLeafRow(txtName, text);
        };

        drawTextureRow(
            material.textureDescriptor(BASE_COLOR), "Base Color Texture");
        drawTextureRow(
            material.textureDescriptor(METALLIC_ROUGHNESS),
            "Metallic Roughness Texture");
        drawTextureRow(material.textureDescriptor(NORMAL), "Normal Texture");
        drawTextureRow(
            material.textureDescriptor(OCCLUSION), "Occlusion Texture");
        drawTextureRow(
            material.textureDescriptor(EMISSIVE), "Emissive Texture");

        // Double Sided
        if (material.doubleSided()) {
            drawLeafRow("Double Sided", "True");
        }
    }
};

} // namespace vcl::imgui

#endif // VCL_IMGUI_GUI_DRAWABLE_OBJECT_ITEM_H
