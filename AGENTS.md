# Spacifly — Unreal Engine 5.8 Project Rules

## Source of Truth
- Always read `GDD.md` before designing or modifying any class. Never implement features listed under **Out of scope** or **Parking Lot** (no combat, multiplayer, robot companion, or time-dilation systems in v0.1).
- Build strictly in milestone order: **M1 (Flight & Cockpit)** → **M2 (Landing & Takeoff)** → **M3 (On-Foot Exploration)** → **M4 (Deceptive Planet)** → **M5 (Visual Pass)**.

## Core Architecture
- Engine: Unreal Engine 5.8.4 (C++ & Blueprints hybrid, module `Spacifly`, API macro `SPACIFLY_API`).
- Modularity: Separate Ship Flight, Ship Systems (Power/Fuel/Gear/Life Support), Planet Data, Camera, and On-Foot Movement into independent `UActorComponent`, `UPrimaryDataAsset`, or `UWorldSubsystem` classes.
- Data-Driven Worlds: Planet gravity, atmosphere density, and hazard parameters must live in a `UPrimaryDataAsset` (`USpaciflyPlanetData`), never hard-coded.
- Player-facing UI text must use `FText`.

## High-FPS Performance Rules (60 FPS @ 1080p on RTX 4060 8GB)
- Avoid `Tick()` unless continuous per-frame physics/flight integration is strictly required; use timers, delegates, and event-driven triggers for ship systems, UI readouts, and scanners.
- Never call `GetAllActorsOfClass` or load assets synchronously (`LoadSynchronous`) during gameplay.
- Use Large World Coordinates (LWC) cleanly (double-precision `FVector` in UE 5.8) and keep scale consistent across orbital and planetary zones.

## MCP & Safety Workflow
- Inspect the live level and existing Blueprints via Unreal MCP (`http://127.0.0.1:8000/mcp`) before spawning duplicate actors or modifying hierarchy paths.
- After any C++ `.h` or `.cpp` edit, compile and verify zero errors before modifying Blueprints that depend on those classes.
