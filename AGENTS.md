# Spacifly — Unreal Engine 5.8.4 Project Rules

## Source of Truth & Scope
- Always read `GDD.md` before designing or modifying any class. Never implement Parking Lot / out-of-scope systems (no combat, multiplayer, robot companion, or time-dilation mechanics in v0.1).
- Build in milestone order: **M1 (Flight & Cockpit)** → **M2 (Landing & Takeoff)** → **M3 (On-Foot Exploration)** → **M4 (Deceptive Planet)** → **M5 (Visual Pass)**.

## Agent Workflow (Mandatory)
1. **Plan First:** Before creating or editing files, list the exact C++ classes, Blueprints, and level actors you plan to touch and wait for approval on structural changes.
2. **Implement Cleanly:** Write modular, documented C++ (`Spacifly` module, `SPACIFLY_API` macro) and expose tuning variables to Blueprints.
3. **Verify Compilation:** Always build/compile after C++ edits and leave the project compiling with zero errors.
4. **Summarize & Teach:** End every task with a concise summary of modified files and a clear explanation of *why* the Unreal macros, components, or math work the way they do.

## C++ & Asset Naming Conventions
- **C++ Classes:** `A` for Actors/Pawns/Characters (`ASpaciflyShipPawn`), `U` for Components/DataAssets/Subsystems (`USpaciflyFlightComponent`, `USpaciflyPlanetData`), `F` for Structs (`FShipTelemetry`), `E` for Enums (`EShipFlightMode`).
- **Content Folder Layout:** Keep all custom game assets inside `Content/Spacifly/` separated into `Blueprints/`, `Data/`, `Input/`, `Levels/`, `Materials/`, `Meshes/`, `UI/`, and `Audio/`. Never dump new assets into the root `Content/` or starter template folders.
- **Asset Prefixes:**
  - `BP_` Blueprints (`BP_SpaciflyShip`, `BP_SpaciflyCharacter`)
  - `WBP_` Widget Blueprints (`WBP_CockpitHUD`, `WBP_SuitHUD`)
  - `DA_` Data Assets (`DA_Planet_Aurelia`, `DA_Planet_Goliath`)
  - `IA_` / `IMC_` Enhanced Input Actions & Mapping Contexts (`IA_Thrust`, `IMC_Flight`)
  - `SM_` / `SK_` Static & Skeletal Meshes
  - `M_` / `MI_` Materials & Material Instances
  - `T_` Textures (`_D` Diffuse, `_N` Normal, `_ORM` Occlusion/Roughness/Metallic)
  - `NS_` Niagara Systems, `SFX_` / `MUS_` Audio

## Performance & Safety Rules (60 FPS @ 1080p on RTX 4060 8GB)
- Avoid `Tick()` unless continuous per-frame physics/flight integration is required; use `FTimerHandle` and dynamic multicast delegates for suit O2, scanners, and HUD updates.
- Never call `GetAllActorsOfClass` or `LoadSynchronous` inside gameplay loops.
- Player-facing UI text must use `FText`.
- Inspect the live level via Unreal MCP (`http://127.0.0.1:8000/mcp`) before spawning actors.
