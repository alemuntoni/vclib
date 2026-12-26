// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_IMGUI_GUI_SETTINGS_DIALOG_SHORTCUT_BUTTON_H
#define VCL_IMGUI_GUI_SETTINGS_DIALOG_SHORTCUT_BUTTON_H

#include "../../style.h"

#include <vclib/render/input/abstract_input_action_map.h>
#include <vclib/render/input/input.h>

#include <imgui/imgui.h>

#include <cmath>
#include <string>
#include <utility>

namespace vcl::imgui {

/**
 * @brief Interactive ImGui shortcut capture widget supporting keyboard keys,
 * mouse buttons (with modifiers and optional double-click), and scroll axes.
 *
 * Produces canonical VCLib binding strings via `vcl::toString(...)` matching
 * `vcl::qt::ShortcutButton` and `vcl::InputActionMap::setBindings(...)`.
 */
class ShortcutButton
{
    bool mListening         = false;
    bool mSkipCaptureFrame  = false;
    bool mPendingMousePopup = false;
    bool mDoubleClickMode   = false;

public:
    enum class Result { NONE, CAPTURED, CANCELLED };

    ShortcutButton() = default;

    /// Returns `true` while actively waiting for user input.
    bool isListening() const { return mListening; }

    /**
     * @brief Enters capture mode for @p expectedType.
     *
     * For `KEY` and `SCROLL_AXIS`, input is captured directly while the button
     * is highlighted. For `MOUSE_BUTTON`, a compact capture popup opens on the
     * next draw so Left/Right/Middle clicks and Double-Click can be captured
     * unambiguously on both continuous (GLFW) and event-driven (Qt) hosts.
     */
    void startListening(vcl::AbstractInputActionMap::InputType expectedType)
    {
        mListening        = true;
        mSkipCaptureFrame = true;
        mDoubleClickMode  = false;
        mPendingMousePopup =
            (expectedType == vcl::AbstractInputActionMap::InputType::MOUSE_BUTTON);
    }

    /// Cancels an active capture session without emitting a value.
    void cancelListening()
    {
        mListening         = false;
        mSkipCaptureFrame  = false;
        mPendingMousePopup = false;
    }

    /**
     * @brief Draws the shortcut button and (when listening) processes input
     * capture for @p expectedType.
     *
     * @param[in] id: Unique ImGui widget ID (e.g. `"##ShortcutBtn"`).
     * @param[in] currentText: Current shortcut label (e.g. `"Ctrl+S"`).
     * @param[in] expectedType: Input family accepted by the owning action map.
     * @param[out] outCaptured: Receives the captured canonical shortcut string
     * when `Result::CAPTURED` is returned.
     * @return `Result::CAPTURED`, `Result::CANCELLED`, or `Result::NONE`.
     */
    Result draw(
        const char*                            id,
        const std::string&                     currentText,
        vcl::AbstractInputActionMap::InputType expectedType,
        std::string&                           outCaptured)
    {
        using InputType = vcl::AbstractInputActionMap::InputType;

        const bool isKeyOrScroll =
            (expectedType == InputType::KEY ||
             expectedType == InputType::SCROLL_AXIS);

        std::string label;
        if (mListening) {
            if (expectedType == InputType::SCROLL_AXIS) {
                label = "Scroll wheel...";
            }
            else if (expectedType == InputType::MOUSE_BUTTON) {
                label = "Click mouse...";
            }
            else {
                label = "Press any key...";
            }
        }
        else {
            label = currentText.empty() ? "None" : currentText;
        }
        label += id;

        if (mListening) {
            const ImVec4 activeCol =
                ImGui::GetStyleColorVec4(ImGuiCol_ButtonActive);
            ImGui::PushStyleColor(ImGuiCol_Button, activeCol);
            ImGui::PushStyleColor(ImGuiCol_ButtonHovered, activeCol);
        }

        const bool clicked = ImGui::Button(label.c_str());

        if (mListening) {
            ImGui::PopStyleColor(2);
        }

        const bool hovered = ImGui::IsItemHovered();

        if (!mListening && clicked) {
            startListening(expectedType);
        }

        if (!mListening) {
            return Result::NONE;
        }

        // Mouse bindings use a compact capture popup to cleanly capture
        // Left/Right/Middle clicks + modifiers + optional Double Click.
        if (expectedType == InputType::MOUSE_BUTTON) {
            return drawMouseCapturePopup(id, outCaptured);
        }

        // Skip capture on the exact frame the user clicked to start listening.
        if (mSkipCaptureFrame) {
            mSkipCaptureFrame = false;
            return Result::NONE;
        }

        if (isKeyOrScroll) {
            ImGui::SetNextFrameWantCaptureKeyboard(true);

            // Clicking anywhere outside the button cancels capture.
            if (!hovered && (ImGui::IsMouseClicked(ImGuiMouseButton_Left) ||
                             ImGui::IsMouseClicked(ImGuiMouseButton_Right) ||
                             ImGui::IsMouseClicked(ImGuiMouseButton_Middle))) {
                cancelListening();
                return Result::CANCELLED;
            }

            if (expectedType == InputType::KEY) {
                return captureKey(outCaptured);
            }
            if (expectedType == InputType::SCROLL_AXIS) {
                return captureScroll(outCaptured);
            }
        }

        return Result::NONE;
    }

