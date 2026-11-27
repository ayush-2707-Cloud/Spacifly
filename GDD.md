# SPACIFLY: Game Design Document (v0.2)

Keep this file in the repo root next to AGENTS.md. Every system, class and agent prompt should trace back to something written here.

## 1. Pitch

Earth is dying and can no longer sustain life. You are the pilot of a spacecraft sent to find a new home. Fly between worlds, land on them, explore on foot, and decide which ones are truly safe to stay on. Some planets look calm and welcoming until you set down, and the ones that can be lived on for a long time are rare.

**Genre:** Single-player space flight and planetary exploration with survival elements.
**Platform:** Windows PC, target 60 FPS at 1080p on an RTX 4060 laptop GPU (8GB VRAM).
**Engine:** Unreal Engine 5.8.4, C++ with Blueprints.

## 2. Pillars

1. **A ship that feels real.** Flight, thrusters, fuel and cockpit systems behave close to real spaceflight: momentum persists, nothing stops without a counter-burn, and the player operates real-feeling systems (power, thrusters, landing gear, fuel, life support) rather than just steering. Realistic enough to feel earned, simplified enough to be playable.
2. **Gravity and weight matter.** Landing and takeoff are real challenges. Each planet has its own gravity and atmosphere, which change how the ship handles, how much fuel you need to leave, and how the player moves on foot.
3. **Planets are not what they seem.** Every world has a surface impression and a hidden truth. Some are calm and safe to stay on for a long time. Others look peaceful until you land and the danger reveals itself. The player learns to scan, read signs and decide.
4. **Awe from the cockpit.** The view from the ship is a main selling point: stars, planets, atmospheres, rings, light and scale. Visual quality is a design goal, protected by the performance budget.

## 3. Core Loop

- **Moment to moment:** Observe → burn → correct → arrive.
- **Per planet:** Approach and scan → choose a landing site → descend and land → step out and explore → decide to stay or leave → launch back to orbit.
- **Whole game (later):** Visit candidate worlds, gather evidence, and find where humanity can live.

## 4. Scope

**In v0.1 (first playable):**
- One player-controlled ship with a cockpit
- One orbital area to fly in
- One planet to land on, take off from, and walk on
- One hidden-hazard planet to prove the "looks safe but isn't" idea

**Out of scope for now:** Multiplayer (later), procedural galaxy, base-building, combat, robot companion, time-dilation system, moral-choice systems, full story chapters, additional planets.

## 5. Build Milestones

Each milestone must be playable and enjoyable before the next starts.

| # | Milestone | Must prove |
|---|-----------|------------|
| 1 | **Flight and cockpit** | Zero-G flight with thrusters and fuel feels heavy and controllable. Core cockpit systems work and show real readouts. |
| 2 | **Landing and takeoff** | Descent through gravity and atmosphere, touchdown, and relaunch to orbit on one planet. Gravity changes the handling. |
| 3 | **On-foot exploration** | Exit the ship, walk the surface with that planet's gravity, and return to the ship. |
| 4 | **Deceptive planet** | A second planet that looks calm, then reveals a hazard after landing. The player can scan, decide, and escape. |
| 5 | **Visual pass** | Space view, planet look and atmosphere reach the "amazed" target within the performance budget. |

Visual work runs through all milestones, but milestone 5 is the dedicated polish pass.

## 6. Controls and Camera

- **Ship:** First-person cockpit with a toggleable external chase camera for docking and landing clearance. Input via Enhanced Input, gamepad and keyboard/mouse.
- **On foot:** Third-person over-the-shoulder.
- **Transition:** Camera blends between ship and character, and a short hidden transition inside the airlock is acceptable in v0.1.

## 7. Fail States

- **Out of fuel:** Stranded, with the option of a limited emergency burn. Mission lost if you cannot reach orbit or a safe landing.
- **Crash or hard landing:** Hull damage scaled by impact. Destruction above a threshold.
- **Hazardous planet:** Damage or death if the player stays too long in a dangerous environment.
- **After failure:** Reload the last checkpoint (decide: manual save, auto checkpoint, or both).

## 8. Technical Constraints

- 60 FPS at 1080p on the target machine. Use `stat unit`, `stat gpu` and Unreal Insights at every milestone.
- Large distances need a plan from day one, for example Large World Coordinates, a floating origin, or scaled-down space.
- Flight model: decide in milestone 1 between Chaos physics and a custom integrator for the ship. Prototype before committing.
- Planet gravity is data-driven per planet, not hard-coded.
- No unnecessary `Tick()`, no synchronous asset loads during gameplay.
- Player-facing text uses `FText`.

## 9. Success Criteria (v0.1)

- A new player can complete a controlled landing within 5 attempts.
- Leaving a planet costs noticeably different fuel depending on its gravity.
- At least one planet clearly misleads the player's first impression.
- Holds 60 FPS in space and on the planet surface at 1080p.
- The space view makes first-time testers react ("wow") without prompting.

## 10. Later / Parking Lot

Multiplayer, robot companion, time dilation as a gameplay resource, more planets, rescue and moral choices, full story, advanced audio, localization, automated tests.
