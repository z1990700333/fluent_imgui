# fluent_imgui Notices

fluent_imgui is an independent implementation of a Fluent Design inspired UI
layer for Dear ImGui. It does not include or copy source code, branding, logos,
or image assets from any commercial UI package.

fluent_imgui itself is distributed under the MIT License. The repository may
download third-party dependencies at configure/build time through CMake
FetchContent; those projects keep their own licenses and copyright notices.

## Third-party components

- Dear ImGui, fetched from https://github.com/ocornut/imgui at pinned commit
  `b61e56346a92cfcaf1f43a545ca37b0b32239654` (`v1.92.8-docking` peeled tag).
  Dear ImGui is licensed under the MIT License. The DX11 demo uses Dear ImGui's
  official Win32 and DX11 backend source files from that checkout.
- nlohmann/json, fetched from https://github.com/nlohmann/json at tag
  `v3.12.0`. nlohmann/json is licensed under the MIT License.
- Font Awesome Free is fetched for the DirectX 11 demo from
  https://github.com/FortAwesome/Font-Awesome at tag `6.7.2`; the repository
  itself does not commit Font Awesome font files. Font Awesome Free is available
  from https://fontawesome.com/ under the Font Awesome Free License terms
  published by Fonticons, Inc.

## Assets

- `docs/assets/demo-home.png` is a screenshot generated from this repository's
  DX11 demo.
- Local `visual_refs/` screenshots are intentionally ignored and are not part of
  the repository.
