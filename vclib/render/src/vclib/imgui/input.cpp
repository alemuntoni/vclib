// VCLib - Visual Computing Library
// Copyright (C) 2021-2027 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#include <vclib/imgui/input.h>

#include <array>

namespace vcl::imgui {

vcl::MouseButton::Enum fromImGui(ImGuiMouseButton button)
{
    switch (button) {
    case ImGuiMouseButton_Left: return vcl::MouseButton::LEFT;
    case ImGuiMouseButton_Right: return vcl::MouseButton::RIGHT;
    case ImGuiMouseButton_Middle: return vcl::MouseButton::MIDDLE;
    default: return vcl::MouseButton::NO_BUTTON;
    }
}

vcl::Key::Enum fromImGui(ImGuiKey key)
{
    switch (key) {
    case ImGuiKey_Space: return vcl::Key::SPACE;

    case ImGuiKey_0: return vcl::Key::_0;
    case ImGuiKey_1: return vcl::Key::_1;
    case ImGuiKey_2: return vcl::Key::_2;
    case ImGuiKey_3: return vcl::Key::_3;
    case ImGuiKey_4: return vcl::Key::_4;
    case ImGuiKey_5: return vcl::Key::_5;
    case ImGuiKey_6: return vcl::Key::_6;
    case ImGuiKey_7: return vcl::Key::_7;
    case ImGuiKey_8: return vcl::Key::_8;
    case ImGuiKey_9: return vcl::Key::_9;

    case ImGuiKey_A: return vcl::Key::A;
    case ImGuiKey_B: return vcl::Key::B;
    case ImGuiKey_C: return vcl::Key::C;
    case ImGuiKey_D: return vcl::Key::D;
    case ImGuiKey_E: return vcl::Key::E;
    case ImGuiKey_F: return vcl::Key::F;
    case ImGuiKey_G: return vcl::Key::G;
    case ImGuiKey_H: return vcl::Key::H;
    case ImGuiKey_I: return vcl::Key::I;
    case ImGuiKey_J: return vcl::Key::J;
    case ImGuiKey_K: return vcl::Key::K;
    case ImGuiKey_L: return vcl::Key::L;
    case ImGuiKey_M: return vcl::Key::M;
    case ImGuiKey_N: return vcl::Key::N;
    case ImGuiKey_O: return vcl::Key::O;
    case ImGuiKey_P: return vcl::Key::P;
    case ImGuiKey_Q: return vcl::Key::Q;
    case ImGuiKey_R: return vcl::Key::R;
    case ImGuiKey_S: return vcl::Key::S;
    case ImGuiKey_T: return vcl::Key::T;
    case ImGuiKey_U: return vcl::Key::U;
    case ImGuiKey_V: return vcl::Key::V;
    case ImGuiKey_W: return vcl::Key::W;
    case ImGuiKey_X: return vcl::Key::X;
    case ImGuiKey_Y: return vcl::Key::Y;
    case ImGuiKey_Z: return vcl::Key::Z;

    case ImGuiKey_Escape: return vcl::Key::ESCAPE;

    case ImGuiKey_LeftArrow: return vcl::Key::LEFT;
    case ImGuiKey_RightArrow: return vcl::Key::RIGHT;
    case ImGuiKey_UpArrow: return vcl::Key::UP;
    case ImGuiKey_DownArrow: return vcl::Key::DOWN;

    case ImGuiKey_LeftShift:
    case ImGuiKey_RightShift: return vcl::Key::SHIFT_KEY;
#if defined(__APPLE__)
    case ImGuiKey_LeftCtrl:
    case ImGuiKey_RightCtrl: return vcl::Key::SUPER_KEY;
    case ImGuiKey_LeftSuper:
    case ImGuiKey_RightSuper: return vcl::Key::CONTROL_KEY;
#else
    case ImGuiKey_LeftCtrl:
    case ImGuiKey_RightCtrl: return vcl::Key::CONTROL_KEY;
    case ImGuiKey_LeftSuper:
    case ImGuiKey_RightSuper: return vcl::Key::SUPER_KEY;
#endif
    case ImGuiKey_LeftAlt:
    case ImGuiKey_RightAlt: return vcl::Key::ALT_KEY;

    case ImGuiKey_CapsLock: return vcl::Key::CAPS_LOCK;
    case ImGuiKey_NumLock: return vcl::Key::NUM_LOCK;
    case ImGuiKey_ScrollLock: return vcl::Key::SCROLL_LOCK;

    case ImGuiKey_F1: return vcl::Key::F1;
    case ImGuiKey_F2: return vcl::Key::F2;
    case ImGuiKey_F3: return vcl::Key::F3;
    case ImGuiKey_F4: return vcl::Key::F4;
    case ImGuiKey_F5: return vcl::Key::F5;
    case ImGuiKey_F6: return vcl::Key::F6;
    case ImGuiKey_F7: return vcl::Key::F7;
    case ImGuiKey_F8: return vcl::Key::F8;
    case ImGuiKey_F9: return vcl::Key::F9;
    case ImGuiKey_F10: return vcl::Key::F10;
    case ImGuiKey_F11: return vcl::Key::F11;
    case ImGuiKey_F12: return vcl::Key::F12;

    case ImGuiKey_Keypad0: return vcl::Key::NP_0;
    case ImGuiKey_Keypad1: return vcl::Key::NP_1;
    case ImGuiKey_Keypad2: return vcl::Key::NP_2;
    case ImGuiKey_Keypad3: return vcl::Key::NP_3;
    case ImGuiKey_Keypad4: return vcl::Key::NP_4;
    case ImGuiKey_Keypad5: return vcl::Key::NP_5;
    case ImGuiKey_Keypad6: return vcl::Key::NP_6;
    case ImGuiKey_Keypad7: return vcl::Key::NP_7;
    case ImGuiKey_Keypad8: return vcl::Key::NP_8;
    case ImGuiKey_Keypad9: return vcl::Key::NP_9;

    default: return vcl::Key::UNKNOWN;
    }
}

vcl::KeyModifiers modifiersFromImGui(const ImGuiIO& io)
{
    vcl::KeyModifiers res;

    if (io.KeyShift)
        res[vcl::KeyModifier::SHIFT] = true;

    const bool swapCtrlSuper =
#if defined(__APPLE__)
        !io.ConfigMacOSXBehaviors;
#else
        io.ConfigMacOSXBehaviors;
#endif

    const bool ctrl  = swapCtrlSuper ? io.KeySuper : io.KeyCtrl;
    const bool super = swapCtrlSuper ? io.KeyCtrl : io.KeySuper;

    if (ctrl)
        res[vcl::KeyModifier::CONTROL] = true;
    if (super)
        res[vcl::KeyModifier::SUPER] = true;
    if (io.KeyAlt)
        res[vcl::KeyModifier::ALT] = true;

    if (res.none())
        res[vcl::KeyModifier::NO_MODIFIER] = true;

    return res;
}

std::span<const ImGuiKey> mappedImGuiKeys()
{
    static constexpr std::array<ImGuiKey, 75> KEYS = {
        ImGuiKey_Space,

        ImGuiKey_0,
        ImGuiKey_1,
        ImGuiKey_2,
        ImGuiKey_3,
        ImGuiKey_4,
        ImGuiKey_5,
        ImGuiKey_6,
        ImGuiKey_7,
        ImGuiKey_8,
        ImGuiKey_9,

        ImGuiKey_A,
        ImGuiKey_B,
        ImGuiKey_C,
        ImGuiKey_D,
        ImGuiKey_E,
        ImGuiKey_F,
        ImGuiKey_G,
        ImGuiKey_H,
        ImGuiKey_I,
        ImGuiKey_J,
        ImGuiKey_K,
        ImGuiKey_L,
        ImGuiKey_M,
        ImGuiKey_N,
        ImGuiKey_O,
        ImGuiKey_P,
        ImGuiKey_Q,
        ImGuiKey_R,
        ImGuiKey_S,
        ImGuiKey_T,
        ImGuiKey_U,
        ImGuiKey_V,
        ImGuiKey_W,
        ImGuiKey_X,
        ImGuiKey_Y,
        ImGuiKey_Z,

        ImGuiKey_Escape,

        ImGuiKey_LeftArrow,
        ImGuiKey_RightArrow,
        ImGuiKey_UpArrow,
        ImGuiKey_DownArrow,

        ImGuiKey_LeftShift,
        ImGuiKey_RightShift,
        ImGuiKey_LeftCtrl,
        ImGuiKey_RightCtrl,
        ImGuiKey_LeftSuper,
        ImGuiKey_RightSuper,
        ImGuiKey_LeftAlt,
        ImGuiKey_RightAlt,

        ImGuiKey_CapsLock,
        ImGuiKey_NumLock,
        ImGuiKey_ScrollLock,

        ImGuiKey_F1,
        ImGuiKey_F2,
        ImGuiKey_F3,
        ImGuiKey_F4,
        ImGuiKey_F5,
        ImGuiKey_F6,
        ImGuiKey_F7,
        ImGuiKey_F8,
        ImGuiKey_F9,
        ImGuiKey_F10,
        ImGuiKey_F11,
        ImGuiKey_F12,

        ImGuiKey_Keypad0,
        ImGuiKey_Keypad1,
        ImGuiKey_Keypad2,
        ImGuiKey_Keypad3,
        ImGuiKey_Keypad4,
        ImGuiKey_Keypad5,
        ImGuiKey_Keypad6,
        ImGuiKey_Keypad7,
        ImGuiKey_Keypad8,
        ImGuiKey_Keypad9,
    };
    return KEYS;
}

} // namespace vcl::imgui
