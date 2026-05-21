# fluent_imgui

`fluent_imgui` is a C++20 widget layer for Dear ImGui with a restrained Fluent
Design inspired visual language. The library is backend-independent; the first
demo targets Windows and DirectX 11.

## Build

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 -DFLUENT_IMGUI_BUILD_DEMO=ON -DFLUENT_IMGUI_BUILD_TESTS=ON
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

Use a Visual Studio Developer PowerShell or the Visual Studio CMake generator on
Windows. The regular shell may not expose `cl.exe` on `PATH`.

## CMake options

- `FLUENT_IMGUI_BUILD_DEMO=ON`: builds the Windows DirectX 11 demo.
- `FLUENT_IMGUI_BUILD_TESTS=ON`: builds unit tests.
- `FLUENT_IMGUI_USE_SYSTEM_IMGUI=OFF`: uses the pinned bundled Dear ImGui
  source. Set to `ON` only when your toolchain provides an `imgui::imgui` or
  `imgui` CMake target.
- The demo fetches Font Awesome Free `6.7.2` and merges `fa-solid-900.ttf` into
  the ImGui atlas so sidebar/action icons do not render as missing glyphs.
- `FLUENT_IMGUI_INSTALL=OFF`: keeps install rules disabled by default while the
  bundled Dear ImGui dependency is managed through FetchContent.

## Version

The initial development version is `0.1.0`. Public headers expose the generated
`fluent_imgui/version.hpp`.
