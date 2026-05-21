# Changelog

All notable changes to fluent_imgui will be documented in this file.

The project follows Semantic Versioning.

## 0.1.0 - 2026-05-21

- Initial C++20 static library target `fluent_imgui::fluent_imgui`.
- Fluent-inspired theme, animation, layout, widget, toast, and settings modules.
- Windows DirectX 11 demo application.
- CMake, tests, MIT license, NOTICE, and CI workflow.
- Demo visual pass: Chinese/CJK font loading, Font Awesome icon font merging,
  borderless title bar, refined sidebar selection, and distinct panel surfaces.
- Reference-driven DX11 demo redraw for the 1280x720 ChapFluent screenshots,
  including custom title bar, sidebar, cards, rows, tabs, toggles, sliders,
  buttons, InfoBars, and color pages without leaking default ImGui controls.
- Local visual validation scripts for capture and image-difference reports.
- Fluent motion pass for public widgets and the DX11 demo, covering hover,
  press, selected, value, toast, tooltip, dialog, and page-transition feedback.
- Chinese documentation for FetchContent integration, API overview, and demo
  validation.
