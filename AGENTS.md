# Spacifly — Unreal Engine 5.8 Project Rules

## Core Architecture
- Engine: Unreal Engine 5.8 (C++ & Blueprints hybrid, module `Spacifly`, API macro `SPACIFLY_API`).
- Keep systems strictly modular: separate Movement, Flight/Combat, Camera, UI, and Story/Dialogue into independent `UActorComponent` or `UGameInstanceSubsystem` / `UWorldSubsystem` classes. Never create monolithic Character or Pawn classes.
- Expose C++ properties and functions to Blueprints using `UPROPERTY(EditAnywhere, BlueprintReadWrite)` and `UFUNCTION(BlueprintCallable)` so visual iteration stays fast.

## High-FPS Performance Rules (Strict)
- Never enable `PrimaryActorTick.bCanEverTick = true` unless continuous per-frame interpolation is strictly required; prefer timers, delegates, and event-driven triggers.
- Never call `GetAllActorsOfClass` or load assets synchronously (`LoadSynchronous`) inside `Tick()` or combat/flight loops.
- Use object pooling or Niagara systems for repeated projectiles, thrusters, impacts, and VFX.

## MCP & Safety Workflow
- Always inspect the live level and existing Blueprints via Unreal MCP (`http://127.0.0.1:8000/mcp`) before spawning duplicate actors or modifying hierarchy paths.
- After any C++ `.h` or `.cpp` edit, trigger a compile and verify zero errors before modifying Blueprints that depend on those C++ classes.