    /**
     * @brief Converts the current ImGui modifier state into `vcl::KeyModifiers`.
     */
    static vcl::KeyModifiers currentModifiers()
    {
        const ImGuiIO&    io = ImGui::GetIO();
        vcl::KeyModifiers mods;
        if (io.KeyCtrl)
            mods[vcl::KeyModifier::CONTROL] = true;
        if (io.KeyAlt)
            mods[vcl::KeyModifier::ALT] = true;
        if (io.KeyShift)
            mods[vcl::KeyModifier::SHIFT] = true;
        if (io.KeySuper)
            mods[vcl::KeyModifier::SUPER] = true;
        if (mods.none())
            mods[vcl::KeyModifier::NO_MODIFIER] = true;
        return mods;
    }

    /**
     * @brief Maps an `ImGuiKey` to the corresponding `vcl::Key::Enum` (or
     * `vcl::Key::UNKNOWN` if unmapped / modifier-only).
     */
    static vcl::Key::Enum fromImGuiKey(ImGuiKey key)
    {
        if (key >= ImGuiKey_A && key <= ImGuiKey_Z) {
            return static_cast<vcl::Key::Enum>(
                vcl::Key::A + (key - ImGuiKey_A));
        }
        if (key >= ImGuiKey_0 && key <= ImGuiKey_9) {
            return static_cast<vcl::Key::Enum>(
                vcl::Key::_0 + (key - ImGuiKey_0));
        }
        if (key >= ImGuiKey_F1 && key <= ImGuiKey_F12) {
            return static_cast<vcl::Key::Enum>(
                vcl::Key::F1 + (key - ImGuiKey_F1));
        }
        if (key >= ImGuiKey_Keypad0 && key <= ImGuiKey_Keypad9) {
            return static_cast<vcl::Key::Enum>(
                vcl::Key::NP_0 + (key - ImGuiKey_Keypad0));
        }

        switch (key) {
        case ImGuiKey_Space: return vcl::Key::SPACE;
        case ImGuiKey_Escape: return vcl::Key::ESCAPE;
        case ImGuiKey_LeftArrow: return vcl::Key::LEFT;
        case ImGuiKey_UpArrow: return vcl::Key::UP;
        case ImGuiKey_RightArrow: return vcl::Key::RIGHT;
        case ImGuiKey_DownArrow: return vcl::Key::DOWN;
        case ImGuiKey_CapsLock: return vcl::Key::CAPS_LOCK;
        case ImGuiKey_NumLock: return vcl::Key::NUM_LOCK;
        case ImGuiKey_ScrollLock: return vcl::Key::SCROLL_LOCK;
        default: return vcl::Key::UNKNOWN;
        }
    }

private:
    Result captureKey(std::string& outCaptured)
    {
        // Scan all named keys supported by vcl::Key::Enum.
        static constexpr ImGuiKey CANDIDATE_KEYS[] = {
            ImGuiKey_Space,      ImGuiKey_Escape,     ImGuiKey_LeftArrow,
            ImGuiKey_UpArrow,    ImGuiKey_RightArrow, ImGuiKey_DownArrow,
            ImGuiKey_CapsLock,   ImGuiKey_NumLock,    ImGuiKey_ScrollLock,
            ImGuiKey_0,          ImGuiKey_1,          ImGuiKey_2,
            ImGuiKey_3,          ImGuiKey_4,          ImGuiKey_5,
            ImGuiKey_6,          ImGuiKey_7,          ImGuiKey_8,
            ImGuiKey_9,          ImGuiKey_A,          ImGuiKey_B,
            ImGuiKey_C,          ImGuiKey_D,          ImGuiKey_E,
            ImGuiKey_F,          ImGuiKey_G,          ImGuiKey_H,
            ImGuiKey_I,          ImGuiKey_J,          ImGuiKey_K,
            ImGuiKey_L,          ImGuiKey_M,          ImGuiKey_N,
            ImGuiKey_O,          ImGuiKey_P,          ImGuiKey_Q,
            ImGuiKey_R,          ImGuiKey_S,          ImGuiKey_T,
            ImGuiKey_U,          ImGuiKey_V,          ImGuiKey_W,
            ImGuiKey_X,          ImGuiKey_Y,          ImGuiKey_Z,
            ImGuiKey_F1,         ImGuiKey_F2,         ImGuiKey_F3,
            ImGuiKey_F4,         ImGuiKey_F5,         ImGuiKey_F6,
            ImGuiKey_F7,         ImGuiKey_F8,         ImGuiKey_F9,
            ImGuiKey_F10,        ImGuiKey_F11,        ImGuiKey_F12,
            ImGuiKey_Keypad0,    ImGuiKey_Keypad1,    ImGuiKey_Keypad2,
            ImGuiKey_Keypad3,    ImGuiKey_Keypad4,    ImGuiKey_Keypad5,
            ImGuiKey_Keypad6,    ImGuiKey_Keypad7,    ImGuiKey_Keypad8,
            ImGuiKey_Keypad9,
        };

        for (const ImGuiKey key : CANDIDATE_KEYS) {
            if (ImGui::IsKeyPressed(key, /*repeat=*/false)) {
                const vcl::Key::Enum vclKey = fromImGuiKey(key);
                if (vclKey != vcl::Key::UNKNOWN) {
                    outCaptured =
                        vcl::toString(std::make_pair(vclKey, currentModifiers()));
                    cancelListening();
                    return Result::CAPTURED;
                }
            }
        }

        return Result::NONE;
    }

