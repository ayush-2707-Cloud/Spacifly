# Spacifly

Single-player hard sci-fi space flight and planetary exploration game built in Unreal Engine.

## Pinned Toolchain
- **Engine:** Unreal Engine `5.8.4` (Do not upgrade mid-milestone due to Experimental `ModelContextProtocol` plugin API changes)
- **Language:** C++20 / Blueprints hybrid (`Spacifly` module)
- **Compiler:** Visual Studio Build Tools 2026 (MSVC `v14.50`, Windows 11 SDK `10.0.26100`)
- **IDE & AI Bridge:** Antigravity IDE (`clangd` + `compile_commands.json`) connected via Unreal MCP (`http://127.0.0.1:8000/mcp`)
- **Target Spec:** 1080p @ 60 FPS on NVIDIA GeForce RTX 4060 Laptop GPU (8GB VRAM)
