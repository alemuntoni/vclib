// VCLib - Visual Computing Library
// Copyright (C) 2021-2027 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#include <vclib/imgui/input.h>

#include <catch2/catch_test_macros.hpp>

#include <set>

TEST_CASE("ImGui mouse button conversion")
{
    REQUIRE(vcl::imgui::fromImGui(ImGuiMouseButton_Left) == vcl::MouseButton::LEFT);
    REQUIRE(
        vcl::imgui::fromImGui(ImGuiMouseButton_Right) == vcl::MouseButton::RIGHT);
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

    // Every key in mappedImGuiKeys() must map to a valid vcl::Key::Enum, and
    // every valid vcl::Key::Enum (except UNKNOWN) must be reachable.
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

    // No modifier pressed -> NO_MODIFIER bit set exclusively.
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

    // Shift + Alt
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

    // Ctrl vs Super with platform-default ConfigMacOSXBehaviors
    io.KeyShift = false;
    io.KeyAlt   = false;
    io.KeyCtrl  = true;
    io.KeySuper = false;
    {
        const vcl::KeyModifiers mods = vcl::imgui::modifiersFromImGui(io);
        REQUIRE(mods[vcl::KeyModifier::CONTROL]);
        REQUIRE_FALSE(mods[vcl::KeyModifier::SUPER]);
    }

    // Toggling ConfigMacOSXBehaviors flips io.KeyCtrl / io.KeySuper meaning.
    io.ConfigMacOSXBehaviors = !io.ConfigMacOSXBehaviors;
    {
        const vcl::KeyModifiers mods = vcl::imgui::modifiersFromImGui(io);
        REQUIRE_FALSE(mods[vcl::KeyModifier::CONTROL]);
        REQUIRE(mods[vcl::KeyModifier::SUPER]);
    }

    ImGui::DestroyContext(ctx);
}