    Result captureScroll(std::string& outCaptured)
    {
        const ImGuiIO& io = ImGui::GetIO();
        if (std::abs(io.MouseWheel) > 0.0f || std::abs(io.MouseWheelH) > 0.0f) {
            const vcl::ScrollAxis::Enum axis =
                (std::abs(io.MouseWheelH) > std::abs(io.MouseWheel)) ?
                    vcl::ScrollAxis::HORIZONTAL :
                    vcl::ScrollAxis::VERTICAL;
            outCaptured =
                vcl::toString(std::make_pair(axis, currentModifiers()));
            cancelListening();
            return Result::CAPTURED;
        }
        return Result::NONE;
    }

    Result drawMouseCapturePopup(const char* id, std::string& outCaptured)
    {
        const std::string popupId = std::string("##MouseCapturePopup") + id;

        if (mPendingMousePopup) {
            ImGui::OpenPopup(popupId.c_str());
            mPendingMousePopup = false;
        }

        if (!ImGui::BeginPopup(popupId.c_str())) {
            // Popup was dismissed by clicking outside or pressing Escape.
            cancelListening();
            return Result::CANCELLED;
        }

        ImGui::TextUnformatted("Capture Mouse Binding");
        ImGui::Separator();

        ImGui::Checkbox("Double Click", &mDoubleClickMode);

        ImGui::Spacing();
        const ImVec2 padSize = scaled(ImVec2(220.0f, 52.0f));
        ImGui::Button(
            "Click here\n(Left / Middle / Right + Modifiers)", padSize);
        const bool padHovered = ImGui::IsItemHovered();

        Result res = Result::NONE;
        if (padHovered && !mSkipCaptureFrame) {
            vcl::MouseButton::Enum capturedBtn = vcl::MouseButton::NO_BUTTON;
            if (ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
                capturedBtn = vcl::MouseButton::LEFT;
            }
            else if (ImGui::IsMouseClicked(ImGuiMouseButton_Right)) {
                capturedBtn = vcl::MouseButton::RIGHT;
            }
            else if (ImGui::IsMouseClicked(ImGuiMouseButton_Middle)) {
                capturedBtn = vcl::MouseButton::MIDDLE;
            }

            if (capturedBtn != vcl::MouseButton::NO_BUTTON) {
                const vcl::MouseInput input {
                    capturedBtn, currentModifiers(), mDoubleClickMode};
                outCaptured = vcl::toString(input);
                cancelListening();
                ImGui::CloseCurrentPopup();
                res = Result::CAPTURED;
            }
        }

        if (mSkipCaptureFrame) {
            mSkipCaptureFrame = false;
        }

        ImGui::Spacing();
        if (res == Result::NONE && ImGui::Button("Cancel")) {
            cancelListening();
            ImGui::CloseCurrentPopup();
            res = Result::CANCELLED;
        }

        ImGui::EndPopup();
        return res;
    }
};

} // namespace vcl::imgui

#endif // VCL_IMGUI_GUI_SETTINGS_DIALOG_SHORTCUT_BUTTON_H
