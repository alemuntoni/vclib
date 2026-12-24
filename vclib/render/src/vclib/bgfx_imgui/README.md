# Dear ImGui bgfx Renderer Implementation

`imgui_impl_bgfx.cpp` adapts [`examples/common/imgui/imgui.cpp`](https://github.com/bkaradzic/bgfx/blob/aaa13c88f0bb70bdb51792972e4ba9c0ca33f46f/examples/common/imgui/imgui.cpp) from `bkaradzic/bgfx` (BSD 2-Clause license, commit `aaa13c88f`, via bgfx.cmake `v1.175.9677-624`, targeting Dear ImGui **1.93.1 WIP** / `19302` docking). See also the companion [header README](../../../include/vclib/bgfx_imgui/README.md).

## Modifications from upstream

- **Per-context backend state (multi-window support):** upstream stores a single global `static OcornutImguiContext s_ctx`. VCLib binds each `OcornutImguiContext` instance to the active ImGui context through `io.BackendRendererUserData` and exposes the standard `ImGui_ImplBgfx_Init`, `ImGui_ImplBgfx_Shutdown`, `ImGui_ImplBgfx_NewFrame(viewId)`, and `ImGui_ImplBgfx_RenderDrawData` API.
- **Shader and resource ownership:** shader programs (`ORCONUT_IMGUI` and `IMGUI_IMAGE`) are fetched from `vcl::Context::instance().programManager()` instead of using bgfx's embedded shader array, and are not destroyed by `destroy()`.
- **Shutdown safety:** `destroy()` checks `vcl::Context::isInitialized()` before releasing bgfx texture/uniform handles so ImGui drawers can be torn down safely even after `bgfx::shutdown()`.
- **Decoupled from bgfx example framework:** `USE_ENTRY` and `USE_LOCAL_STB` are disabled; custom `bx::AllocatorI`, bundled fonts, style setup, input handling (`beginFrame`/`endFrame`), ImGuizmo, and secondary viewport swap-chain/output color-space paths are commented out because VCLib manages contexts, input (GLFW/Qt), fonts, and views externally.
- **RGBA8 format for `ImTextureData` (`ImTextureStatus_WantCreate`):** upstream creates dynamic ImGui atlas textures with `bgfx::TextureFormat::BGRA8`, which works only for monochrome white font glyphs (`R == G == B`) and swaps red and blue channels for colored `ImTextureFormat_RGBA32` content (such as custom atlas icons). VCLib changes this to `bgfx::TextureFormat::RGBA8` (with `IM_ASSERT(texData->Format == ImTextureFormat_RGBA32)`), matching Dear ImGui's RGBA32 layout and the other official ImGui backends.
