# PROJECT_CONTEXT.md

**TheGoldenAge** — shared knowledge base for human developers and AI agents working on this Unreal Engine project.

**Last verified against codebase:** 2026-12-06 (Git LFS: 663 pointers on `HEAD` for `.uasset` / `.umap` / `.png`; `monster_tick` stops when nobody is online; starting a loot-chest minigame spawns Ghost Fish from that chest's rarity (Common 1 at 1000 cm, Rare 3 at 1500, Legendary 5 at 2000, Custom 2 at 100) that chase the solver until another living player enters that fish's default detection range; `/admin` sets `player.is_admin`, starts `player.is_invincible`, and does not broadcast; `=` toggles invincible so monster hits do not reduce health; admin keys 7–0 spawn loot chests; each chest outline color comes from that chest's custom stencil; loot chests are visible and unlockable for Explorers and for admins; an admin sees every monster; agents do not compile; the user runs Live Coding manually after each task)  
**Document maintainer:** Any agent or developer who makes meaningful project changes (see [Instructions for AI Agents](#instructions-for-ai-agents)).

---

## Instructions for AI Agents

This file is the **authoritative shared reference** for project state. It is not a substitute for reading source and assets. **Update this document after completing your work**, not only when starting a task.

### Before making any changes

Cursor always applies `.cursor/rules/project-context.mdc`: read this file before each task, and update it after each task.

1. Read `PROJECT_CONTEXT.md` in its entirety before starting development work.
2. Use it to understand architecture, conventions, existing implementations, and technical decisions.
3. Inspect relevant source files, configs, and content to confirm documented information is still accurate.
4. Consider how proposed changes affect other systems, content, or ongoing work.
5. Follow established project conventions unless there is a clear technical reason to deviate (document the deviation and rationale in this file).
6. Prefer extending existing C++ classes over duplicating systems.
7. Use **Enhanced Input** for all player controls (see [Input architecture (design)](#input-architecture-design)).
8. Keep core gameplay logic in C++; expose designer-facing customization to Blueprint where appropriate (see [C++ and Blueprint development philosophy](#c-and-blueprint-development-philosophy)).
9. Follow existing naming conventions and folder organization; consider impact on other gameplay systems before changing architecture.
10. Clearly distinguish **implemented** behaviour from **planned** design in code and in this document.

### While making changes

1. Avoid unnecessarily modifying existing architecture or established implementations.
2. Reuse existing systems, classes, functions, and utilities when appropriate.
3. Maintain compatibility with existing systems and team members' work.
4. Do not introduce new dependencies, plugins, or architectural patterns without a valid reason (record the decision if you do).
5. If a change affects another system, name the integration points for the user to check after they compile and smoke-test. Do not compile for them.
6. Do not overwrite or remove another developer's work without understanding its purpose.
7. **Do not configure the game from runtime startup code** (e.g. `BeginPlay`, `PostInitializeComponents`, constructors that patch content) when the same result can be achieved by editing assets. Example: attaching the weapon and shield to the left/right hand sockets must be set up in the Blueprint/asset, not via code on startup. Use MCP to edit the asset/Blueprint/level directly; **if MCP cannot do it, tell the user the exact manual steps to perform in the editor** instead of falling back to startup code. Runtime code should implement gameplay behaviour, not assemble or repair content configuration.

### After making changes

1. **Do not compile.** Do not trigger Live Coding, hot reload, or a command-line build. The user compiles manually with Live Coding in the open editor after the task. Do not close or restart the editor, and do not start a full rebuild. In the report, tell them to compile. Never claim a successful compile unless they already compiled and shared the result.
2. **Run SpacetimeDB commands.** When a change needs the `spacetime` CLI (`publish`, `generate`, `call`, and similar), run it in this session. Do not leave that command as a manual step. Report the command result. Unreal compilation stays manual.
3. Update `PROJECT_CONTEXT.md` to reflect **meaningful** changes.
4. Update architecture, technical implementation, and development status sections as needed.
5. Add an entry to the [Development Change Log](#h-development-change-log).
6. Document new classes, systems, dependencies, interfaces, and important implementation details.
7. Record known limitations, unresolved issues, or follow-up tasks.
8. Ensure the document reflects the **actual** codebase, not intended or assumed state.

### Shared document rules

- Treat this as a **team knowledge base**, not personal session memory.
- Do not rewrite the entire document for small updates; edit targeted sections.
- **Preserve** historical change log entries and [Important Technical Decisions](#g-important-technical-decisions).
- Avoid duplicating information across sections; cross-link or reference instead.
- Distinguish clearly: **implemented** | **in progress** | **planned** | **proposed** | **deprecated**.
- Never mark a feature **completed** unless verified in the repo or editor.
- If the document conflicts with the codebase, **fix the document** after investigation (or document the conflict explicitly).
- Do not store secrets (tokens, API keys, passwords) in this file.
- Prefer **project-relative paths** (e.g. `Content/_Main/`, `Source/TheGoldenAge/`).
- If detailed subsystem docs outgrow this file, add `Docs/<Topic>.md` and link from here; keep this file as the entry point.

---

## A. Project Overview

| Item | Status |
|------|--------|
| **Project name** | TheGoldenAge |
| **Game concept & genre** | **[Design]** **3D top-down action RPG** (*Hades*-style camera; MOBA-inspired targeting **planned**). See [Gameplay design requirements](#gameplay-design-requirements). **Locomotion implemented.** |
| **Core gameplay experience** | **[Design]** Mouse combat targeting, abilities — **planned**. **[Impl]** Top-down follow camera, camera-relative WASD movement, and movement-facing on `BP_Hero` and `BP_Explorer`. Battle in-place locomotion plays from `ABP_Hero` and `ABP_Explorer`. |
| **Target platforms** | **Desktop** per `Config/DefaultEngine.ini` (`HardwareTargetingSettings`). Renderer configs also reference mobile/Linux/Mac shader paths (template defaults). **Shipping targets not formally defined.** |
| **Unreal Engine version** | **5.8** (`EngineAssociation` in `TheGoldenAge.uproject`). Editor log indicates **5.8.3** install at `K:/UE_5.8` (environment-specific; not required for all developers). |
| **Development stage** | **Early prototype** — player movement, battle locomotion, server-owned player/monster health, Hero melee damage to server monsters, monster melee damage to players (`monster.attack_damage`), and respawn are implemented; full targeting/skills not started. |
| **Primary languages** | C++ (gameplay base classes), Blueprints (`BP_Hero`, `BP_Explorer`, input assets), C# (UBT), ini configuration. |

### Main technologies and dependencies

| Technology | Role | Verified |
|------------|------|----------|
| Unreal Engine 5.8 | Runtime & editor | Yes |
| **TheGoldenAge** game module | Primary runtime module | Yes |
| **Enhanced Input** | `IA_Move` (Axis2D), `IA_Interact`, `IMC_Default`; bindings in C++ | Yes — assets under `Content/_Main/Input/` |
| Lumen, Nanite, ray tracing, virtual shadow maps | Project renderer defaults | Yes (`DefaultEngine.ini`) |
| **Model Context Protocol (engine plugins)** | Editor tooling: `MCPClientToolset`, `ModelContextProtocol`, `EditorToolset`, `Terminal` | Yes (`TheGoldenAge.uproject`) |
| **ModelingToolsEditorMode** | Editor-only modeling | Yes |
| **unreal-mcp** (external HTTP server) | IDE MCP integration (`http://127.0.0.1:8000/mcp`) | Config in local untracked files (`.cursor/mcp.json`, etc.) — **not part of game runtime** |
| OnlineSubsystem / Steam | Commented in `Build.cs`; not enabled in `.uproject` | Not in use |
| CommonUI | Console variables in `DefaultGame.ini` | **Plugin not listed in `.uproject`** — likely template residue; **intent unverified** |
| Git + **Git LFS** | Version control; binary assets via LFS (`git-lfs` 3.3.0 verified) | Remote: `origin` → `https://github.com/shuang-shawn/TheGoldenAge.git` |

---

## Gameplay design requirements

**Legend:** **[Design]** = intended product requirement (may be unimplemented). **[Impl]** = verified in repository or config. When both apply, each is called out separately.

### Perspective and camera

| Requirement | Status |
|-------------|--------|
| Fully 3D world and characters | **[Design]** |
| Top-down camera, *Hades*-style perspective | **[Design]** |
| Camera continuously follows the player character | **[Design]** |
| Player character remains primary camera focus | **[Design]** |
| Smooth camera follow (no abrupt snapping) | **[Design]** |
| Consistent top-down angle and distance unless intentionally changed | **[Design]** |

**[Impl]** `ATheGoldenAgePlayerCharacter`: `USpringArmComponent` + `UCameraComponent`; world-fixed tilt (~−55° pitch, ~45° yaw), position lag; view target set on possess. **Tune** arm length/angles in C++ defaults or BP.

### Player character controls

#### Movement [Design]

- **WASD** drives movement; **8-directional** (cardinal + diagonals).
- Diagonal input must be **normalized** so diagonal speed matches cardinal speed.
- Movement must feel responsive for real-time action combat.

**[Impl]** `ATheGoldenAgePlayerCharacter::Move` — Enhanced Input `IA_Move`, camera-yaw-relative `AddMovementInput`, implicit diagonal normalization. Max walk speed 300 (C++ default). Movement is normal walking (no plane constraint); a Z-up plane constraint left the capsule stuck against `Floor_0` while walk anims still played.

#### Character facing and rotation [Design]

**Default (locomotion):**

- Facing follows **movement direction** while moving.
- Mouse cursor does **not** continuously rotate the character.
- When idle, keep the **last valid** facing direction.
- Rotation should be smooth and responsive.

**Combat and skill casting:**

- Mouse cursor defines **targeting direction** for attacks and abilities.
- On attack, ability, or other directional combat action, character turns toward cursor **world position** on the playable ground plane (screen cursor → ground projection).
- Character may **move independently** of aim direction where mechanics allow.
- Do **not** continuously rotate toward the cursor while idle or moving.

**Examples (design intent):**

1. Move north (W) → face north.  
2. Stop → retain last facing.  
3. Move north while aiming east → face east when the ability starts.  
4. Directional projectile → travels toward cursor target on ground plane.

#### Future combat and skill system [Design]

Architecture should support (without implementing all systems upfront):

- Directional melee, ranged/projectiles, targeted and directional abilities, AOE, mouse-based casting, per-skill targeting rules.
- **Reusable targeting** shared across abilities; **no tight coupling** between basic movement and cursor targeting.

### Input architecture (design)

**Policy:** All player controls use Unreal **Enhanced Input** — `UInputAction` and `UInputMappingContext` assets; bind via Player Controller or Character input setup; **no** direct keyboard/mouse polling in gameplay logic.

| Input | Action | Behaviour |
|-------|--------|-----------|
| WASD | Movement | 8-directional movement |
| Mouse cursor | Targeting position | World-space ground target for combat/abilities |
| Left mouse | `IA_Attack` (Hero only) | Plays `Anim_Attack01_TinyHero` once; at a configurable normalized hit time, overlaps server monsters and calls `damage_monster` (default 50) |
| Left Alt (hold) | `IA_CommWheel` | Opens a radial comm wheel at the cursor; release selects `follow me` / `danger` / `need help` / `wait` / `cancel` |
| E | `IA_Interact` | Explorer, or an admin of either role. Starts the nearest in-range loot chest unlock mini-game. A non-admin Hero does not see **Unlock: E** |
| 7 / 8 / 9 / 0 | `IA_SpawnCommonChest`, `IA_SpawnRareChest`, `IA_SpawnLegendaryChest`, `IA_SpawnCustomChest` | Admin only. Spawns that rarity 200 cm in front of the admin. Ignored for everyone else |
| - | `IA_ClearChests` | Admin only. Deletes every loot chest |
| O | `IA_SpawnGhostFish` | Admin only. Spawns `BP_GhostFish` 200 cm in front |
| P | `IA_SpawnChestMonster` | Admin only. Spawns `BP_ChestMonster` 200 cm in front |
| [ | `IA_ClearMonsters` | Admin only. Deletes every monster |
| = | `IA_ToggleInvincible` | Admin only. Toggles `player.is_invincible`. While it is true, monster hits do not reduce health. New admins start invincible |
| Future mouse buttons | Skills | Fire actions using cursor target |

**Separation of responsibilities [Design]:**

1. **Player Controller** — cursor screen position; project to ground plane; expose targeting to gameplay; **no** direct rotation/combat logic.  
2. **Combat / Ability system** — consume targeting; per-skill behaviour; request rotation when needed.  
3. **Player Character** — execute movement, movement-facing, and externally requested combat rotation; **no** cursor polling or skill targeting logic.

Movement input must **not** auto-rotate toward the mouse. Modules (cursor targeting, rotation, movement, skill execution) must evolve independently.

**[Impl]** Assets: `Content/_Main/Input/IA_Move`, `IA_Attack`, `IA_Chat`, `IA_CommWheel`, `IA_Interact`, `IA_Look`, `IA_CameraRotate`, `IMC_Default`. WASD and mouse bindings live on `IMC_Default` (including **Left Mouse Button** → `IA_Attack`, **Left Alt** → `IA_CommWheel`). The controller also maps **E** → `IA_Interact` at play if that mapping is missing on the asset, and maps **7 / 8 / 9 / 0** to `IA_SpawnCommonChest`, `IA_SpawnRareChest`, `IA_SpawnLegendaryChest`, and `IA_SpawnCustomChest` the same way, and **-** to `IA_ClearChests`, **O** to `IA_SpawnGhostFish`, and **P** to `IA_SpawnChestMonster`, and **[** to `IA_ClearMonsters`, and **=** to `IA_ToggleInvincible`. Those spawn actions, the clear action, and the invincible toggle run only when `player.is_admin` is true. `=` calls `toggle_admin_invincible`. The local chat line reports the new state. Disconnect sets `is_admin` and `is_invincible` back to false. `ATheGoldenAgePlayerController` adds that context and exposes cursor → ground projection for combat (`GetMouseCursorGroundLocationForPawn`, `GetMouseCursorGroundLocationAtScreenPosition`). The game pointer is the hardware cursor `Content/Slate/Cursor.png` (2× nearest-neighbor of `Content/_Main/Assets/UI/Cursor`, 32×32), hotspot at the top-left of the image. `ATheGoldenAgePlayerCharacter` binds move, look, camera rotate, attack, chat, comm wheel, interact, and the four admin chest keys; Hero attack uses the controller ground point to face the cursor. Hold Alt opens `UTheGoldenAgeCommWheelWidget` (plain text, fixed at press-time cursor); release picks a slice. **`cancel`** closes the wheel. The four calls use reducer `send_comm_ping`. Clients show the world marker and play the ping sound. There are no `[Comm]` debug prints. Movement/attack/chat ignore input while the wheel or chat focus is active. **E** starts `ATheGoldenAgeLootChest` unlock rounds; WASD only feeds the arrow sequence while a round is active and the pawn stays in place. Enter and Alt do not open chat or the comm wheel during a round, and they do not end it. Only death or the timer ends the round. **No** continuous cursor targeting for combat skills yet.

**Recommended content paths (when implementing):** e.g. `Content/_Main/Input/` with naming `IA_*`, `IMC_*` — adopt consistently when first assets are created.

### C++ and Blueprint development philosophy

**[Design — team direction]**

1. Choose an appropriate Unreal parent class (`ACharacter`, `APlayerController`, `AActor`, `UActorComponent`, `UUserWidget`, `AGameModeBase`, etc.).
2. Implement **core, reusable logic in C++**.
3. Expose properties, functions, and events to Blueprint where designers need them.
4. Create **Blueprint child classes** for tuning, assembly, and level-specific setup — avoid duplicating core logic in Blueprint.

| Layer | Responsibility |
|-------|----------------|
| **C++** | Core gameplay, systems/components, movement, input integration, networking, performance-critical logic |
| **Blueprint** | Configuring exposed properties, child class variants, presentation/event-driven behaviour, animation/UI hooks, designer customization |

Do not add redundant custom C++ when an existing project or engine class already suffices.

### Code quality and engineering practices [Design]

Follow Epic C++ conventions, reflection, and memory rules; modular, maintainable types; clear names; focused classes; minimal Blueprint surface; document non-obvious logic; handle edge cases; consider multiplayer when designing gameplay systems; avoid unnecessary plugins/dependencies. Match scope to current needs without blocking future expansion.

### Content and source folder structure [Design]

- Logical C++ modules/directories under `Source/TheGoldenAge/`.
- Blueprint assets grouped by system (player, enemies, UI, input, etc.).
- Consistent naming across C++, Blueprints, and assets.
- Inspect existing layout before adding folders; **do not** reorganize the whole project without cause.

**[Impl]** Maps and gameplay Blueprints under `Content/_Main/` (`Lvl_Main`, `Input/`, `Blueprint/`). Imported squad content under `Content/RPGHeroSquad/`. Imported monsters under `Content/MonsterForSurvivalGame/` (Polyart and PBR). No `Content/_Main/Characters/` folder.

### Intended gameplay architecture (summary)

| System | Intended responsibility | Implementation status |
|--------|-------------------------|------------------------|
| **Player Controller** | Enhanced Input; mapping context; future cursor → ground target | **Partial** — input only |
| **Player Character** | Movement, movement-facing; `RequestFaceDirection` hook for future combat | **Partial** — locomotion only |
| **Camera system** | Top-down follow, smooth tracking | **Impl** — spring arm on character |
| **Input system** | `IA_*` / `IMC_*` assets, mappings | **Partial** — move, look, camera orbit, Hero attack |
| **Combat / abilities** | Targeting consumption, per-skill rules | **Planned** |
| **Gameplay components** | Reusable behaviour where appropriate | **Partial** — `UTheGoldenAgeHealthComponent` on the player |

---

## B. Architecture Overview

### High-level architecture (current)

The project has a **minimal top-down player stack** in C++. `BP_Hero` and `BP_Explorer` share `ATheGoldenAgePlayerCharacter` and differ by appearance. **[Design]** full architecture in [Gameplay design requirements](#gameplay-design-requirements). High-level runtime flow:

```
TheGoldenAge.uproject
    └── Module: TheGoldenAge
            ├── ATheGoldenAgeGameMode → no default pawn; UTheGoldenAgePlayerSync possesses after login
            ├── ATheGoldenAgePlayerController → IMC_Default
            └── ATheGoldenAgePlayerCharacter (BP parent) → movement, camera, battle anims
                    ├── BP_Hero (role 0)
                    └── BP_Explorer (role 1)
Content/_Main/
    ├── Lvl_Main
    ├── Input/ (IA_Move, IA_Attack, IMC_Default)
    └── Blueprint/BP_ChestMonster (Trap), BP_GhostFish (Ghost), BP_Swarm08
Content/MonsterForSurvivalGame/
    └── Mesh/Polyart + Animation/Polyart (ChestMonster and Swarm08 source assets)
Content/RPGHeroSquad/
    ├── CharacterBP/BP_TinyHeroPolyart (playable; reparented from SkeletalMeshActor)
    └── Animation/TinyHero/… (battle in-place locomotion)
Config/
    └── GlobalDefaultGameMode → TheGoldenAgeGameMode
```

### Major gameplay systems

| System | Responsibility | Status |
|--------|----------------|--------|
| Game framework (GameMode, Pawn, PlayerController, etc.) | Core play loop | **Partial** — `ATheGoldenAgeGameMode`, `BP_Hero`, `BP_Explorer`, `ATheGoldenAgePlayerController`. Login chooses the pawn. |
| Camera | Top-down follow camera | **Implemented** — spring arm + lag on `ATheGoldenAgePlayerCharacter`. |
| Player movement & facing | WASD, movement-facing, combat rotation | **Partial** — movement + facing; `RequestFaceDirection` stub for future combat. |
| Input | Enhanced Input actions/mappings; cursor targeting | **Partial** — `IA_Move`, `IA_Interact`, `IA_Chat`, `IA_CommWheel` / `IMC_Default`; comm wheel + attack ground projection + chest interact; **no** continuous combat targeting. |
| Combat / abilities | MOBA-style ground targeting, reusable targeting API | **Planned** — architecture only. |
| UI | Login, play menu, player health bar, session chat, overhead status | **Partial** — login widgets and `WB_ChatBox` / `WB_ChatEntry` session chat (lower-left; Enter to focus/type/send). Each player has a screen-space health bar under the feet. One icon above the head shows Sleep while offline, Typing while `player.is_typing` is true, or the chest MiniGame sprite while that player is the solver. |
| AI / NPCs | Server straight-line chase; clients render monster rows | **Partial** — A scheduled `monster_tick` reducer runs at 20 Hz while any `player.online` row is true. When the tick finds nobody online it clears leftover attack flags and deletes `monster_tick_timer`, so the schedule stops. `login` inserts that interval again. Monsters have server `health` (100), a client health bar, and `damage_monster`. Dead monsters stay dead, do not tick AI, and are deleted after 3 seconds. Player respawn timers keep running. It finds the closest online player inside a per-kind detection range and writes position, yaw, `is_attacking`, and `loop_attack`. The Chest Monster turns in place and attacks inside 500 cm. The Ghost Fish moves in a straight line on XY at 250 cm/s, stops at 120 cm, and attacks inside 120 cm. Starting a loot-chest minigame inserts Ghost Fish for that chest's rarity on traced solid ground. Common spawns 1 at 1000 cm, Rare 3 at 1500, Legendary 5 at 2000, and Custom 2 at 100. Counts and distances are `GhostFishCount` and `GhostFishSpawnDistance` on each rarity in `DA_MiniGameSettings`. Private `monster_forced_aggro` makes that fish chase the solver from any distance until another living online player comes within the Ghost Fish default detection range (250 cm). After that, it uses the normal closest-player check. The fish keeps its spawn height while it chases. A non-admin Explorer still does not see it. A dead monster stays where it fell for 3 seconds, then `remove_monster_corpse` deletes the row and clients destroy the actor. Z stays at the spawn height. There is no NavMesh and no wall avoidance. Every client spawns the actor and interpolates between row samples about 100 ms behind the latest one. A sample gap of 500 cm or more snaps. `loop_attack` false lets the current attack cycle finish locally, then idle. The local Hero sees monsters tagged `Ghost`; the local Explorer sees monsters tagged `Trap`. Hero melee applies client-requested `damage_monster` on overlapping server monsters (any kind). A placed monster with no server id does not detect players. |
| Audio gameplay | — | **Not implemented** |
| Save/load | — | **Not implemented** |
| Multiplayer / replication | SpacetimeDB player and monster rows. No Unreal replication. | **Partial** — players and the two seeded monsters are server rows. Unreal net driver is still not configured. |
| World partition / streaming | Commandlet class referenced in config | **No evidence of partitioned main level content** |

### C++ classes and Blueprints

**C++ (`Source/TheGoldenAge/`):**

| Class | Role |
|-------|------|
| `ATheGoldenAgeGameMode` | No default pawn. `RestartPlayer` does nothing; `UTheGoldenAgePlayerSync` possesses the pawn class on this game mode after login. `HeroPawnClass`, `ExplorerPawnClass`, `ChestMonsterClass`, and `GhostFishClass` are `UPROPERTY` hard references (`TSubclassOf`), defaulted in the constructor with `ConstructorHelpers` so a packaged cook includes those Blueprints. Override them on a Game Mode Blueprint to retarget. |
| `ATheGoldenAgePlayerController` | Adds `IMC_Default` (mappings authored on the asset); sets view target. Projects the mouse cursor to the ground plane at the pawn's Z for combat targeting (`GetMouseCursorGroundLocationForPawn`, `GetMouseCursorGroundLocationAtScreenPosition` for a stored screen point). The default hardware cursor is `Content/Slate/Cursor.png` (see User Interface settings). Console `DamageLocalPlayer <amount>` calls `damage_player` for the possessed player. Console `DamageMonster <id> <amount>` calls `damage_monster` for a server monster row. |
| `ATheGoldenAgePlayerCharacter` | Camera-relative movement, movement-facing, and the locomotion values copied onto `ABP_Hero` / `ABP_Explorer`. Also copies `bIsDead`. Local **Hero** pawns bind `IA_Attack` (`Started`): set `bIsAttacking` on `ABP_Hero`, play `Anim_Attack01_TinyHero` once (no loop), then clear when the attack sequence finishes. At `HeroAttackHitTimeNormalized` in that clip, runs one sphere overlap forward (`HeroAttackReach`, `HeroAttackRadius`) and calls `UTheGoldenAgeMonsterSync::RequestMonsterDamage` for each overlapping server monster (`HeroAttackDamage`, default 50). Tunable on `BP_Hero` under **Combat**. Explorer ignores attack input. Actor tag `Player` on every instance. `BP_Hero` also has `Hero`. `BP_Explorer` also has `Explorer`. On local possess, monster visibility and loot-chest visibility are applied from those role tags. A local admin sees every monster and every chest. Owns `UTheGoldenAgeHealthComponent` and a screen-space health bar. The bar and the die clip follow `player.health` from the server. At 0, movement stops and the die clip plays once. One second later the server restores 100 health and the unset transform. The pawn teleports to the level spawn anchor and walks again. `player.online` is separate from health. While offline, the pawn holds the last frame of `Anim_Die01_TinyHero` (Hero) or `Anim_DieA_AnimalHero` (Explorer). A live login plays `Anim_GetUp_TinyHero` or `Anim_DieRecover_AnimalHero` once. A live disconnect plays the die clip once, then holds the last frame. Every subscribed client plays that transition from the row update. Joining a session snaps: people who are already online stay in locomotion, people who are already offline stay on the last die frame. A login at health 0 keeps the combat die pose until respawn. Movement and attacks are locked for the whole die and get-up. A screen-space widget above the head shows one icon: `Content/_Main/Assets/UI/Icons/Sleep` while the row is offline, `Typing` while `player.is_typing` is true, or the chest MiniGame sprite while that player is the solver. |
| `ATheGoldenAgeMonster` | Abstract. `ApplyLocalViewerVisibility` hides `Monster`-tagged actors the local role cannot see: `Hero` sees `Ghost`, `Explorer` sees `Trap`. A local admin (`player.is_admin`) sees every monster. A server id disables movement and stores samples from `ApplyServerState`. `Tick` interpolates position and yaw toward the sample that is about 100 ms old. One sample, or a gap of 500 cm or more, snaps. `MonsterId` 0 has no samples and does not detect players. Owns `UTheGoldenAgeHealthComponent` and the same screen-space health bar as players. The bar and `bIsDead` follow `monster.health` from the server. At 0, attack presentation stops. Three seconds later the server deletes the row and the actor is destroyed. The server does not restore health. `TryMonsterAttackHit` runs once per attack cycle at `MonsterAttackHitTimeNormalized` and calls `monster_attack_player` when the **locally controlled** player overlaps the forward sphere (`MonsterAttackReach`, `MonsterAttackRadius`; tune on BP). The server applies that row's `attack_damage` (default 15). |
| `ATheGoldenAgeChestMonster` | Child of `ATheGoldenAgeMonster`. Copies `bIsAttacking` and `bLoopAttack` onto `ABP_ChestMonster`. `loop_attack` true starts the looping attack. `loop_attack` false plays out the current sequence whose name contains `Attack`, then idle. Used by `BP_ChestMonster` and `BP_Swarm08`. The server, not this class, turns the Chest Monster. |
| `ATheGoldenAgeGhostFish` | Child of `ATheGoldenAgeMonster`, sibling of the Chest Monster. The only Ghost-tagged monster so far. Same attack-cycle presentation as the Chest Monster, copied onto `ABP_GhostFish`. It does not pathfind. The server moves and turns it. |
| `UTheGoldenAgeMonsterSync` | World subsystem. Spawns `ATheGoldenAgeGameMode::ChestMonsterClass` (`kind` 0) or `GhostFishClass` (`kind` 1) from the `monster` table and applies each row, including `health`. It does not load those classes by path. `RequestMonsterDamage` calls `damage_monster`. `RequestMonsterAttackPlayer` calls `monster_attack_player`. `UTheGoldenAgePlayerSync` owns the connection and forwards table events. |
| `UTheGoldenAgeHealthComponent` | Renders server-owned health on players and monsters. `MaxHealth` default 100 is the display cap. `ApplyServerHealth` copies the row and skips the BeginPlay full-health default when server data arrived first. Health at or below 0 sets `bIsDead` once and broadcasts `OnDied`. The component does not write the row. |
| `UTheGoldenAgeHealthBarWidget` | Horizontal bar built in C++. Green above half, yellow above 25%, red at or below 25%. Bound to the owner's health component; after the C++ layout builds it reapplies the current component health so login/spawn does not leave a stale 100% fill. |
| `UTheGoldenAgeChatWidget` | C++ base for `WB_ChatBox`. After login, `UTheGoldenAgePlayerSync` adds it to the viewport, inset from the bottom-left. `IA_Chat` (Enter) focuses the editable text, which shows the hint `Enter to chat:`. Enter again commits and calls `send_chat`. The history scroll shows about 10 lines and can scroll to older ones. Incoming rows on public event table `chat_message` append `WB_ChatEntry` lines for the session only. Focusing the box calls `set_player_typing(true)`. Closing it calls `set_player_typing(false)`. |
| `UTheGoldenAgeCommWheelWidget` | C++ radial wheel. Top/bottom/left/right use `Follow`, `Danger`, `Help`, and `Wait` textures from `Content/_Main/Assets/UI/CommWheel/`. Center stays the text `cancel`. Fixed screen anchor while Alt is held; the wedge under the cursor highlights. |
| `UTheGoldenAgeCommWheelSettings` | Data asset `Content/_Main/Assets/UI/CommWheel/DA_CommWheelSettings`. Tune ping lifetime, hear radius, marker height and size, wheel layout, SFX volume, and the texture, material, and sound references. Class defaults already point at the CommWheel textures, `M_CommPingSprite`, and the SFX waves. Gameplay reads `UTheGoldenAgeCommWheelSettings::Get()`. |
| `ATheGoldenAgeCommPingMarker` | Camera-facing billboard spawned on every client when a `comm_ping` row has a ground point. Lifetime, size, height, textures, material, sounds, volume, and hear radius come from `DA_CommWheelSettings`. The sender always hears the sound. Other clients hear it only inside `HearRadiusCm`. |
| `ATheGoldenAgeLootChest` | Spawned from the public `loot_chest` row (`rarity` `0`–`3`). An Explorer sees the mesh and its outline. A local admin sees every chest and can unlock it. A non-admin Hero still collides with the mesh and does not see the chest, the outline, or **Unlock: E**. `start_loot_chest` rejects a non-admin Hero. Prompt **Unlock: E** when an Explorer or admin is in range and the chest is free. The solving client runs the WASD sequence using sequence length and timer from `DA_MiniGameSettings` for that row's rarity. Up to 32 direction icons in rows of 10. Unsolved steps use the outline switch icon; a correct key swaps that step to the filled icon. The timer is a red flair ring on the unlock player's screen-right of the chest. It faces that player's camera and fills from `flair_circle_red_0` to `flair_circle_red_8` over the rarity duration. The outline color is that chest's rarity color. Each chest writes its rarity into custom stencil, and `M_ChestOutline` picks **ColorCommon**, **ColorRare**, **ColorLegendary**, or **ColorCustom** from that stencil, so chests on screen keep their own colors. A correct key plays `CorrectKey` only on that client. A wrong key plays `ErrorKey` only on that client and resets progress. Success and the timer running out are server outcomes. Every client within 2000 cm plays `Unlock` or `FailChest`. The server closes the chest again 10 seconds after it opens. Only one solver at a time. Death or disconnect clears the solver with no fail sound. A new solve (not a repeat call while that player is already solving) traces a walkable floor for each Ghost Fish of that rarity and `start_loot_chest` inserts them there, 70 cm above each hit, aggroed on the solver. Defaults: Common 1 at 1000 cm, Rare 3 at 1500, Legendary 5 at 2000, Custom 2 at 100. Reducer `set_loot_chest_rarity` sets rarity on an existing row. |
| `UTheGoldenAgeLootChestSync` | Spawns `ATheGoldenAgeGameMode::LootChestClass` from `loot_chest`. That class is `BP_LavaChest` when the Blueprint is a child of the C++ chest. A Live Coding pass on 2026-12-05 logged that `BP_LavaChest` was not a child yet, so the game mode kept the C++ class. The C++ `ChestMesh` scale stays 1, so the Blueprint mesh scale (currently 0.5) is not used. `InitGame` loads `BP_LavaChest` again when the property is still the C++ class. Sets the shared overhead icon to the MiniGame sprite on the pawn whose name matches `solver_name`. |
| `UTheGoldenAgeMiniGameSettings` | Data asset `Content/_Main/Assets/UI/DA_MiniGameSettings`. Holds interact radius (asset value 300 cm: 3D distance for **Unlock: E** and the local E press; `start_loot_chest` still rejects beyond 350 cm), four **rarity** configs (**Common**, **Rare**, **Legendary**, **Custom**), each with sequence length (1–32), duration seconds, outline color, **GhostFishCount**, and **GhostFishSpawnDistance**; plus chest mesh, open animation, the four chest sounds with a volume each, the player icon as a `PaperSprite`, and shared **OutlineThickness** (0.5–6 pixels, default 1). Class defaults: Common 5 / 3 s / green / 1 fish at 1000 cm, Rare 10 / 4 s / blue / 3 fish at 1500 cm, Legendary 20 / 5 s / orange / 5 fish at 2000 cm, Custom 15 / 10 s / white / 2 fish at 100 cm. `GetConfig(rarity)` maps server `loot_chest.rarity` (`0`–`3`). `Get()` uses that asset, or the class defaults when it is missing. During play, each chest writes its rarity into custom stencil (`1`–`4`). The post process reads that stencil and the four outline colors. **OutlineThickness** is still shared. `r.CustomDepth=3` so the stencil buffer exists. The outline runs at **Scene Color After DOF**, before tonemapping, where the stencil lines up with the chest. The default sprite is `Content/_Main/Assets/UI/MiniGame`. |
| `UTheGoldenAgeChestUnlockWidget` | C++ widget: prompt and up to 32 direction icons in rows of 10. Each step shows the outline texture from `Content/_Main/Assets/UI/Icons/Minigames` (`switch_up_outline`, `switch_down_outline`, `switch_left_outline`, `switch_right_outline`). A correct key swaps that step to the filled texture (`switch_up`, `switch_down`, `switch_left`, `switch_right`). A wrong key returns every step to the outline. |
| `UTheGoldenAgeChestTimerWidget` | Screen-space ring visible only while that client is solving. Each frame it sits just past the chest on the unlock player's screen-right and faces that camera. It crossfades `flair_circle_red_0` through `flair_circle_red_8` in `Content/_Main/Assets/UI/Icons/Minigames`. Frame 0 is the empty ring at the start. Frame 8 is the full red ring when time runs out. The blend follows elapsed time over that rarity's duration. |
| `UTheGoldenAgeHeadStatusIconWidget` | The only icon above a player. Sleep while offline, Typing while chat is focused, otherwise the MiniGame sprite from `DA_MiniGameSettings` while that player is the chest solver. Hidden when none of those apply. |
| `UTheGoldenAgePlayerSync` | Subscribes to `chat_message` and `comm_ping` `OnInsert`; `SendChatMessage`, `SendCommPing`; chat widget around login/disconnect. `comm_ping` inserts spawn `ATheGoldenAgeCommPingMarker` at that ground point. They do not print a `[Comm]` line. |

**Blueprints / content:**

- **`BP_Hero`** — `Content/_Main/Blueprint/`. Parent `ATheGoldenAgePlayerCharacter`. Actor tags `Player` and `Hero`. Mesh `SK_TinyHeroPolyart` uses `ABP_Hero`. Sword and shield stay on `CharacterMesh0`. Spawned for player role Hero (`role` 0). The placed `Lvl_Main` instance is still named `BP_TinyHeroPolyart_C_0`; begin play uses it as the spawn anchor and then destroys it.
- **`BP_Explorer`** — `Content/_Main/Blueprint/`. Same parent and gameplay logic as `BP_Hero`. Actor tags `Player` and `Explorer`. Mesh `SK_DogPolyart` uses `ABP_Explorer`. Sword and shield attach to `WeaponSocket` and `ShieldSocket` from the construction script. Spawned for player role Explorer (`role` 1).
- **`ABP_Hero`** — `Content/_Main/Blueprint/`. Parent `UAnimInstance`, skeleton `TinyHero_Skeleton`. `BattleMoveDirection` `0` plays looping idle battle. Any other value plays looping `Anim_MoveFWD_Battle_InPlace_TinyHero`. Blend time is 0.1 s. `LocomotionPlayRate` drives that forward player. `bIsAttacking` true blends in `Anim_Attack01_TinyHero` (loop off) over the locomotion graph; `bIsDead` still wins first and selects `Anim_Die01_TinyHero` on the true pose. That bool is combat death only. Offline die and login get-up are not in this graph: C++ plays `Anim_Die01_TinyHero` and `Anim_GetUp_TinyHero` as a single-node clip, then returns to this Anim Blueprint. The character copies locomotion values and `bIsAttacking` each tick.
- **`ABP_Explorer`** — `Content/_Main/Blueprint/`. Same locomotion graph on `AnimalHero_Skeleton`. Idle is `Anim_Idle_Battle_AnimalHero`. Every move direction plays `Anim_SprintForwardBattle_IP_AnimalHero` (the pack has no back/left/right in-place clips). `LocomotionPlayRate` drives that sprint player. `bIsDead` true selects `Anim_DieA_AnimalHero` on the true pose of Blend Poses by Bool. Loop is off and the blend time is 0. That bool is combat death only. Offline die and login recovery are not in this graph: C++ plays `Anim_DieA_AnimalHero` and `Anim_DieRecover_AnimalHero` as a single-node clip, then returns to this Anim Blueprint. The character copies `bIsDead` each tick.
- **`BP_ChestMonster`** — `Content/_Main/Blueprint/` (redirector from `BP_ChestMonsterPolyart`). Parent `ATheGoldenAgeChestMonster`. Actor tags `Trap` and `Monster` are on the Blueprint defaults, so a spawned instance keeps them. Polyart skeletal mesh. Mesh uses `ABP_ChestMonster` (`AnimationBlueprint` mode). Detection and attack range live on the **`monster` row** (seeded 500 / 500 cm). Turn rate stays a kind constant (480 deg/s). It is not placed in `Lvl_Main`. The server seeds it at (-30, 420, 70) and the client spawns it from the `monster` table. Old Blueprint `DetectionRange` overrides are unused.
- **`BP_GhostFish`** — `Content/_Main/Blueprint/`. Parent `ATheGoldenAgeGhostFish`. Actor tags `Ghost` and `Monster` are on the Blueprint defaults. Mesh is polyart `Swarm08_SK` with `ABP_GhostFish`. Row defaults: detection 250, attack 120 cm; chase stop 120 and speed 250 remain kind constants. It is not placed in `Lvl_Main`. The server seeds it at (-510, 440, 70) and the client spawns it. A hero sees it. An explorer does not. Each new chest solve also inserts that rarity's Ghost Fish, spread around the chest at that rarity's distance, chasing the solver until another living player enters 250 cm of that fish. Defaults: Common 1 at 1000 cm, Rare 3 at 1500, Legendary 5 at 2000, Custom 2 at 100. `ATheGoldenAgeMonsterAIController` was removed. `DefaultEngine.ini` redirects that class to `AIController`. Old chase properties on the Blueprint are unused.
- **`ABP_ChestMonster`** — `Content/_Main/Blueprint/`. Parent `UAnimInstance`, skeleton `ChestMonster_Skeleton` (polyart). Bool `bIsDead` (added 2026-11-09) must drive a **Blend Poses by Bool** before the graph output: **true** pose = `ChestMonster_Die_ANIM` (loop off, blend time 0); **false** pose = the existing idle/attack graph. Match `ABP_Hero`: the die clip is the **first (true)** pose. `bIsAttacking` still selects Attack 01 (true) or looping idle battle (false). Attack 01's Loop Animation pin is driven by `bLoopAttack`. The character copies `bIsDead`, `bIsAttacking`, and `bLoopAttack` each tick.
- **`ABP_GhostFish`** — Same idle/attack pattern as `ABP_ChestMonster` on `Swarm08_SK_Skeleton`. Bool `bIsDead` must blend in `Swarm08_Die_Anim` on the **true** pose before the alive graph, same rules as `ABP_ChestMonster`.
- **`BP_Swarm08`** — `Content/_Main/Blueprint/`. Same parent and capsule as `BP_ChestMonster`. Mesh is polyart `Swarm08_SK` with `ABP_Swarm08`. One instance is in `Lvl_Main` at (-30, 920, 70). It has no server id, so it does not detect or attack. The seeded Chest Monster is the server-driven one.
- **`ABP_Swarm08`** — `Content/_Main/Blueprint/`. Same graph as `ABP_ChestMonster` on polyart `Swarm08_SK_Skeleton`: `bIsAttacking` selects `Swarm08_Attack_Anim`, otherwise looping `Swarm08_Idle_Anim`. Attack Loop Animation is `bLoopAttack`. Only idle and attack are wired. The Anim Blueprint preview mesh is unset, so the animation editor viewport does not show the creature; the character Blueprint does.
- **`Content/_Main/Input/`** — `IA_Move` (Axis2D), `IA_Attack` (Boolean), `IA_Chat` (Boolean), `IA_CommWheel` (Boolean), `IA_Interact` (Boolean), `IA_SpawnCommonChest`, `IA_SpawnRareChest`, `IA_SpawnLegendaryChest`, `IA_SpawnCustomChest` (Boolean), `IA_ClearChests` (Boolean), `IA_Look`, `IA_CameraRotate`, `IMC_Default` (WASD, LMB attack, Enter chat, Left Alt comm wheel, E interact, RMB camera, Mouse2D look). The player controller maps 7, 8, 9, 0, and - onto the spawn and clear actions at play when those keys are missing from the context, and maps O and P onto the Ghost Fish and Chest Monster spawn actions, and [ onto clear monsters.
- **`BP_LavaChest`** — `Content/_Main/Blueprint/`. Child of `ATheGoldenAgeLootChest` (reparent after C++ Live Coding). `ChestMesh` renders custom depth. The silhouette is `M_ChestOutline` on unbound `PP_ChestOutline` in `Lvl_Main`. Thickness and the four rarity colors come from `DA_MiniGameSettings`. `r.CustomDepth=3`. Each chest keeps its own ring color.
- **`Content/_Main/Chat/`** — `WB_ChatBox` (parent should be `UTheGoldenAgeChatWidget`), `WB_ChatEntry` (displays one line from `Message`).
- **`Lvl_Main`** — greybox play map.
- **`Content/RPGHeroSquad/`** — hero assets, committed through Git LFS.
- **Must use LFS** when adding: all `.uasset` / `.umap` and other binaries listed in `.gitattributes`.

### Communication between components

**N/A** for custom systems. At runtime, Unreal's default `GameMode` / `DefaultPawn` (if any engine default applies without custom content) would apply — **not verified in project config** (`GlobalDefaultGameMode` not set in tracked `Config/`).

### Multiplayer architecture

- **Not applicable / not configured.**
- `OnlineSubsystem` dependency is commented out in `TheGoldenAge.Build.cs`.
- No `DefaultNetwork.ini` or custom net driver settings in tracked config.
- PIE in editor logs indicates normal single-player PIE, not a dedicated multiplayer setup.

### Backend / external integrations

- **SpacetimeDB** module in `spacetimedb/` (`maincloud`, database identity in `spacetimedb/spacetime.json`). Public event table `chat_message` (`sender`, `text`, `sent_at`) delivers each line once to subscribed clients (not stored server-side). Reducer `send_chat(text)` resolves the caller from `player_session`, trims and validates text (max 200 chars, no control characters). The exact text `/admin` sets `player.is_admin` and does not insert a `chat_message` row. Any other accepted text inserts a `chat_message` row. All online clients subscribed to the table receive every message. Public event table `comm_ping` (`sender`, `text`, `x`, `y`, `z`, `has_ground`, `sent_at`) delivers each comm-wheel selection once (not stored). Reducer `send_comm_ping(text, x, y, z, has_ground)` accepts only `follow me`, `danger`, `need help`, or `wait`. `UTheGoldenAgePlayerSync` spawns the ping marker on `OnInsert` and does not print a `[Comm]` line. Public `player` rows keep username, stable identity, transform, online flag, `role` (`0` Hero, `1` Explorer), `health` (default 100), and `is_attacking` (default false, set by `update_player_transform`), `is_typing` (default false), and `is_admin` (default false, set by sending `/admin`, cleared on disconnect). `is_invincible` (default false) is set true in that same `/admin` update and cleared with `is_admin`. Reducer `toggle_admin_invincible` flips it for an online admin. `monster_attack_player` leaves health unchanged while the caller is an admin and `is_invincible` is true. `damage_player` still applies, including the `DamageLocalPlayer` console command. Reducer `clear_loot_chests` deletes every `loot_chest` row, plus the private claim and close-timer rows. Only an online admin can call it. Reducer `spawn_monster(kind)` inserts a monster 200 cm along the admin's facing, 70 cm above the ground. Kind `0` is `BP_ChestMonster` and kind `1` is `BP_GhostFish`. Reducer `clear_monsters` deletes every monster, plus pending corpse timers, attack-hit cooldowns, and private `monster_forced_aggro` rows. The chase timer stays. `start_loot_chest(chest_id, spawns, spawn_distance)` still starts the solve. On a new solve it inserts one Ghost Fish (`kind` 1) per entry in `spawns`, at most 8. `spawn_distance` and the list length come from that chest rarity on `DA_MiniGameSettings`: Common 1 at 1000 cm, Rare 3 at 1500, Legendary 5 at 2000, Custom 2 at 100. The server clamps distance to 100–50000 cm. The client traces WorldStatic for a floor whose normal faces up at evenly spaced angles and sends those points. The server accepts a point only when its horizontal distance is within 50 cm of the clamped distance and its height is within 3000 cm of the chest, then adds 70 cm. Otherwise it places that fish on the ring at a spaced angle and the chest height plus 70 cm. Private `monster_forced_aggro` stores the solver name on each of those fish. `monster_tick` chases that online player from any distance until another living online player is inside the kind's default detection range, then deletes the aggro row and returns to closest-player detection. An offline solver keeps the row, and the fish waits until that player is online again. Reducer `spawn_loot_chest(rarity)` requires the caller to be online and `is_admin`. Rarity is `0`–`3` (Common, Rare, Legendary, Custom). The new closed chest is inserted 200 cm along the caller's yaw, at the feet (`position.z - 96`). Clients spawn it from `loot_chest` like any other chest. `set_player_typing` writes `is_typing` for the logged-in caller. Disconnect sets `online` false and clears `is_attacking` and `is_typing`. Login clears `is_typing`. `damage_player` subtracts health from the logged-in caller and clamps it at 0. At 0 it inserts a private `player_respawn_timer` row for 1 second later. `respawn_player` then sets health to 100 and the transform to `(0, 0, 0)` with a zero rotator. That unset transform is the default spawn: every client replaces it with the placed `Lvl_Main` pawn (the spawn anchor) and then the local client publishes that world position. A login while health is already 0 schedules the same timer. Transform updates are ignored while health is 0. Clients only render health. `login` creates the row only for a new username and stores the chosen role; an existing account keeps its role. `UTheGoldenAgePlayerSync` subscribes, spawns `BP_Hero` or `BP_Explorer`, and possesses the local pawn. Public `monster` rows keep `kind` (`0` Chest Monster, `1` Ghost Fish), spawn transform, live transform, `is_attacking`, `loop_attack`, `health` (default 100), `detection_range`, `attack_range` (default `0` = use kind defaults in `monster_tick`), and `attack_damage` (default 15). `monster_attack_player(target_monster_id)` requires login; the server checks `is_attacking`, horizontal range, and a private cooldown, then subtracts `attack_damage` from the caller's player row. It does nothing to health when that caller is an admin with `is_invincible` true. `damage_monster(target_id, amount)` requires login, subtracts health, and clears attack flags at 0. It then inserts a private `monster_corpse_timer` for 3 seconds. `remove_monster_corpse` deletes that monster row. `monster_tick` skips rows with `health <= 0`. There is no owner. Private `monster_tick_timer` holds one `ScheduleAt` interval of 50 ms and calls `monster_tick` only while a player is online. When that tick finds no `player.online` row, it clears leftover attack flags and deletes the timer row. Both `login` paths call `EnsureMonsterTick`, which inserts the interval again if the table is empty. `init` still inserts it once; the next idle tick removes it. Player and monster respawn timers are independent and are not deleted. While the schedule is running, `monster_tick` chases the closest online player in a straight line. It writes a row only when position, yaw, or the attack flags change. Chest Monster: detection and attack 500 cm, speed 0, turn 480 deg/s. Ghost Fish: detection 250, attack and stop 120, speed 250, turn 480. `loop_attack` is true only while the target is inside that attack range. `seed_monsters` and `ensure_monster_tick` insert their rows only when the matching table is empty. `init` calls both, but `init` does not re-run on an existing database. Removing `owner` could not be migrated, so the 2026-11-09 publish used `--delete-data=on-conflict` and wiped player accounts. `init` then seeded both monsters and the tick. A client built before this schema cannot connect until it is regenerated and recompiled.
- Local **unreal-mcp** server for editor automation via MCP (developer machine setup; optional).
- Android File Server plugin settings exist in `DefaultEngine.ini` (editor/deploy aid); treat credentials in ini as **environment secrets** — do not copy tokens into this document.

---

## C. Project Structure

### Root layout (important paths)

| Path | Purpose |
|------|---------|
| `TheGoldenAge.uproject` | Project definition, modules, enabled plugins |
| `Source/` | C++ game module and UBT target files |
| `Config/` | Default engine, game, input, editor settings |
| `Content/` | Game assets. `.uasset`, `.umap`, and `.png` files in Git are LFS pointers. |
| `.gitattributes` | Git LFS pointer rules for UE and media binaries |
| `.gitignore` | UE generated dirs + local IDE/MCP exclusions. `.cursor/*` is ignored; `.cursor/rules/` is tracked. |
| `Plugins/` | **Absent** — no project-local plugins |
| `Binaries/`, `Intermediate/`, `Saved/`, `DerivedDataCache/` | Generated / local (largely gitignored) |
| `TheGoldenAge.sln` / `.slnx`, `Automation_TheGoldenAge.sln(x)` | Generated IDE solutions |
| `.idea/` | JetBrains Rider metadata (partially tracked) |

### Content organization

| Path | Notes |
|------|--------|
| `Content/_Main/Lvl_Main.umap` | **Game default map** and **editor startup map** (only level in `_Main`) |
| `Content/_Main/Blueprint/` | Gameplay Blueprints. `BP_ChestMonster` (`Trap`), `BP_GhostFish` (`Ghost`), `BP_Hero` (`Hero`), `BP_Explorer` (`Explorer`). Swarm08 idle/attack assets remain. |
| `Content/_Main/Input/` | `IA_Move`, `IMC_Default`, and other Enhanced Input assets. |
| `Content/MonsterForSurvivalGame/` | Imported monster pack (Polyart and PBR meshes, skeletons, physics assets, animations). **Tracked with Git LFS.** |
| `Content/RPGHeroSquad/` | Imported character/animation content (Fab-style tree). **Tracked with Git LFS.** Verify licenses/attribution before shipping. |
| `Content/Collections/` | Present; no game assets verified on disk |
| `Content/Developers/` | Per-developer editor folders (standard UE) |

### Source layout

```
Source/
  TheGoldenAge.Target.cs
  TheGoldenAgeEditor.Target.cs
  TheGoldenAge/
    TheGoldenAge.Build.cs
    Public/Character/   TheGoldenAgePlayerCharacter, TheGoldenAgeMonster, TheGoldenAgeChestMonster, TheGoldenAgeGhostFish
    Private/Character/  matching .cpp
    Public/Game, Public/Player, Public/UI, Public/Spacetime, Public/ModuleBindings
    Private/            matching .cpp
```

### Files to read before significant changes

1. `TheGoldenAge.uproject` — modules and plugins  
2. `Source/TheGoldenAge/TheGoldenAge.Build.cs` — module dependencies  
3. `Config/DefaultEngine.ini` — maps, rendering, redirects from `TP_Blank`  
4. `Config/DefaultInput.ini` — Enhanced Input defaults  
5. `Config/DefaultGame.ini` — project ID, any game-specific CVars  
6. `PROJECT_CONTEXT.md` (this file) — including [Gameplay design requirements](#gameplay-design-requirements) before gameplay work  

### Project rename lineage

`Config/DefaultEngine.ini` contains active game name redirects:

- `TP_Blank` → `/Script/TheGoldenAge`
- `/Script/TP_Blank` → `/Script/TheGoldenAge`

Indicates origin from the **TP_Blank** template, not necessarily the full Third Person gameplay template.

---

## D. Technical Implementation

### Game module (`TheGoldenAge`)

**Implementation:** Primary game module plus gameplay classes listed above.

- **Build settings:** `BuildSettingsVersion.V7`, `IncludeOrderVersion.Unreal5_8` (in target `.cs` files).
- **Public dependencies:** `Core`, `CoreUObject`, `Engine`, `InputCore`, `EnhancedInput`, `SpacetimeDbSdk`, `AIModule`, `NavigationSystem`. A `Build.cs` module change is not picked up by Live Coding. Close the editor and compile `TheGoldenAgeEditor` after this dependency change.
- **Private dependencies:** none.
- **Pattern for future work:** Add gameplay classes under `Source/TheGoldenAge/`, update `Build.cs` when adding modules (e.g. Slate, OnlineSubsystem), regenerate project files.

### Maps and default play

| Setting | Value |
|---------|--------|
| `GameDefaultMap` | `/Game/_Main/Lvl_Main` |
| `EditorStartupMap` | `/Game/_Main/Lvl_Main` |
| `GlobalDefaultGameMode` | `/Script/TheGoldenAge.TheGoldenAgeGameMode` |

**Lvl_Main (verified at high level):** Template lighting stack, `PlayerStart`, floor mesh, sky — suitable as a greybox empty stage. `NavMeshBoundsVolume_0` covers the floor, from about -4200 to 4200 cm in X and Y and from -800 to 1200 cm in Z. `RecastNavMesh-Default` is in the level.

### Input stack

- `DefaultPlayerInputClass` → `EnhancedPlayerInput`
- `DefaultInputComponentClass` → `EnhancedInputComponent`
| Asset / setting | Path / behaviour |
|-----------------|------------------|
| `IA_Move` | `/Game/_Main/Input/IA_Move` — `Axis2D` |
| `IA_Attack` | `/Game/_Main/Input/IA_Attack` — `Boolean`; `IMC_Default` maps **Left Mouse Button** |
| `IMC_Default` | `/Game/_Main/Input/IMC_Default` — WASD authored on the asset (`IA_Move`: W swizzle YXZ, S swizzle YXZ then negate, A negate, D none) |
| Bind | `IA_Move` → `Move`; `IA_Attack` → `Attack` (`Started`, Hero only); `IA_Look` / `IA_CameraRotate` → camera |
| Context | Added in `ATheGoldenAgePlayerController` on possess |

**Planned:** mouse ground targeting on Player Controller; combat actions — not implemented.

### Player character and battle locomotion animations

**Playable pawns:** `BP_Hero` and `BP_Explorer` (children of `ATheGoldenAgePlayerCharacter`).

**Locomotion logic:** each mesh uses its Anim Blueprint (`AnimationBlueprint` mode). C++ does not swap sequences. Idle when speed is below `MinMovingSpeed` (default 10). The local pawn uses `CharacterMovement` velocity. Other online pawns are transform-snapped by `UTheGoldenAgePlayerSync` with movement simulation disabled, so their actor tick stays on and locomotion uses a velocity derived from position deltas (`RemoteIdleGraceSeconds` holds the last move clip between snaps; jumps over `RemoteTeleportDistance` do not count as steps). Direction and play rate use the same rules for the local and remote pawn. Camera and movement-facing still run only on the locally controlled pawn.

Each tick the character writes `BattleMoveDirection`, `LocomotionPlayRate`, and `bIsDead` on the Anim Instance. Heroes drive `bIsAttacking` until `Anim_Attack01_TinyHero` finishes. The local Hero starts attacks from input; other clients start the same presentation when `player.is_attacking` goes true on the row. The local client publishes `is_attacking` with `update_player_transform` (10 Hz and immediately on attack start/end). It also calls `SetPlayRate` on every sequence player: a clip whose name contains `Idle`, `Die`, or `Attack` stays at rate 1, and the others use the speed scale. The Anim Graph pins are the ones that actually play. When `bIsDead` is true, `ABP_Hero` plays `Anim_Die01_TinyHero` once and `ABP_Explorer` plays `Anim_DieA_AnimalHero` once. The sequence player does not loop, so the last frame holds. Movement stops on that pawn. Every client applies `player.health`, so a death is visible on every client that has the row. One second later health is 100 again, `bIsDead` clears, and the pawn is teleported to the level spawn anchor with walking re-enabled on the owning client.

**Offline presence** uses the same die clips, but C++ plays them on the skeletal mesh in single-node mode so the Anim Blueprint does not restart them. `UTheGoldenAgePlayerSync` calls `ApplyServerPresence` from the `player.online` flag. The subscription snapshot does not play a transition: offline pawns are pinned to the last frame, online pawns stay on the Anim Blueprint. After that, `online` false→true plays `Anim_GetUp_TinyHero` or `Anim_DieRecover_AnimalHero` once (about 0.83 s and 1.17 s) and then restores the Anim Blueprint. `online` true→false plays `Anim_Die01_TinyHero` (0.5 s) or `Anim_DieA_AnimalHero` (about 1.17 s) once and holds the last frame until the next login. A brand-new account insert is a live login, so that pawn plays get-up once too. Disconnect also clears `is_attacking` so the body does not resume an attack on the next login. Health 0 still owns the Anim Blueprint die pose, including a login while that respawn timer is running.

| `BattleMoveDirection` | `ABP_Hero` clip | `ABP_Explorer` clip |
|-----------------------|-----------------|---------------------|
| `0` None (not moving) | `Anim_Idle_Battle_TinyHero` | `Anim_Idle_Battle_AnimalHero` |
| any other value (moving) | `Anim_MoveFWD_Battle_InPlace_TinyHero` | — |
| `1` dominant +Y (forward) | same forward clip | `Anim_SprintForwardBattle_IP_AnimalHero` |
| `2` dominant −Y (backward) | same forward clip | same sprint |
| `3` dominant −X (left) | same forward clip | same sprint |
| other, including `4` right (dominant +X) | same forward clip | same sprint |

The character still records the dominant axis in `BattleMoveDirection`. `ABP_Hero` only tests zero against any other value, so strafe and backpedal use the forward in-place clip. `ABP_Explorer` still has a pose per value, and every one of those poses is the same sprint. Play rate is speed / `AnimPlayRateReferenceSpeed` (default 300), clamped to 0.6–1.4. Idle and the move clip blend for 0.1 s. Adding an enum value in front of `Right` changes the bytes `ABP_Explorer` compares.

**Equipment (sword/shield):** attached to skeleton sockets (`Weapon_R` sword, `Weapon_L` shield) manually in `BP_TinyHeroPolyart` (editor). No C++ attachment code (the earlier `AttachEquipmentToSockets` startup code was removed, per the no-startup-configuration rule).

**Input mapping:** WASD rows live on `IMC_Default` (saved asset). `IA_Move` is Axis2D (X = right, Y = forward): W swizzle `YXZ`, S swizzle `YXZ` then negate, A negate, D no modifier. The controller does not rewrite mappings at runtime. `IA_Move` is also resolved in `SetupPlayerInputComponent`, since possess can run before `BeginPlay`.

**Facing:** interpolates yaw toward velocity while moving; idle keeps last rotation; **no** mouse-driven facing.

### Rendering (project defaults)

Notable settings in `DefaultEngine.ini` (affect performance and look globally):

- Dynamic GI: Lumen (`r.DynamicGlobalIlluminationMethod=1`)
- Reflections: Lumen (`r.ReflectionMethod=1`)
- Nanite enabled for project
- Ray tracing and path tracing enabled at project level
- Static lighting disabled (`r.AllowStaticLighting=False`)
- Windows default RHI: DX12, shader model 6

**Constraint:** These are **aggressive defaults** for an empty project; shipping targets may need tuning later.

### Editor / AI tooling plugins

Enabled in `.uproject` for editor and MCP workflows:

- `ModelingToolsEditorMode` (Editor-only allow list)
- `MCPClientToolset`, `ModelContextProtocol`, `Terminal`, `EditorToolset`

These support **editor automation**, not packaged game features, unless explicitly used in content pipelines.

### Data flow

Player and monster state are SpacetimeDB rows. The local client simulates its own pawn and writes that transform through `update_player_transform`. The module simulates monsters in `monster_tick`. Every client spawns monster actors from the subscribed rows and interpolates them. Unreal replication is not used.

Future systems should document:

- Save game objects / subsystems  
- Asset manager rules if using streamed content  

---

## E. Development Conventions and Rules

### Established (observed in repo)

| Area | Convention |
|------|------------|
| **Project / module name** | PascalCase: `TheGoldenAge` |
| **Content root for maps** | `Content/_Main/` with prefix `Lvl_` for levels (e.g. `Lvl_Main`) |
| **C++ module** | Single primary module matching project name |
| **Copyright header** | Epic template style in `Source/` files |
| **Build.cs comments** | Epic template pattern for optional Slate / OnlineSubsystem |
| **Git** | Standard UE `.gitignore` (binaries, intermediate, saved, etc.) |

### Adopted design conventions (2026-11-08)

Documented in [Gameplay design requirements](#gameplay-design-requirements); apply to new gameplay work:

| Area | Convention |
|------|------------|
| **C++ vs Blueprint** | Core gameplay and reusable systems in C++; Blueprint children for configuration and designer-facing behaviour |
| **Input** | Enhanced Input only; modular targeting (Controller) vs rotation/movement (Character) vs abilities (combat system) |
| **Code quality** | Epic naming/macros; focused classes; minimal unnecessary Blueprint exposure; consider multiplayer |
| **Content folders** | Group by system under `Content/_Main/`. Input assets in `Input/` (`IA_*`, `IMC_*`). Gameplay Blueprints in `Blueprint/` (`BP_*`). |
| **Configuration vs runtime code** | Configure content (socket attachments, mappings, defaults) in assets via MCP or manual editor steps — **not** in startup code. If MCP can't do it, instruct the user to configure it manually. See [While making changes](#while-making-changes) #7. |

### Not yet established

- **Content folder taxonomy** beyond `_Main/Input`, `_Main/Blueprint`, `RPGHeroSquad/`, and `MonsterForSurvivalGame/` (e.g. `Characters`, `UI`) — **not present**.
- **Coding standard automation:** `.editorconfig` / clang-format — **not added** (still follow Epic C++ style manually).
- **Camera class naming/location** — decide when first camera C++ or Blueprint is added.

### Plugin and dependency management

- Add engine plugins via `TheGoldenAge.uproject` `Plugins` array with explicit `Enabled` and `TargetAllowList` when editor-only.
- Add module dependencies in `TheGoldenAge.Build.cs`; avoid enabling Online/Steam until multiplayer design exists.

### Multiplayer considerations (future)

None active. If added: enable appropriate `OnlineSubsystem`, define server travel defaults, replication on game state classes, and update this section before implementation.

### Build and testing

| Step | Notes |
|------|--------|
| **Generate project files** | Right-click `.uproject` or use UE batch files |
| **Build** | `TheGoldenAgeEditor` Win64 target (primary dev platform per artifacts). **The user runs Live Coding manually** after each implementation task. Agents do not compile (see [After making changes](#after-making-changes)). |
| **Run** | Editor PIE on `Lvl_Main` |
| **Automated tests** | **None** in repo |
| **CI** | **None** configured |

**IDEs observed:** Visual Studio (`.vsconfig`), JetBrains Rider (`.idea/`, Rider project files under `Intermediate/ProjectFiles/.Rider/`).

---

## F. Current Development Status

### Completed (verified)

- [x] UE 5.8 C++ project created and renamed to TheGoldenAge (`TP_Blank` redirects)
- [x] Primary game module compiles (`TheGoldenAge`)
- [x] Default map `Lvl_Main` set for game and editor
- [x] Enhanced Input set as default input classes
- [x] High-end rendering defaults configured (Lumen/Nanite/RT)
- [x] MCP-related engine plugins enabled for editor tooling
- [x] Initial git commit (`3fc9962`)
- [x] **Player movement** — `BP_Hero` and `BP_Explorer`, camera-relative WASD, top-down camera, battle in-place locomotion through `ABP_Hero` and `ABP_Explorer` (2026-11-09)

### In progress

- **None documented in codebase** (no TODO/FIXME in `Source/`).

### Planned gameplay (design documented, not coded)

See [Gameplay design requirements](#gameplay-design-requirements). Next steps (flexible):

- [ ] Player Controller — cursor → ground-plane targeting API
- [ ] Combat rotation via `RequestFaceDirection` / ability system
- [x] Hero attack `IA_Attack` + left mouse (2026-11-09)
- [ ] Additional skill `InputAction`s and mouse bindings
- [x] Chest Monster animation — `ABP_ChestMonster` (idle / Attack 01). Hero and Explorer locomotion use `ABP_Hero` and `ABP_Explorer`.

### Partially implemented

| Item | Done | Outstanding |
|------|------|-------------|
| GameMode / pawn / input / locomotion | See [Completed](#completed-verified) | Combat, targeting, additional anims |
| Enhanced Input stack | `IA_Move`, `IA_Attack`, `IMC_Default`, C++ bindings | Ground targeting; Explorer attack if needed |
| Third-party hero content | Wired to `BP_TinyHeroPolyart` and stored with Git LFS | Tune capsule vs mesh offset if needed |
| Monsters | Hero sees `Ghost`, Explorer sees `Trap`. Server `health`, health bar. Death is permanent; the body is deleted after 3 seconds. Attack overlap calls `monster_attack_player`; damage from `attack_damage` (default 15). Test with `DamageMonster`. Chase at 20 Hz while a player is online; the schedule is deleted when the world is empty and restored on `login` | Die AnimGraph blend must be wired on `ABP_ChestMonster` / `ABP_GhostFish`. `BP_Swarm08` has no server id. |
| Player health | `player.health` on the server, bar under the feet, die clip once in `ABP_Hero` / `ABP_Explorer`. One second after 0, full health at the level spawn anchor. Monsters deal damage through `monster_attack_player`. An admin starts with `is_invincible` true; `=` toggles it. While it is true, monster hits do not reduce health | Console `DamageLocalPlayer` still damages an invincible admin. |

### Known issues / technical debt

| Item | Severity | Notes |
|------|----------|--------|
| Monster hit validation | Low | `monster_attack_player` trusts client overlap timing; the server enforces range, attacking state, and cooldown only. `damage_player` still trusts the caller's amount for console tests. |
| CommonUI settings without plugin enable | Low | May confuse; verify before UI work |
| Aggressive RT/Lumen defaults | Low | May hurt perf on low-end hardware during prototyping |
| `DefaultEditor.ini` empty | Low | Harmless |
| MCP / IDE local config | Info | `.cursor/`, `.vscode/`, `.codex/`, etc. — **gitignored** (was untracked) |
| `.idea/` still in Git history | Medium | Added to `.gitignore`; remove from index with team agreement (see [Git, Git LFS, and Asset Management Guidelines](#git-git-lfs-and-asset-management-guidelines)) |
| Early map blobs outside LFS | Low | Two historical `.umap` versions (~50 KB total) predate LFS. `HEAD` maps are LFS pointers. Do not rewrite history unless the team agrees. |

### Placeholder / incomplete

- Entire gameplay layer is **placeholder** (engine defaults only).

### Outstanding decisions

| Decision | Notes |
|----------|--------|
| Game genre, camera, core loop | **Decided** — 3D top-down action RPG. **Locomotion implemented**; combat loop not started. |
| C++ vs Blueprint split | **Decided** — C++ foundation, Blueprint customization (see [C++ and Blueprint development philosophy](#c-and-blueprint-development-philosophy)) |
| Multiplayer scope | **Undecided** (no net config); new gameplay code should avoid unnecessary single-player assumptions |
| Whether to adopt CommonUI | **Undecided** |
| Target shipping platforms beyond Desktop | **Undecided** |

---

## G. Important Technical Decisions

| Date | Decision | Reasoning | Alternatives | Affected systems |
|------|----------|-----------|--------------|------------------|
| Unknown (template) | Use **C++ primary game module** `TheGoldenAge` | Standard blank C++ template | Blueprint-only project | Build, all future C++ code |
| Unknown (template) | **Enhanced Input** as default | UE modern input path; reflected in Build.cs + DefaultInput.ini | Legacy input mappings | Player input |
| Unknown (config) | **Lvl_Main** as default game/editor map | Central main level under `Content/_Main/` | Other maps | Maps, PIE, packaging |
| Unknown (config) | **Lumen + Nanite + RT** project renderer settings | UE 5.8 template-style defaults | Scalable/mobile-first renderer profile | Performance, art pipeline |
| 2026-11-08 | Maintain **`PROJECT_CONTEXT.md`** as shared agent/developer knowledge base | Multi-agent continuity and onboarding | Wiki-only or no doc | Process / all systems |
| 2026-11-08 | **3D top-down action RPG** direction (*Hades*-style camera; MOBA-inspired targeting) | Establishes consistent vision for camera, movement, facing, and future combat | Third-person action, twin-stick without ground targeting, etc. | Camera, Character, Input, combat (future) |
| 2026-11-08 | **Enhanced Input only** for player controls; modular targeting architecture | UE modern input; separates movement, cursor target, and abilities | Legacy mappings; cursor-driven locomotion rotation | Player Controller, Character, Input assets |
| 2026-11-08 | **C++ core + Blueprint children** for customized gameplay | Performance and reuse in C++; designer iteration in BP | Blueprint-only or duplicated logic in both layers | All future gameplay classes |
| 2026-11-08 | Chest Monster clips live in **`ABP_ChestMonster`** | Gameplay sets `bIsAttacking`; the AnimGraph chooses and blends clips so later attacks are added there | Keep swapping `UAnimSequence` on a single-node mesh | Chest Monster, animation |
| 2026-11-09 | Hero and Explorer locomotion clips live in **`ABP_Hero`** and **`ABP_Explorer`** | The character writes `BattleMoveDirection` and `LocomotionPlayRate`. New clips are added in the Anim Graph. The byte values match `ETheGoldenAgeBattleMoveDirection` | Keep swapping sequences on a single-node mesh, or a C++ Anim Instance parent | `BP_Hero`, `BP_Explorer` |
| 2026-11-09 | Hero movement plays only the **forward** in-place clip | `ABP_Hero` uses idle when `BattleMoveDirection` is 0 and `Anim_MoveFWD_Battle_InPlace_TinyHero` for every other value | Keep the four directional hero clips in the blend | `ABP_Hero` |
| 2026-11-09 | Finish the current Attack 01 cycle by clearing **`bLoopAttack`** | The attack sequence player stops wrapping and holds its last frame; `bIsAttacking` then selects idle. Re-entering range sets `bLoopAttack` true again | State-machine transition, or cutting to idle on the frame the player leaves | Chest Monster, `ABP_ChestMonster` |
| 2026-11-09 | Monster sight uses actor tags; detection stays on **`Player`** | `hero` sees `ghost`, `explorer` sees `trap`. Both creatures also have `monster`. Detection does not read role tags. | Per-role monster classes, or hiding by collision channel | `ATheGoldenAgeMonster`, `BP_Hero`, `BP_Explorer`, `BP_ChestMonster`, `BP_GhostFish` |
| 2026-11-09 | Swarm08 reuses **`ATheGoldenAgeChestMonster`** | Idle/attack detection is the same; only the mesh and Anim Blueprint differ. The C++ class already finds a sequence whose name contains `Attack` | A new Swarm C++ class that copies the same tick logic | `BP_Swarm08`, `ABP_Swarm08` |
| 2026-11-09 | Ghost Fish is **`ATheGoldenAgeGhostFish`**, a child of the monster base | The Blueprint can diverge from the Chest Monster later. Current tick logic is a copy: face the closest player and drive `bIsAttacking` / `bLoopAttack` | Keep `BP_GhostFish` on `ATheGoldenAgeChestMonster`, or inherit Ghost Fish from the Chest Monster class | `BP_GhostFish`, `ABP_GhostFish` |
| 2026-11-09 | Monsters persist in the SpacetimeDB **`monster`** table; one client claims and drives each row | Spawn points survive without placed actors. The first logged-in client with a player in range owns the logic and reports at 100 Hz only when transform or attack state changes. Other clients snap. Disconnect releases the claim | Every client simulates, or one client drives every monster | `spacetimedb/src/lib.cpp`, `UTheGoldenAgeMonsterSync`, `ATheGoldenAgeMonster`, `Lvl_Main` |
| 2026-11-09 | Monster transforms report at **20 Hz** with a movement threshold; other clients interpolate yaw | A turning monster was sending `update_monster` on every 10 ms check. Attack flags stay immediate. Position and yaw wait 0.05 s and a 10 cm or 5 degree change. Remote clients turn toward the latest yaw at `FacingTurnRate` instead of snapping | Keep monster reports on the player 100 Hz interval | `ATheGoldenAgeMonster`, Chest Monster, Ghost Fish |
| 2026-11-09 | Ghost Fish chase runs only on the client that owns the row, through `ATheGoldenAgeMonsterAIController` | Path following is local. `update_monster` already carries the transform. Other clients keep teleporting, so they do not also run movement. The fish stops at `AcceptanceRadius` or when the player is off the NavMesh | Every client pathfinds, or a Behavior Tree on the monster | `ATheGoldenAgeGhostFish`, `ATheGoldenAgeMonsterAIController`, `Lvl_Main` |
| 2026-11-09 | Ghost Fish attack uses **`AttackRange`**, separate from detection | Detection starts the NavMesh chase and the server claim. The swing starts only inside `AttackRange`, so the fish can close distance before attacking. The Chest Monster still attacks at detection range | One range for both chase and attack | `ATheGoldenAgeGhostFish` |
| 2026-11-09 | Passive Ghost Fish clients **lerp** each server position | The owner still pathfinds. Other clients only receive a new position at 20 Hz after a 10 cm move, and teleporting those samples looks stepped. Each sample plays from the current visual position over the gap since the previous one, clamped to 0.05–0.15 s. A gap of 500 cm or more still snaps. The Chest Monster keeps snapping | Extrapolate with dead reckoning, or run the NavMesh chase on every client | `ATheGoldenAgeMonster`, `ATheGoldenAgeGhostFish` |
| 2026-11-09 | Revert passive Ghost Fish position **lerp** | Other clients teleport to each reported position again and still turn toward the latest yaw. The owning client still pathfinds | Keep the 0.05–0.15 s position lerp | `ATheGoldenAgeMonster`, `ATheGoldenAgeGhostFish` |
| 2026-11-09 | Player health stays **local**; death clips live in the Anim Blueprints | `UTheGoldenAgeHealthComponent` is not a server row. `ABP_Hero` and `ABP_Explorer` already own clip choice, so `bIsDead` selects the imported die sequence with loop off | Sync health on the `player` table, or play the die clip from C++ with `PlayAnimation` | Player, `ABP_Hero`, `ABP_Explorer`, UI |
| 2026-11-09 | Player **health is a server column** | `damage_player` writes `player.health`. Every client copies that value onto the pawn, so the bar and the die clip match. Existing rows keep 100 through the column default | Keep health local, or let the client write the new total | `player`, `UTheGoldenAgePlayerSync`, health component |
| 2026-11-09 | Death respawns after **1 second** at the level spawn anchor | `player_respawn_timer` is private and one-shot. The row is cleared to the unset transform, which clients already treat as the placed pawn in `Lvl_Main`. The server does not store that actor's coordinates | A stored spawn point on the player row, or a client-side timer | `respawn_player`, `UTheGoldenAgePlayerSync`, `ATheGoldenAgePlayerCharacter` |
| 2026-11-09 | Monsters are **server-authoritative**; clients only render | One owner client made every other player see a lagged chase. `monster_tick` at 20 Hz writes the row. Straight-line movement avoids a server NavMesh for this prototype. Clients interpolate the same samples, so nobody is the owner | Keep claim-and-relay, or export the NavMesh into the module | `spacetimedb/src/lib.cpp`, `ATheGoldenAgeMonster`, `UTheGoldenAgeMonsterSync` |
| 2026-11-09 | Agents **run `spacetime` CLI commands** when a change needs them | Publish, generate, and call stay in the same session as the code change. Unreal Live Coding stays manual | Tell the user the command and wait | `spacetimedb/`, agent workflow |
| 2026-11-09 | `monster_tick` **stops when nobody is online** | An empty world still paid for 20 reducer calls per second. The idle tick clears attack flags once, then deletes `monster_tick_timer`. `login` calls `EnsureMonsterTick`. Respawn timers stay scheduled | Leave the 20 Hz interval running and return early | `monster_tick`, `login` |
| 2026-11-09 | Pawn and monster Blueprints are **hard `UPROPERTY` references** on the game mode | `LoadClass` / `LoadObject` string paths are not cook dependencies, so a packaged client never received `BP_ChestMonster` or `BP_GhostFish`. `ConstructorHelpers` on `ATheGoldenAgeGameMode` fills `TSubclassOf` properties. Input actions and `IMC_Default` stay on their existing component properties the same way. Runtime code reads the property. | `DirectoriesToAlwaysCook`, or a soft path loaded at spawn | Packaging, `ATheGoldenAgeGameMode`, player sync, monster sync |
| 2026-11-08 | Track UE/media binaries with **Git LFS** via `.gitattributes` | Prevent repo bloat; consistent clones for team/agents | Vendor Perforce / plain Git blobs | Git, `Content/`, CI |
| Recent (dev env) | Enable **MCP / Editor toolset** plugins in `.uproject` | AI-assisted editor workflows | Manual editor-only workflow | Editor, not packaged game |
| 2026-12-05 | A chest solve spawns a **Ghost Fish** 4000 cm away, forced onto the solver | The server has no collision, so the solving client traces a walkable floor on that ring and `start_loot_chest` places the fish. Private `monster_forced_aggro` ignores detection range until another living player enters the kind default (Ghost Fish 250 cm). The fish still does not path around walls, and it keeps its spawn height | Spawn at the chest, or give every client a NavMesh | `start_loot_chest`, `monster_tick`, `ATheGoldenAgeLootChest` |
| 2026-12-05 | An **admin** sees every monster and every chest | `player.is_admin` bypasses the Hero/Explorer filters on the local viewer. That player can also call `start_loot_chest`. Disconnect still clears `is_admin`. | A separate admin pawn, or a client-only flag | `ATheGoldenAgeMonster`, `ATheGoldenAgeLootChest`, `start_loot_chest` |
| 2026-12-05 | Loot chests are **Explorer-only** to see and unlock | A Hero still blocks on the chest mesh. The mesh, custom-depth outline, and **Unlock: E** stay hidden for that viewer. `start_loot_chest` rejects `player.role` other than Explorer (`1`). | Hide the actor by turning collision off, or filter chests only in the widget | `ATheGoldenAgeLootChest`, `start_loot_chest` |
| 2026-12-05 | Loot-chest highlight is **`M_ChestOutline`**, a custom-depth post process | `M_Outline` extrudes along split vertex normals, so the lava chest shell breaks into bits. `ChestMesh` writes custom depth. `M_ChestOutline` draws the ring where custom depth jumps. Color is one parameter set from the chest rarity. `r.CustomDepth=1`. Custom stencil sampling dirtied the screen edge, so the ring does not read stencil. `PP_ChestOutline` in `Lvl_Main` is unbound. | Inverted-hull overlay, or a stencil color (`r.CustomDepth` 3) | `BP_LavaChest`, `M_ChestOutline`, `Lvl_Main` |

**Reconsideration policy:** If reversing a decision (e.g. disabling Lumen for shipping), add a new row here with rationale; do not delete historical rows.

---

## H. Development Change Log

Entries are **newest first**. Preserve all history.

### 2026-12-06 — Admin invincible toggle

| Field | Detail |
|-------|--------|
| **Summary** | `/admin` sets `player.is_invincible` true. `=` calls `toggle_admin_invincible` and flips that flag. `monster_attack_player` does not reduce health while the caller is an admin and the flag is true. Disconnect clears both `is_admin` and `is_invincible`. |
| **Files / systems** | `spacetimedb/src/lib.cpp` (`is_invincible`, `toggle_admin_invincible`, `monster_attack_player`). `IA_ToggleInvincible` mapped to `=`. `ATheGoldenAgePlayerCharacter`, `ATheGoldenAgePlayerController`, `UTheGoldenAgePlayerSync`. |
| **Reason** | Admins need to stand in monster attacks without dying, and turn that off to test damage. |
| **Follow-up** | Published to `maincloud` database `c2009abca22226b9b908c5d99782eb9da9ffa21e9de7158c7f17a6c84c3d5b13` with unoptimized `spacetimedb/build/lib.wasm`. `wasm-opt` still emits a module this CLI cannot parse. Migration added `player.is_invincible` default false and kept existing rows. `spacetime generate` rewrote bindings and wrote `Source/TheGoldenAge/TheGoldenAge.cpp` and `TheGoldenAge.h` again; those copies were deleted. Live Coding, then restart PIE. Send `/admin`. Chat should say you start invincible. Let a monster hit you: the health bar should stay full. Press `=`. Chat should say you are vulnerable, and the next hit should reduce health. Press `=` again: hits should stop reducing health. A client that did not send `/admin` should not toggle. `DamageLocalPlayer` still reduces health while invincible. |

### 2026-12-06 — Chest timer ring is half size

| Field | Detail |
|-------|--------|
| **Summary** | The flair ring draws at 80 pixels, half of the previous 160. `BP_LavaChest` `TimerWidget` draw size matches. |
| **Files / systems** | `UTheGoldenAgeChestTimerWidget`, `ATheGoldenAgeLootChest`, `BP_LavaChest`. |
| **Reason** | The ring beside the chest was too large. |
| **Follow-up** | Live Coding, then PIE. Start a chest. The ring should be about half the previous size and still sit on the screen-right of the chest. |

### 2026-12-06 — Chest timer ring stays on the player's screen-right

| Field | Detail |
|-------|--------|
| **Summary** | The flair ring no longer uses the mesh's +Y side. While the unlock player is solving, it sits 60 cm past the chest along that player's camera right, at the chest's height, and the screen-space widget faces their camera. It follows the camera each tick. |
| **Files / systems** | `ATheGoldenAgeLootChest` (`PlaceTimerBesideChest`). |
| **Reason** | The ring was stuck on the chest mesh's right, so turning around put it on the far side of the chest. |
| **Follow-up** | Live Coding, then PIE. Start a chest and orbit the camera. The ring should stay on the right side of the screen beside the chest and keep facing you. |

### 2026-12-06 — Chest timer is the red flair ring

| Field | Detail |
|-------|--------|
| **Summary** | The green timer bar is gone. While a client is solving a chest, a screen-space ring sits 60 cm past the mesh's right edge. It crossfades `flair_circle_red_0` to `flair_circle_red_8` across that rarity's duration. Frame 0 is the empty ring at the start. Frame 8 is the full ring when time runs out. |
| **Files / systems** | `UTheGoldenAgeChestTimerWidget`, `UTheGoldenAgeChestUnlockWidget`, `ATheGoldenAgeLootChest`. Textures `Content/_Main/Assets/UI/Icons/Minigames/flair_circle_red_0` through `flair_circle_red_8`. |
| **Reason** | The chest timer should use the imported flair frames and sit beside the chest. |
| **Follow-up** | Live Coding, then PIE. Start a chest. The ring should appear on the chest's right, empty at the start, and fill smoothly until the round ends. The arrow row should no longer have a green bar under it. |

### 2026-12-06 — Chest direction icons are 1.5 times larger

| Field | Detail |
|-------|--------|
| **Summary** | Each chest sequence icon is 54 pixels, 1.5 times the previous 36. The timer bar is 580 pixels wide so it still spans a row of 10. The chest widget draw size is 600 by 360 so that row is not clipped. |
| **Files / systems** | `UTheGoldenAgeChestUnlockWidget`, `ATheGoldenAgeLootChest`, `BP_LavaChest` (`UnlockWidget` draw size). |
| **Reason** | The switch icons were too small on the chest prompt. |
| **Follow-up** | Live Coding, then PIE. Start a chest. Each direction icon should be about one and a half times the previous size, and a full row of 10 should stay on screen above the timer. |

### 2026-12-06 — Chest sequence uses switch direction icons

| Field | Detail |
|-------|--------|
| **Summary** | The chest unlock sequence draws the switch textures in `Content/_Main/Assets/UI/Icons/Minigames`. Unsolved steps use the outline icons. Each correct key swaps that step to the filled icon. A wrong key puts every step back on the outline. The green step borders are gone. The timer bar is unchanged. |
| **Files / systems** | `UTheGoldenAgeChestUnlockWidget`. Textures `switch_up`, `switch_down`, `switch_left`, `switch_right`, and the matching `*_outline` assets. Those textures use `TC_EditorIcon` and no mipmaps. |
| **Reason** | The sequence was text arrows. The imported switch art is the direction UI. |
| **Follow-up** | Live Coding, then PIE. Start a chest. The sequence should show outline switch icons. Each correct WASD press should fill that icon. A wrong key should return every icon to the outline. |

### 2026-12-06 — Dead monsters are removed after 3 seconds

| Field | Detail |
|-------|--------|
| **Summary** | `damage_monster` schedules private `monster_corpse_timer` for 3 seconds when health reaches 0. `remove_monster_corpse` then deletes the monster row. Clients destroy the actor. The monster does not respawn. |
| **Files / systems** | `spacetimedb/src/lib.cpp` (`damage_monster`, `remove_monster_corpse`, `clear_monsters`). |
| **Reason** | Dead bodies were staying in the world after respawn was removed. |
| **Follow-up** | Published to `maincloud` database `c2009abca22226b9b908c5d99782eb9da9ffa21e9de7158c7f17a6c84c3d5b13` with unoptimized `spacetimedb/build/lib.wasm`. Migration added private `monster_corpse_timer`. `spacetime generate` rewrote bindings and wrote `Source/TheGoldenAge/TheGoldenAge.cpp` and `TheGoldenAge.h` again; those copies were deleted. Live Coding, then restart PIE. Kill a monster. It should play the death pose, then disappear about 3 seconds later. It should not come back. |

### 2026-12-06 — Monsters do not respawn

| Field | Detail |
|-------|--------|
| **Summary** | `damage_monster` no longer schedules a respawn. A monster at 0 health stays dead at the place it fell. `respawn_monster`, `monster_respawn_timer`, and `monster_no_respawn` are removed. Player respawn is unchanged. |
| **Files / systems** | `spacetimedb/src/lib.cpp` (`damage_monster`, `clear_monsters`). |
| **Reason** | Monster respawn is turned off for now, including seeded monsters and admin spawns. |
| **Follow-up** | Published to `maincloud` database `c2009abca22226b9b908c5d99782eb9da9ffa21e9de7158c7f17a6c84c3d5b13` with unoptimized `spacetimedb/build/lib.wasm`. Migration removed private `monster_respawn_timer` and `monster_no_respawn`. Player rows were kept. `spacetime generate` deleted the unused timer types and wrote `Source/TheGoldenAge/TheGoldenAge.cpp` and `TheGoldenAge.h` again; those copies were deleted. No Live Coding is required. Restart PIE, kill any monster, and wait more than a second. It should stay on the death pose. Players still respawn. |

### 2026-12-06 — Chest Ghost Fish do not respawn

| Field | Detail |
|-------|--------|
| **Summary** | A Ghost Fish spawned by a chest unlock stays dead. `damage_monster` does not schedule `respawn_monster` when that fish's id is in private `monster_no_respawn`. Seeded monsters and monsters spawned with O or P still return after 1 second. |
| **Files / systems** | `spacetimedb/src/lib.cpp` (`monster_no_respawn`, `ScheduleMonsterRespawn`, `SpawnChestGhostFish`, `clear_monsters`). |
| **Reason** | Chest fish were using the same respawn as the permanent monsters, so a killed ambush fish came back at its ring point. |
| **Follow-up** | Published to `maincloud` database `c2009abca22226b9b908c5d99782eb9da9ffa21e9de7158c7f17a6c84c3d5b13` with unoptimized `spacetimedb/build/lib.wasm`. Migration created private `monster_no_respawn` and kept existing rows. `spacetime generate` rewrote bindings and wrote `Source/TheGoldenAge/TheGoldenAge.cpp` and `TheGoldenAge.h` again; those copies were deleted. No Live Coding is required for this server-only change. Restart PIE, start a chest, kill that Ghost Fish, and wait more than a second. It should stay on the death pose. Kill a seeded Ghost Fish or one spawned with O. That one should return after about 1 second. |

### 2026-12-05 — Chest rarity chooses Ghost Fish count and distance

| Field | Detail |
|-------|--------|
| **Summary** | A chest solve spawns Ghost Fish from that rarity. Common: 1 at 1000 cm. Rare: 3 at 1500 cm. Legendary: 5 at 2000 cm. Custom: 2 at 100 cm. Each rarity config on `DA_MiniGameSettings` stores `GhostFishCount` and `GhostFishSpawnDistance`. The fish are spaced around the chest. Each one chases the solver until another living player enters that fish's 250 cm detection range. |
| **Files / systems** | `UTheGoldenAgeMiniGameSettings`; `ATheGoldenAgeLootChest`; `UTheGoldenAgeLootChestSync`; `spacetimedb/src/lib.cpp` (`start_loot_chest`, `ChestFishSpawnPoint`). |
| **Reason** | Every chest was spawning one Ghost Fish at one shared distance. |
| **Follow-up** | Published to `maincloud` database `c2009abca22226b9b908c5d99782eb9da9ffa21e9de7158c7f17a6c84c3d5b13` with unoptimized `spacetimedb/build/lib.wasm`. No table migration. `spacetime generate` rewrote bindings and wrote `Source/TheGoldenAge/TheGoldenAge.cpp` and `TheGoldenAge.h` again; those copies were deleted. Live Coding, then restart PIE. Start a common, rare, legendary, and custom chest. The fish counts and distances should match the four defaults. An admin or a Hero can see them. |

### 2026-12-05 — Ghost Fish spawn distance is an editor setting

| Field | Detail |
|-------|--------|
| **Summary** | `DA_MiniGameSettings.GhostFishSpawnDistance` sets how far from a chest a solve spawns the Ghost Fish. Default stays 4000 cm. The server clamps the value to 100–50000 cm and still requires the traced point to sit on that ring. |
| **Files / systems** | `UTheGoldenAgeMiniGameSettings`; `ATheGoldenAgeLootChest`; `UTheGoldenAgeLootChestSync`; `spacetimedb/src/lib.cpp` (`start_loot_chest`). |
| **Reason** | The 4000 cm ring was a fixed constant, so designers could not tune it without a code change. |
| **Follow-up** | Published to `maincloud` database `c2009abca22226b9b908c5d99782eb9da9ffa21e9de7158c7f17a6c84c3d5b13` with unoptimized `spacetimedb/build/lib.wasm`. No schema change. `spacetime generate` rewrote bindings and wrote `Source/TheGoldenAge/TheGoldenAge.cpp` and `TheGoldenAge.h` again; those copies were deleted. Live Coding, then restart PIE. Open `Content/_Main/Assets/UI/DA_MiniGameSettings` and change **Ghost Fish Spawn Distance**. Start a chest. The fish should appear on the floor at that distance. |

### 2026-12-05 — Chest unlock spawns an aggroed Ghost Fish

| Field | Detail |
|-------|--------|
| **Summary** | Starting a loot-chest minigame inserts one Ghost Fish on solid ground 4000 cm from the chest. It chases the solver from any distance until another living online player walks inside the Ghost Fish default detection range (250 cm). After that, closest-player detection applies. A repeat start while that player is already solving does not spawn another fish. |
| **Files / systems** | `spacetimedb/src/lib.cpp` (`start_loot_chest`, `monster_tick`, private `monster_forced_aggro`); `ATheGoldenAgeLootChest`; `UTheGoldenAgeLootChestSync`; generated `StartLootChest` bindings. |
| **Reason** | Opening a chest should pull a Ghost Fish in from a distance and keep it on that player until someone else gets close enough for normal aggro. |
| **Follow-up** | Published to `maincloud` database `c2009abca22226b9b908c5d99782eb9da9ffa21e9de7158c7f17a6c84c3d5b13` with unoptimized `spacetimedb/build/lib.wasm` (`wasm-opt` still emits a module this CLI cannot parse). Migration created private `monster_forced_aggro` and kept existing rows. `spacetime generate` rewrote bindings and wrote `Source/TheGoldenAge/TheGoldenAge.cpp` and `TheGoldenAge.h` again; those copies were deleted. Live Coding, then restart PIE. As an admin or with a Hero watching, start a chest with E. A Ghost Fish should appear about 4000 cm away on the floor and run at the solver. Walk a second living player within 250 cm of the fish: it should drop the forced chase and use normal detection. |

### 2026-12-05 — Admin clears monsters

| Field | Detail |
|-------|--------|
| **Summary** | An admin pressing `[` calls `clear_monsters`. Every monster row is deleted, along with pending respawn timers and attack-hit cooldowns. The 20 Hz chase timer stays so a later O or P spawn still moves. |
| **Files / systems** | `spacetimedb/src/lib.cpp` (`clear_monsters`); `UTheGoldenAgePlayerSync`; `ATheGoldenAgePlayerCharacter`; `ATheGoldenAgePlayerController`; `IA_ClearMonsters`. |
| **Reason** | Admins need to remove the monsters they spawned, including the seeded pair. |
| **Follow-up** | Published to `maincloud` with `spacetimedb/build/lib.wasm` (pre–`wasm-opt`). No schema migration. Live Coding, then restart PIE. Send `/admin`, press O and P, then `[`. Every monster, including the original seeded ones, should disappear on both clients. Press O again and a new Ghost Fish should appear. |

### 2026-12-05 — Admin monster spawn

| Field | Detail |
|-------|--------|
| **Summary** | An admin pressing O inserts a Ghost Fish (`kind` 1, `BP_GhostFish`). P inserts a Chest Monster (`kind` 0, `BP_ChestMonster`). Both appear 200 cm along the admin's facing and 70 cm above the ground, the same height as the seeded monsters. The server chases and attacks from that new spawn point. |
| **Files / systems** | `spacetimedb/src/lib.cpp` (`spawn_monster`); `UTheGoldenAgePlayerSync`; `ATheGoldenAgePlayerCharacter`; `ATheGoldenAgePlayerController`; `IA_SpawnGhostFish`; `IA_SpawnChestMonster`. |
| **Reason** | Admins need to place both monster types in front of themselves while testing. |
| **Follow-up** | Published to `maincloud` with `spacetimedb/build/lib.wasm` (pre–`wasm-opt`). No schema migration. Live Coding, then restart PIE. Send `/admin`, face a direction, press O, then P. Both creatures should appear about 200 cm ahead. A client that is not an admin should not spawn either. |

### 2026-12-05 — Spawned chests were the C++ class, so Blueprint mesh scale was ignored

| Field | Detail |
|-------|--------|
| **Summary** | `BP_LavaChest` `ChestMesh` is scale 0.5 and `SceneRoot` is 1. The game mode `LootChestClass` is still the C++ chest. Live Coding logged that the Blueprint was not a child of the chest class at that moment, so the constructor kept the C++ class. Spawned chests use mesh scale 1. `InitGame` loads `BP_LavaChest` when the property is still the C++ class. |
| **Files / systems** | `ATheGoldenAgeGameMode`, `UTheGoldenAgeLootChestSync`, `BP_LavaChest`. |
| **Reason** | Scaling `ChestMesh` on the Blueprint did not change chests spawned from `loot_chest`. |
| **Follow-up** | Live Coding, then restart PIE. Spawn a chest. It should match the Blueprint, with `ChestMesh` at 0.5. If it is still full size, restart the editor so the Blueprint is parented to the current chest class, then PIE again. |

### 2026-12-05 — Spawned chests ignore Blueprint root scale

| Field | Detail |
|-------|--------|
| **Summary** | `EnsureChest` spawns with a location and zero rotation. That transform's scale is 1, so it replaces `BP_LavaChest` `SceneRoot` scale (about 0.228). Spawned chests render at full size. `ChestMesh` itself is scale 1. |
| **Files / systems** | `UTheGoldenAgeLootChestSync`, `BP_LavaChest`. |
| **Reason** | The size set on the Blueprint actor root was not showing up on chests spawned from `loot_chest`. |
| **Follow-up** | To match the Blueprint, pass the class default actor scale into the spawn transform. Scaling `ChestMesh` instead of the root would already survive the current spawn. |

### 2026-12-05 — Admin sees every monster and chest

| Field | Detail |
|-------|--------|
| **Summary** | A player with `player.is_admin` sees Ghost and Trap monsters, sees every loot chest, and can start **Unlock: E**. A non-admin Hero still collides with chests without seeing them. Disconnect clears admin. |
| **Files / systems** | `ATheGoldenAgeMonster`, `ATheGoldenAgeLootChest`, `ATheGoldenAgePlayerCharacter`, `spacetimedb/src/lib.cpp`. |
| **Reason** | Admins need to inspect and open content that a normal Hero or Explorer cannot see. |
| **Follow-up** | Published to `maincloud` database `c2009abca22226b9b908c5d99782eb9da9ffa21e9de7158c7f17a6c84c3d5b13` with unoptimized `spacetimedb/build/lib.wasm`. No schema change. Live Coding, then restart PIE. Send `/admin` on a Hero. Ghost Fish and the Chest Monster should both be visible, and a chest should show **Unlock: E**. E should start the sequence. Quit and log in again without `/admin`: the Hero should not see the Chest Monster or the chest. |

### 2026-12-05 — Explorer-only loot chests

| Field | Detail |
|-------|--------|
| **Summary** | An Explorer sees loot chests and can start **Unlock: E**. A Hero still collides with the chest and does not see the mesh, the outline, or the prompt. `start_loot_chest` rejects any role other than Explorer. |
| **Files / systems** | `ATheGoldenAgeLootChest`, `ATheGoldenAgePlayerCharacter`, `spacetimedb/src/lib.cpp`. |
| **Reason** | Chests are an Explorer interaction. Heroes should walk into them without being able to open them. |
| **Follow-up** | Published to `maincloud` database `c2009abca22226b9b908c5d99782eb9da9ffa21e9de7158c7f17a6c84c3d5b13` with unoptimized `spacetimedb/build/lib.wasm`. No schema change. `wasm-opt` still emits a module this CLI cannot parse. Live Coding, then restart PIE. Log in as a Hero and as an Explorer. The Explorer sees the chest and **Unlock: E** in range. The Hero does not see the chest, the outline, or the prompt, and walking into it stops the pawn. E does nothing for the Hero. |

### 2026-12-05 — Admin clear and disconnect

| Field | Detail |
|-------|--------|
| **Summary** | An admin pressing `-` calls `clear_loot_chests`, which deletes every loot chest. Disconnect sets `player.is_admin` back to false, so the next login is not an admin until `/admin` is sent again. |
| **Files / systems** | `spacetimedb/src/lib.cpp`; `UTheGoldenAgePlayerSync`; `ATheGoldenAgePlayerCharacter`; `ATheGoldenAgePlayerController`; `ATheGoldenAgeLootChest`; `IA_ClearChests`. |
| **Reason** | Admins need to remove the chests they spawned, and admin should not persist after the player leaves. |
| **Follow-up** | Published to `maincloud` with `spacetimedb/build/lib.wasm` (pre–`wasm-opt`). Live Coding, then restart PIE. Become admin, spawn a few chests, press `-`. Every chest should disappear on both clients. Quit and log in again: 7 should not spawn a chest until `/admin` is sent again. |

### 2026-12-05 — Per-chest outline color

| Field | Detail |
|-------|--------|
| **Summary** | Each loot chest writes its rarity into custom stencil. `M_ChestOutline` samples that stencil on the silhouette and chooses ColorCommon, ColorRare, ColorLegendary, or ColorCustom. Spawning a new chest no longer recolors the others. The outline pass is Scene Color After DOF so the stencil matches the image. `r.CustomDepth` is `3`. |
| **Files / systems** | `M_ChestOutline`, `ATheGoldenAgeLootChest`, `Config/DefaultEngine.ini`. |
| **Reason** | The old path wrote one shared Color parameter on the post-process material, so the last chest to apply its rarity won for every ring. |
| **Follow-up** | Restart the editor so `r.CustomDepth=3` applies, then Live Coding and PIE. As admin, spawn a common chest and a legendary chest. The first ring stays green and the second is orange. The screen edge should stay clean. The outline shader blends that color over the scene itself. A component mask on the shader’s float4 output was painting the edge white. |

### 2026-12-05 — Admin chat command and chest spawn keys

| Field | Detail |
|-------|--------|
| **Summary** | Sending the chat text `/admin` sets `player.is_admin` and does not insert a `chat_message` row. That flag stays on the account. An admin pressing 7, 8, 9, or 0 calls `spawn_loot_chest` for Common, Rare, Legendary, or Custom. The chest is placed 200 cm in front of the server facing, on the ground under the capsule. Other players do not see the command. A local chat line tells the admin which keys to use. |
| **Files / systems** | `spacetimedb/src/lib.cpp` (`player.is_admin`, `send_chat`, `spawn_loot_chest`); `UTheGoldenAgePlayerSync`; `ATheGoldenAgePlayerCharacter`; `ATheGoldenAgePlayerController`; `IA_SpawnCommonChest`, `IA_SpawnRareChest`, `IA_SpawnLegendaryChest`, `IA_SpawnCustomChest`. |
| **Reason** | An admin needs a way to promote themselves without broadcasting the command, and a way to place chests of each rarity in front of their character. |
| **Follow-up** | Published to `maincloud` database `c2009abca22226b9b908c5d99782eb9da9ffa21e9de7158c7f17a6c84c3d5b13` with `spacetimedb/build/lib.wasm` (pre–`wasm-opt`; the optimized module still fails to parse). Migration added `player.is_admin` default false and kept existing rows. `spacetime generate` rewrote bindings and wrote `Source/TheGoldenAge/TheGoldenAge.cpp` and `TheGoldenAge.h` again; those copies were deleted. Live Coding, then restart PIE. Two logged-in clients. On one, Enter, type `/admin`, Enter. The other client should not see that line. The sender's chat should show the admin key hint. Face a direction and press 7, then 8, then 9, then 0. Four chests should appear about 200 cm ahead, with common, rare, legendary, and custom outline colors. A client that did not send `/admin` should not spawn a chest with those keys. |

### 2026-12-05 — Outline shader compiles

| Field | Detail |
|-------|--------|
| **Summary** | The custom node in `M_ChestOutline` cannot define a helper function. Depth samples are inlined, and taps outside the screen use the center depth so the border does not become an edge. The material recompiles. |
| **Files / systems** | `Content/_Main/Materials/M_ChestOutline`. |
| **Follow-up** | Restart PIE. The shader error should be gone, the chest ring should show, and the screen edge should be clean. |

### 2026-12-05 — Outline restored without stencil

| Field | Detail |
|-------|--------|
| **Summary** | Sampling custom stencil in `M_ChestOutline` made the post process fail and left a dirty band at the screen edge. The ring is the custom-depth edge again. `r.CustomDepth` is `1`. Gameplay writes one `Color` parameter from that chest's rarity config. |
| **Files / systems** | `M_ChestOutline`, `ATheGoldenAgeLootChest`, `Config/DefaultEngine.ini`. |
| **Follow-up** | Restart the editor so `r.CustomDepth=1` applies, then Live Coding and PIE. The chest ring should be solid and the screen edge clean. One shared color: the last chest row applied sets it. |

### 2026-12-05 — Chest outline compile and screen-edge dust

| Field | Detail |
|-------|--------|
| **Summary** | `M_ChestOutline` failed to compile because the rarity color custom node referenced colors that were not inputs, so the post process dropped the chest ring and dirtied the frame. Color now comes from stencil through material If nodes (`ColorCommon` / `ColorRare` / `ColorLegendary` / `ColorCustom`). The edge shader ignores the outer 0.4% of the screen and off-screen depth samples. |
| **Files / systems** | `Content/_Main/Materials/M_ChestOutline`. |
| **Follow-up** | Restart PIE so `r.CustomDepth=3` is active. The chest ring should return, and the dusty border should be gone. Common is green, rare blue, legendary orange, custom white. |

### 2026-12-05 — Chest rarity configs

| Field | Detail |
|-------|--------|
| **Summary** | `loot_chest.rarity` (`0` Common, `1` Rare, `2` Legendary, `3` Custom) is stored on the server. `DA_MiniGameSettings` holds four editable configs (sequence length, timer, outline color each). The client mini-game and outline use the row rarity plus `GetConfig`. `set_loot_chest_rarity` updates an existing chest. The unlock widget supports up to 32 arrows in four rows of 10. |
| **Files / systems** | `UTheGoldenAgeMiniGameSettings`, `ATheGoldenAgeLootChest`, `UTheGoldenAgeChestUnlockWidget`, `UTheGoldenAgeLootChestSync`; `spacetimedb/src/lib.cpp`; `M_ChestOutline`; `Config/DefaultEngine.ini` (`r.CustomDepth=3`). |
| **Follow-up** | Live Coding, then restart PIE (config change). Existing DB chests default to Common (`rarity` 0). Test: `spacetime call c2009abca22226b9b908c5d99782eb9da9ffa21e9de7158c7f17a6c84c3d5b13 set_loot_chest_rarity --server maincloud <chest_id> <0-3>`. Reconnect clients after schema publish if needed. Open `DA_MiniGameSettings` to tune per-rarity values. |

### 2026-12-05 — Chest outline thickness and color

| Field | Detail |
|-------|--------|
| **Summary** | `DA_MiniGameSettings` **Outline** has `OutlineThickness` (0.5–6, default 1) and `OutlineColor` (default white). In a game world, `ATheGoldenAgeLootChest` writes those onto the `M_ChestOutline` post-process blendable. The material draws a solid ring of that pixel width. |
| **Files / systems** | `UTheGoldenAgeMiniGameSettings`, `ATheGoldenAgeLootChest`, `Content/_Main/Materials/M_ChestOutline`. |
| **Follow-up** | Live Coding, then restart PIE. On `DA_MiniGameSettings`, set Outline Thickness to 3 and Outline Color to a non-white color. The chest ring should match. |

### 2026-12-05 — Smooth chest outline

| Field | Detail |
|-------|--------|
| **Summary** | Replaced the broken `M_Outline` overlay with a screen-space outline. `BP_LavaChest` `ChestMesh` writes custom depth. `M_ChestOutline` draws a white ring on that silhouette. Unbound `PP_ChestOutline` in `Lvl_Main` applies it after tonemapping. |
| **Files / systems** | `Content/_Main/Materials/M_ChestOutline`, `BP_LavaChest`, `Lvl_Main` actor `PP_ChestOutline`. `M_Outline` is unused by the chest. |
| **Follow-up** | Restart PIE and look at the lava chest. Thickness and Color are on `M_ChestOutline`. Another mesh with Render Custom Depth will get the same ring. |

### 2026-12-05 — One overhead icon per player

| Field | Detail |
|-------|--------|
| **Summary** | Sleep, Typing, and the chest MiniGame sprite share `HeadStatusIcon`. Offline uses Sleep, chat focus uses Typing, and a chest solver uses the MiniGame sprite. The separate MiniGame widget component is gone. |
| **Files / systems** | `UTheGoldenAgeHeadStatusIconWidget`, `ATheGoldenAgePlayerCharacter`. Removed `UTheGoldenAgeMiniGameIconWidget`. |
| **Follow-up** | Live Coding, then restart PIE. Two clients: Enter shows Typing and hides it when chat closes. One client solving the chest at (-270, 3320) shows the MiniGame sprite on both, and not a second icon. An offline body shows Sleep in that same slot. |

### 2026-12-05 — Typing icon clears on disconnect

| Field | Detail |
|-------|--------|
| **Summary** | A disconnect while chat is focused no longer leaves the Typing sprite above that pawn. The row update drops typing when `online` is false, and the head widget clears the previous Typing brush before it applies the next status. |
| **Files / systems** | `UTheGoldenAgeHeadStatusIconWidget`, `ATheGoldenAgePlayerCharacter`, `UTheGoldenAgePlayerSync`. Server `is_typing` clear on disconnect was already published. |
| **Follow-up** | Live Coding, then restart PIE. Two logged-in clients. Enter on one so Typing shows on both. Quit that client without closing chat. The other client should lose the Typing icon. |

### 2026-12-05 — Sleep and Typing icons above players

| Field | Detail |
|-------|--------|
| **Summary** | Offline pawns show the Sleep sprite above the head. A player with the chat box focused shows the Typing sprite. `player.is_typing` is public, so every subscribed client sees the same icon. Sleep wins when `online` is false. |
| **Files / systems** | `spacetimedb/src/lib.cpp` (`is_typing`, `set_player_typing`); `UTheGoldenAgeHeadStatusIconWidget`; `ATheGoldenAgePlayerCharacter`; `UTheGoldenAgePlayerSync`; `UTheGoldenAgeChatWidget`. Sprites: `Content/_Main/Assets/UI/Icons/Sleep`, `Typing`. |
| **Follow-up** | Published to `maincloud` database `c2009abca22226b9b908c5d99782eb9da9ffa21e9de7158c7f17a6c84c3d5b13` with `spacetimedb/build/lib.wasm` (pre–`wasm-opt`; the optimized module still fails to parse). Migration added `player.is_typing` default false and kept existing rows. `spacetime generate` rewrote bindings and wrote `Source/TheGoldenAge/TheGoldenAge.cpp` and `TheGoldenAge.h` again; those copies were deleted. Live Coding, then restart PIE. Log in on two clients. Enter on one should show Typing over that pawn on both. Enter again, or click away, hides it. Quit one client: the other should see Sleep over the offline body. |

### 2026-12-05 — No Unlock prompt between a solve and the open

| Field | Detail |
|-------|--------|
| **Summary** | Finishing the chest sequence keeps **Unlock: E** hidden until the server marks the chest open. The prompt can return only after the chest closes again, or if the server rejects the open. |
| **Files / systems** | `ATheGoldenAgeLootChest`. |
| **Follow-up** | Live Coding, then PIE. Complete a sequence while standing in range. **Unlock: E** should not flash before the open animation. |

### 2026-12-05 — Hide Unlock prompt while a chest is open

| Field | Detail |
|-------|--------|
| **Summary** | Opening a loot chest hides the **Unlock: E** widget. It stays hidden until the server closes the chest again. |
| **Files / systems** | `ATheGoldenAgeLootChest`. |
| **Follow-up** | Live Coding, then PIE. Open a chest while standing in range. **Unlock: E** should disappear and stay gone until the chest closes about 10 seconds later. |

### 2026-12-05 — Chest closes by reversing the open clip

| Field | Detail |
|-------|--------|
| **Summary** | When the server closes a loot chest, clients play `Lava_Chest_NoKey_Anim` backward from the last frame. A fresh open still plays forward. Joining while it is already open still snaps to the open pose. |
| **Files / systems** | `ATheGoldenAgeLootChest`. |
| **Follow-up** | Live Coding, then PIE. Open a chest, wait about 10 seconds, and the lid should close along the open clip in reverse. |

### 2026-12-05 — Chest server work stays idle

| Field | Detail |
|-------|--------|
| **Summary** | A chest still has no tick. The 10 second close is one scheduled call, and a second open does not schedule another. Disconnect and death look up a private `loot_chest_claim` row instead of scanning every chest. A repeat start, a cancel from someone who is not the solver, and a reset of a chest that is already closed do not write the public row. |
| **Files / systems** | `spacetimedb/src/lib.cpp`. Private tables `loot_chest_claim` and `loot_chest_reset_timer`. |
| **Follow-up** | Published to `maincloud` database `c2009abca22226b9b908c5d99782eb9da9ffa21e9de7158c7f17a6c84c3d5b13` with unoptimized `spacetimedb/build/lib.unopt.wasm`. No client change. Existing chest rows were kept. |

### 2026-12-05 — Loot chests sync through SpacetimeDB

| Field | Detail |
|-------|--------|
| **Summary** | Public `loot_chest` rows spawn the chest. This database has one chest at (-270, 3320, 0). `start_loot_chest` allows one online solver inside 350 cm. `complete_loot_chest` opens it and schedules `reset_loot_chest` after 10 seconds. `fail_loot_chest` is the timer. `cancel_loot_chest`, death, and disconnect clear the solver without the fail sound. Other clients see the MiniGame icon on the solver. They do not see the sequence or hear CorrectKey or ErrorKey. Unlock and FailChest play on clients within 2000 cm. |
| **Files / systems** | `spacetimedb/src/lib.cpp`; `UTheGoldenAgeLootChestSync`; `ATheGoldenAgeLootChest`; `ATheGoldenAgePlayerCharacter`; `ATheGoldenAgeGameMode`; `ATheGoldenAgePlayerSync`. |
| **Follow-up** | Published to `maincloud` database `c2009abca22226b9b908c5d99782eb9da9ffa21e9de7158c7f17a6c84c3d5b13` with unoptimized `spacetimedb/build/lib.unopt.wasm` because `wasm-opt` still emits a module this CLI cannot parse. `seed_loot_chests` ran. `spacetime generate` rewrote bindings and wrote `Source/TheGoldenAge/TheGoldenAge.cpp` and `TheGoldenAge.h` again; those copies were deleted. Live Coding, then PIE with two logged-in clients. Walk one to (-270, 3320) and press E. The other client should see the icon over that player and should not hear key sounds. Opening the chest plays Unlock for anyone within 2000 cm, and the chest closes again after about 10 seconds. A second player cannot start while the first is solving. |

### 2026-12-05 — Mini-game icon is a PaperSprite

| Field | Detail |
|-------|--------|
| **Summary** | `DA_MiniGameSettings` assigns `PlayerIcon` as a `PaperSprite`. The default is `Content/_Main/Assets/UI/MiniGame`. The widget reads that sprite's region. The texture-and-UV fields are gone. The Paper2D plugin is enabled. |
| **Files / systems** | `UTheGoldenAgeMiniGameSettings`, `UTheGoldenAgeMiniGameIconWidget`, `TheGoldenAge.uproject`, `TheGoldenAge.Build.cs`. |
| **Follow-up** | Paper2D was not enabled before, so restart the editor once, then Live Coding. On `DA_MiniGameSettings`, set `PlayerIcon` to the MiniGame sprite if the asset already existed. Start a chest round and confirm the sliced icon appears above the player. |

### 2026-12-05 — Per-sound chest volumes

| Field | Detail |
|-------|--------|
| **Summary** | `DA_MiniGameSettings` has `UnlockVolume`, `FailChestVolume`, `ErrorKeyVolume`, and `CorrectKeyVolume`. Each defaults to 1. The chest plays that sound at its own volume. |
| **Files / systems** | `UTheGoldenAgeMiniGameSettings`, `ATheGoldenAgeLootChest`. |
| **Follow-up** | Live Coding, then open `DA_MiniGameSettings` if it exists and set a volume. PIE: that sound should match the value. A missing asset still uses 1. |

### 2026-12-05 — Mini-game settings asset and CorrectKey

| Field | Detail |
|-------|--------|
| **Summary** | Each correct arrow plays `CorrectKey` at the chest. Radius, sequence length, duration, lava mesh, open animation, Unlock / FailChest / ErrorKey / CorrectKey, and the player icon texture and UV live on `UTheGoldenAgeMiniGameSettings`. Gameplay reads `Get()`. Class defaults still point at the current assets so a missing data asset keeps working. |
| **Files / systems** | `UTheGoldenAgeMiniGameSettings`, `ATheGoldenAgeLootChest`, `UTheGoldenAgeMiniGameIconWidget`. |
| **Follow-up** | Live Coding. If `Content/_Main/Assets/UI/DA_MiniGameSettings` does not exist yet, create a `TheGoldenAgeMiniGameSettings` data asset with that name. The constructor fills the current chest, sound, and icon references. Edit that asset to retarget them. Then PIE: a correct key plays CorrectKey, a wrong key plays ErrorKey, timeout plays FailChest, and a finished sequence plays Unlock. |

### 2026-12-05 — Held direction does not start the chest sequence

| Field | Detail |
|-------|--------|
| **Summary** | A WASD key already held when E starts a chest round is ignored until it is released. It does not advance the sequence and does not play ErrorKey. The next press after a release counts as usual. |
| **Files / systems** | `ATheGoldenAgePlayerCharacter`. |
| **Follow-up** | Live Coding, then PIE. Hold a direction, press E, and keep holding. The sequence should stay at zero and ErrorKey should stay silent until that key is released and pressed again. |

### 2026-12-05 — FailChest and ErrorKey sounds

| Field | Detail |
|-------|--------|
| **Summary** | The chest timer running out plays `FailChest` at the chest. A wrong arrow plays `ErrorKey` at the chest and still resets progress to the first step. Death stays silent. |
| **Files / systems** | `ATheGoldenAgeLootChest`; `Content/_Main/Assets/SFX/FailChest`, `ErrorKey`. |
| **Follow-up** | Live Coding, then PIE. Press a wrong direction and listen for ErrorKey. Let the green bar empty and listen for FailChest. |

### 2026-12-05 — Unlock sound when a chest opens

| Field | Detail |
|-------|--------|
| **Summary** | A successful chest sequence plays `Content/_Main/Assets/SFX/Unlock` at the chest as the open animation starts. |
| **Files / systems** | `ATheGoldenAgeLootChest`. |
| **Follow-up** | Live Coding, then PIE. Finish a chest sequence and listen for the unlock sound at the chest. |

### 2026-12-05 — MiniGame icon above the player during a chest round

| Field | Detail |
|-------|--------|
| **Summary** | While a chest unlock round is active, the local pawn shows the `MiniGame` icon from `Content/_Main/Assets/UI` above the head. The icon hides when the round ends. The asset is a 16×16 cell of `white_icons`, drawn with that UV region. |
| **Files / systems** | `UTheGoldenAgeMiniGameIconWidget`, `ATheGoldenAgePlayerCharacter`. |
| **Follow-up** | Live Coding, then PIE. Start a chest round: the icon should sit above the player and disappear when the bar runs out or the player dies. |

### 2026-12-05 — Chest mini-game ends only on death or timeout

| Field | Detail |
|-------|--------|
| **Summary** | An active chest round is no longer cancelled by chat or the comm wheel. Enter and Alt are ignored until the round ends. Death and the timer still end it and give movement back. |
| **Files / systems** | `ATheGoldenAgePlayerCharacter`, `ATheGoldenAgeLootChest`. |
| **Follow-up** | Live Coding, then PIE. During a round, Enter and Alt should leave the arrows and timer running. Dying or waiting out the bar should end the round. |

### 2026-12-05 — Chest unlock timer is a green bar

| Field | Detail |
|-------|--------|
| **Summary** | The chest mini-game timer under the arrows is a progress bar. It starts full green and the fill shrinks with the remaining time. The numeric countdown is gone. |
| **Files / systems** | `UTheGoldenAgeChestUnlockWidget`, `ATheGoldenAgeLootChest`. |
| **Follow-up** | Live Coding, then PIE. Start a chest round: a green bar under the arrows should empty over the 6 second limit. |

### 2026-12-05 — Lava chest unlock mini-game (local)

| Field | Detail |
|-------|--------|
| **Summary** | `ATheGoldenAgeLootChest` uses `Lava_Chest_NoKey` and plays `Lava_Chest_NoKey_Anim` once after a timed WASD arrow sequence. In range, a screen widget shows **Unlock: E**. **E** (`IA_Interact`) starts the mini-game: four random arrows above a green timer bar, green borders on correct presses so far, reset to step 0 on a wrong key. While the round runs the pawn does not move; WASD only feeds the sequence. Chat and the comm wheel do not open and do not end the round. Only death or the timer running out cancels it. Open state is **local** (not on SpacetimeDB). `BP_LavaChest` in `Content/_Main/Blueprint/`; one instance placed in `Lvl_Main` at (-2800, 400). |
| **Files / systems** | `ATheGoldenAgeLootChest`, `UTheGoldenAgeChestUnlockWidget`, `ATheGoldenAgePlayerCharacter`, `ATheGoldenAgePlayerController`; `Content/_Main/Input/IA_Interact` (duplicate of `IA_Attack`; **E** mapped at runtime if missing on `IMC_Default`); `Content/_Main/Blueprint/BP_LavaChest`, `Lvl_Main`. |
| **Follow-up** | Live Coding while the editor is open (UHT adds `ATheGoldenAgeLootChest`). Then reparent `BP_LavaChest` to `TheGoldenAgeLootChest` (Blueprint Class Settings or MCP `set_parent`) and compile the Blueprint. Save `Lvl_Main`. **E** on `IMC_Default` is optional for packaging; runtime `MapKey` already adds it. Wrong-key resets progress only (same sequence, same timer). |

### 2026-12-05 — Confirm Git LFS covers current assets

| Field | Detail |
|-------|--------|
| **Summary** | Checked that game binaries on `main` are Git LFS pointers. HEAD has 663 LFS files (645 `.uasset`, 16 `.umap`, 2 `.png`). `.gitattributes` is committed and LFS hooks are installed. Two historical `.umap` blobs (~50 KB) remain plain Git; no history rewrite. |
| **Files / systems** | `.gitattributes`, `Content/`, `PROJECT_CONTEXT.md` |
| **Follow-up** | New binaries still need an extension listed in `.gitattributes` before `git add`. |

### 2026-12-05 — Offline die pose and login get-up

| Field | Detail |
|-------|--------|
| **Summary** | `player.online` drives a presence pose on every client. Already-offline pawns stay on the last frame of `Anim_Die01_TinyHero` or `Anim_DieA_AnimalHero`. A live login plays `Anim_GetUp_TinyHero` or `Anim_DieRecover_AnimalHero` once. A live disconnect plays the die clip once and holds the last frame. Joining does not replay get-up for people who are already online. Combat death still uses the Anim Blueprint. A login at health 0 waits for the existing respawn. Disconnect clears `is_attacking`. |
| **Files / systems** | `ATheGoldenAgePlayerCharacter`, `UTheGoldenAgePlayerSync`, `spacetimedb/src/lib.cpp`. |
| **Follow-up** | Live Coding, then restart PIE so the published module is the one the client talks to. Two clients: log out and the other client should see the die clip freeze on the last frame; log back in and both clients should see get-up once. |

### 2026-12-05 — Comm wheel debug prints removed

| Field | Detail |
|-------|--------|
| **Summary** | Removed the temporary `[Comm]` log and on-screen messages: mapping trace, Alt-down trace, open failures, local `cancel`, the not-logged-in fallback, and the broadcast line on `comm_ping` insert. Cancel still closes the wheel. The four calls still call `send_comm_ping`. Markers and sounds are unchanged. A missing ping sprite still logs `[Comm] No sprite for ping`. |
| **Files / systems** | `ATheGoldenAgePlayerCharacter`, `ATheGoldenAgePlayerController`, `UTheGoldenAgePlayerSync`. |
| **Follow-up** | Live Coding, then restart PIE. Hold Alt and release on a slice: the marker and sound play, and no cyan or yellow `[Comm]` text appears on screen. Center release does nothing visible. |

### 2026-12-05 — Game cursor uses the UI pointer

| Field | Detail |
|-------|--------|
| **Summary** | The default hardware cursor is the triangle pointer from `Content/_Main/Assets/UI/Cursor`. Unreal loads hardware cursors from a loose PNG, so `Content/Slate/Cursor.png` is a 2× nearest-neighbor copy (32×32). Hotspot is the top-left of the image `(0, 0)`. `Content/Slate` is staged with the cooked build. |
| **Files / systems** | `Config/DefaultEngine.ini` (`[/Script/Engine.UserInterfaceSettings] HardwareCursors`); `Content/Slate/Cursor.png`. |
| **Follow-up** | Stop play and start PIE again so the viewport picks up the cursor. The pointer changes only while the mouse is over the game view. Text fields still use the I-beam. |

### 2026-12-05 — Comm wheel settings data asset

| Field | Detail |
|-------|--------|
| **Summary** | `UTheGoldenAgeCommWheelSettings` holds ping lifetime, hear radius, marker height and size, wheel icon size, offset, panel size, cancel radius, SFX volume, and the texture, material, and sound references. `DA_CommWheelSettings` is the instance to edit. Until that asset exists, `Get()` uses the class defaults, which already reference the current CommWheel and SFX assets. |
| **Files / systems** | `UTheGoldenAgeCommWheelSettings`; `ATheGoldenAgeCommPingMarker`; `UTheGoldenAgeCommWheelWidget`; `ATheGoldenAgePlayerCharacter`; `UTheGoldenAgePlayerSync`. |
| **Follow-up** | Live Coding may not register a new `UCLASS`. If the asset cannot be created yet, restart the editor after a compile, then create `DA_CommWheelSettings` of type `TheGoldenAgeCommWheelSettings` in `Content/_Main/Assets/UI/CommWheel/`. |

### 2026-12-05 — Comm ping sender always hears the sound

| Field | Detail |
|-------|--------|
| **Summary** | The client whose username matches `comm_ping.sender` plays the sound at any distance. Other clients still require the pawn to be within 2000 cm of the ping point. |
| **Files / systems** | `ATheGoldenAgeCommPingMarker`, `UTheGoldenAgePlayerSync`. |

### 2026-12-05 — Comm ping sounds within 2000 cm

| Field | Detail |
|-------|--------|
| **Summary** | Each `comm_ping` plays `Follow`, `Danger`, `Help`, or `Wait` from `Content/_Main/Assets/SFX/CommWheel/` on a client when that client's pawn is within 2000 cm of the ping ground point. Farther pawns stay silent. The sprite still appears for everyone. |
| **Files / systems** | `ATheGoldenAgeCommPingMarker`, `UTheGoldenAgePlayerSync`. |
| **Reason** | Nearby players should hear the call. Distant players should not. |

### 2026-12-05 — Comm markers last 5 seconds

| Field | Detail |
|-------|--------|
| **Summary** | `ATheGoldenAgeCommPingMarker::BeginPlay` calls `SetLifeSpan(5)`. The billboard is destroyed on that client after 5 seconds. |
| **Files / systems** | `ATheGoldenAgeCommPingMarker`. |
| **Reason** | Pings should clear instead of staying for the session. |

### 2026-12-05 — Comm ping world sprites

| Field | Detail |
|-------|--------|
| **Summary** | The four wheel options show `Follow`, `Danger`, `Help`, and `Wait` from `Content/_Main/Assets/UI/CommWheel/`. Each non-cancel ping also spawns `ATheGoldenAgeCommPingMarker`, a 128 cm camera-facing billboard, 90 cm above the stored ground point, on every client. |
| **Files / systems** | `ATheGoldenAgeCommPingMarker`; `UTheGoldenAgeCommWheelWidget`; `UTheGoldenAgePlayerSync`; `Content/_Main/Assets/UI/CommWheel/M_CommPingSprite`. |
| **Reason** | Pings need a visible world location, not only an on-screen string. |
| **Follow-up** | Live Coding, then PIE with two clients. Release Alt on an icon. Both clients should see that icon floating at the press-time ground point. Markers are not removed. `cancel` does not spawn one. |

### 2026-12-05 — Hold-Alt communication wheel and `comm_ping` broadcast

| Field | Detail |
|-------|--------|
| **Summary** | Hold **Left Alt** (`IA_CommWheel` on `IMC_Default`) to open `UTheGoldenAgeCommWheelWidget` at the press-time cursor. Slices: top `follow me`, bottom `danger`, left `need help`, right `wait`, center `cancel` (~70 px). Release selects by cursor offset from the fixed anchor. Ground for pings is projected at Alt press via `GetMouseCursorGroundLocationAtScreenPosition`. `cancel` prints locally only. Other options call `send_comm_ping`; every client prints `[Comm] <sender>: <text>` and optional `[Comm] ground x y z`. Movement, attack, and chat are ignored while the wheel is open or chat is focused. |
| **Files / systems** | `spacetimedb/src/lib.cpp`; generated `CommPing` / `SendCommPing` bindings; `UTheGoldenAgeCommWheelWidget`; `ATheGoldenAgePlayerCharacter`, `ATheGoldenAgePlayerController`, `UTheGoldenAgePlayerSync`; `Content/_Main/Input/IA_CommWheel`, `IMC_Default`. |
| **Reason** | Fast squad coordination with a later location-marker hook using the stored ground point. |
| **Follow-up** | Published to `maincloud` database `c2009abca22226b9b908c5d99782eb9da9ffa21e9de7158c7f17a6c84c3d5b13` with `-b build/lib.wasm` (post-link, pre–`wasm-opt` parse failure on this machine). `spacetime generate` used the same binary with `--no-config`. Deleted stray `Source/TheGoldenAge/TheGoldenAge.cpp` / `.h` from generate. Live Coding required; restart PIE after compile. Two logged-in clients: player A hold Alt, release on a slice; both should see `[Comm]` on-screen. Center release on A prints `cancel` on A only. Alt did not open the wheel after the first compile. Temporary `[Comm]` prints trace the mapping, raw Left Alt in `InputKey` (same path as Enter/chat), bind, and open failures. `InputKey` also calls `CommWheelStarted` / `CommWheelCompleted`. The wheel sets a 280 px viewport size so a zero-size canvas still shows the labels. Viewport position now removes DPI scale (`SetPositionInViewport` with pixels from `GetMousePosition`) and alignment is applied after that call. Each label is pivoted on its own center, with `cancel` at the widget center so the wheel sits on the cursor. |

### 2026-12-05 — Chat box padding, hint, and visible history

| Field | Detail |
|-------|--------|
| **Summary** | Removed the temporary `[Chat]` debug prints. The chat widget is padded 40 px from the left and 36 px from the bottom. Font size is authored on `WB_ChatBox` / `WB_ChatEntry`, not set from C++. The input hint is `Enter to chat:`. The history list is height-limited to about 10 lines and still scrolls. |
| **Files / systems** | `UTheGoldenAgeChatWidget`, `ATheGoldenAgePlayerCharacter`, `ATheGoldenAgePlayerController`, `UTheGoldenAgePlayerSync`. |
| **Reason** | The debug overlay was no longer needed, and the box sat on the screen edge with small text and an unbounded history list. |
| **Follow-up** | Live Coding, then PIE. Press Enter: the field should show `Enter to chat:`. Send more than 10 lines and scroll the history. The box should sit off the bottom-left corner. |

### 2026-12-05 — Global session chat via SpacetimeDB event table

| Field | Detail |
|-------|--------|
| **Summary** | Added public event table `chat_message` and reducer `send_chat`. `UTheGoldenAgeChatWidget` / `WB_ChatBox` shows session history bottom-left after login. `IA_Chat` + Enter focuses the text box; Enter commits and sends. Movement/attack ignore input while chat is focused. History is client-side only (no server replay for late joiners). |
| **Files / systems** | `spacetimedb/src/lib.cpp`; generated `ChatMessage` / `SendChat` bindings; `UTheGoldenAgeChatWidget`, `UTheGoldenAgePlayerSync`, `ATheGoldenAgePlayerCharacter`; `Content/_Main/Input/IA_Chat`, `IMC_Default`; `Content/_Main/Chat/WB_ChatBox`, `WB_ChatEntry`. |
| **Reason** | Players need a simple global chat channel without persisting history on the server. |
| **Follow-up** | Published to `maincloud` database `c2009abca22226b9b908c5d99782eb9da9ffa21e9de7158c7f17a6c84c3d5b13` using unoptimized `build/lib.wasm.bak` because local `wasm-opt` produced an unparsable module. Live Coding required. `WB_ChatBox` parent is `UTheGoldenAgeChatWidget`. Enter calls the Blueprint `FocusChat` graph and focuses `EditableText_195`. `ConfigurePawnPresence` no longer calls `DisableInput` on pawns that controller does not possess (that call logged `LogPawn: DisableInput can only be specified on a Pawn for its Controller`). Temporary `[Chat]` logs and on-screen messages trace Enter. `IMC_Default` already maps Enter to `IA_Chat`. The controller reapplies that mapping on play and also forwards a raw Enter press into `Chat()` when chat is not already focused. Closing chat restores `FInputModeGameAndUI` and keyboard focus to the game viewport, and ignores Enter for 0.2 s so the send key does not reopen the box. Restart PIE after Live Coding. |

### 2026-11-09 — Cook pawn and monster classes as game mode references

| Field | Detail |
|-------|--------|
| **Summary** | `UTheGoldenAgePlayerSync` and `UTheGoldenAgeMonsterSync` no longer call `LoadClass` on a hardcoded path. `ATheGoldenAgeGameMode` holds `HeroPawnClass`, `ExplorerPawnClass`, `ChestMonsterClass`, and `GhostFishClass` (`TSubclassOf`). The constructor binds `BP_Hero`, `BP_Explorer`, `BP_ChestMonster`, and `BP_GhostFish` with `ConstructorHelpers`, which is a hard cook reference. Input actions, the Hero attack sequence, and `IMC_Default` stay on their existing `UPROPERTY` fields; the `LoadObject` fallbacks were removed. |
| **Files / systems** | `ATheGoldenAgeGameMode`, `UTheGoldenAgePlayerSync`, `UTheGoldenAgeMonsterSync`, `ATheGoldenAgePlayerCharacter`, `ATheGoldenAgePlayerController`. |
| **Reason** | A packaged client could publish its player row but could not spawn monsters, so it never played monster attacks or called `monster_attack_player`. |
| **Follow-up** | Live Coding, then package again. In the Game Mode defaults, those four class properties should point at the Blueprints. A packaged log should not say the game mode has no monster class. |

### 2026-11-09 — Shared attack anim tolerance constant (unity build)

| Field | Detail |
|-------|--------|
| **Summary** | `AttackEndToleranceSeconds` moved to `Source/TheGoldenAge/Public/Character/TheGoldenAgeAttackAnimConstants.h` (`TheGoldenAgeAttackAnim` namespace, `inline constexpr`) so unity builds do not merge duplicate anonymous-namespace symbols across `TheGoldenAgeMonster`, `TheGoldenAgePlayerCharacter`, and `TheGoldenAgeChestMonster` translation units. |
| **Files / systems** | New header; `TheGoldenAgeMonster.cpp`, `TheGoldenAgePlayerCharacter.cpp`, `TheGoldenAgeChestMonster.cpp`, `TheGoldenAgeGhostFish.cpp`. |
| **Reason** | MSVC C2374/C2086 redefinition when several `.cpp` files defined the same name inside `namespace { }` in one unity blob. |
| **Follow-up** | Live Coding; confirm C++ build succeeds. |

### 2026-11-09 — Stop monster_tick when nobody is online

| Field | Detail |
|-------|--------|
| **Summary** | `monster_tick` still clears `is_attacking` and `loop_attack` when no `player.online` row exists, then deletes its `monster_tick_timer` row so the 20 Hz interval stops. Successful `login` (existing account and new account) calls `EnsureMonsterTick`, which inserts the 50 ms interval only when that table is empty. `player_respawn_timer` and `monster_respawn_timer` are unchanged. |
| **Files / systems** | `spacetimedb/src/lib.cpp` (`TickMonsters`, `monster_tick`, `login`). |
| **Reason** | An empty database was still running the monster schedule. Nothing in the AI advances without an online player. |
| **Follow-up** | Published to `maincloud` (logic only; schema unchanged). The next idle tick logged `Stopped monster_tick; no players online`. No Live Coding. Log in and walk into detection range: the monster should chase again. Leave the game; the schedule should stay stopped. A monster that dies as the last player leaves should still respawn after 1 s. |

### 2026-11-09 — Health bar reflects server health on login

| Field | Detail |
|-------|--------|
| **Summary** | `UTheGoldenAgeHealthBarWidget` reapplies the bound component when its C++ progress bar is created. `UTheGoldenAgeHealthComponent` does not reset to full health on `BeginPlay` after `ApplyServerHealth`. Player and monster pawns re-bind the widget after each server health copy. |
| **Files / systems** | `TheGoldenAgeHealthBarWidget.cpp`, `TheGoldenAgeHealthComponent.h/.cpp`, `TheGoldenAgePlayerCharacter.cpp`, `TheGoldenAgeMonster.cpp`. |
| **Reason** | On login/spawn the widget often built at 100% before server health was applied, and `OnHealthChanged` ran while the progress bar did not exist yet. |
| **Follow-up** | Live Coding. Log in on an account whose `player.health` is below 100 (e.g. `DamageLocalPlayer` on a prior session); the foot bar should match the server value immediately and on later `player` updates. |

### 2026-11-09 — Clear spawn placement when anchor is blocked

| Field | Detail |
|-------|--------|
| **Summary** | `UTheGoldenAgePlayerSync::ResolvePlacementLocation` searches rings around the level spawn anchor for a capsule-clear spot (world static/dynamic and blocking pawns) before login spawn, respawn teleport, and first pawn spawn. Respawns use `TeleportTo` and the local client publishes the adjusted transform immediately. |
| **Files / systems** | `TheGoldenAgePlayerSync.h/.cpp`. |
| **Reason** | Respawn at the anchor with a monster, corpse, or prop overlapping the capsule left the player stuck inside geometry. |
| **Follow-up** | Live Coding. Die at the spawn with a chest monster or another player on the pad; after respawn you should appear slightly aside and be able to move. Tune `SpawnClearanceRingStepCm` / ring count in `TheGoldenAgePlayerSync.cpp` if needed. |

### 2026-11-09 — Monster attack hit damage to players

| Field | Detail |
|-------|--------|
| **Summary** | Public `monster.attack_damage` (default 15). Chest Monster and Ghost Fish run forward sphere overlap once per attack cycle at `MonsterAttackHitTimeNormalized`; overlapping **locally controlled** Hero or Explorer pawns call `monster_attack_player`. The server verifies `is_attacking`, horizontal range, and cooldown, then applies `attack_damage` to the logged-in caller. |
| **Files / systems** | `spacetimedb/src/lib.cpp` (`monster_attack_player`, private `monster_attack_hit_cooldown`); `ATheGoldenAgeMonster`, `ATheGoldenAgeChestMonster`, `ATheGoldenAgeGhostFish`; `UTheGoldenAgeMonsterSync::RequestMonsterAttackPlayer`; generated `FMonsterType.AttackDamage`, `MonsterAttackPlayer`. |
| **Reason** | Close the combat loop: server monsters should hurt players with tunable per-row damage. |
| **Follow-up** | Published to `maincloud` (added `attack_damage`; clients disconnect). Live Coding required. Stand in attack range: Hero at fish spawn (-510, 440) or Explorer at chest (-30, 420); health should drop by 15 per swing. Change `attack_damage` in SpacetimeDB dashboard/SQL to tune. Overlap reach/radius on `BP_ChestMonster` / `BP_GhostFish` under **Combat** if hits feel early or late. |

### 2026-11-09 — Replicate Hero attack animation to other clients

| Field | Detail |
|-------|--------|
| **Summary** | Added `player.is_attacking`. `update_player_transform` now takes `is_attacking`. The local client sends it while Attack 01 plays (10 Hz plus immediate publish on start/end). Remote Hero pawns call `ApplyServerAttackState` on row updates and run the same `BeginHeroAttackPresentation` / end detection as the owner. Hit damage still runs only on the locally controlled pawn. |
| **Files / systems** | `spacetimedb/src/lib.cpp`; generated `FPlayerType.IsAttacking`, `UpdatePlayerTransform`; `UTheGoldenAgePlayerSync`, `ATheGoldenAgePlayerCharacter`. |
| **Reason** | Other players only saw locomotion; attack was local-only. |
| **Follow-up** | Published to `maincloud` (added `player.is_attacking`; clients disconnect). Live Coding required. Two accounts in PIE or two builds: client B should see client A's Attack 01 when A left-clicks. |

### 2026-11-09 — Hero melee damages all server monsters

| Field | Detail |
|-------|--------|
| **Summary** | Hero attack hit overlap no longer filters by `Ghost`. Any overlapping `ATheGoldenAgeMonster` with a non-zero server `MonsterId` receives `damage_monster` (Chest and Ghost Fish alike). |
| **Files / systems** | `TheGoldenAgePlayerCharacter.cpp`. |
| **Reason** | Hero attacks should damage every monster kind, not only Ghost-tagged ones. |
| **Follow-up** | Live Coding. Hero can damage chest monsters in overlap range even when hidden by viewer rules; health still updates on the server for all clients. |

### 2026-11-09 — Hero melee hit detection and monster damage

| Field | Detail |
|-------|--------|
| **Summary** | Local Hero attacks run one pawn-channel sphere overlap at `HeroAttackHitTimeNormalized` during Attack 01. Overlapping server monsters (`MonsterId` > 0) receive `damage_monster` for `HeroAttackDamage` (default 50). Reach, radius, hit time, and damage are `EditDefaultsOnly` on `ATheGoldenAgePlayerCharacter` for `BP_Hero`. |
| **Files / systems** | `TheGoldenAgePlayerCharacter.h/.cpp`; existing `UTheGoldenAgeMonsterSync::RequestMonsterDamage` / `damage_monster`. |
| **Reason** | First player-authored damage to server monsters. |
| **Follow-up** | Live Coding. Stand in range of a server monster, left-click toward it; bar should drop by 50 (tune on `BP_Hero` **Combat**). Console `DamageMonster` still works for tests. |

### 2026-11-09 — Hero attack faces mouse cursor

| Field | Detail |
|-------|--------|
| **Summary** | `ATheGoldenAgePlayerController` projects the mouse onto the horizontal plane through the pawn's Z (`GetMouseCursorGroundLocationForPawn`). `ATheGoldenAgePlayerCharacter::Attack` asks the controller for that point and calls `RequestFaceDirection` before starting Attack 01. |
| **Files / systems** | `TheGoldenAgePlayerController.h/.cpp`; `TheGoldenAgePlayerCharacter.cpp`. |
| **Reason** | Combat design: on attack, turn toward the cursor on the ground plane. |
| **Follow-up** | Live Coding. Left-click with the cursor to the side or behind the Hero; the mesh should snap to face that ground direction for the swing. Movement-facing is suppressed for the attack duration so aim is not overwritten while WASD is held. |

### 2026-11-09 — Hero attack re-trigger fix

| Field | Detail |
|-------|--------|
| **Summary** | After the first swing, `bIsAttacking` could stay true when the Anim Graph sequence player was not readable from C++, so `Attack()` rejected further clicks. End-of-attack now also uses `HeroAttackSequence` play length plus an elapsed timer; each new attack resets the sequence player time and `ABP_Hero` attack player uses **Reset Child on Activate**. |
| **Files / systems** | `TheGoldenAgePlayerCharacter.h/.cpp`; `ABP_Hero`. |
| **Reason** | Left click only worked once. |
| **Follow-up** | Live Coding. Chain several left-clicks; each should replay Attack 01 after the prior clip finishes. |

### 2026-11-09 — Hero left-click melee presentation

| Field | Detail |
|-------|--------|
| **Summary** | Added `IA_Attack` (Boolean) with **Left Mouse Button** on `IMC_Default`. `ATheGoldenAgePlayerCharacter::Attack` runs on `Started` for locally controlled **Hero** pawns only, sets `bIsAttacking`, and clears it after `Anim_Attack01_TinyHero` finishes (same end detection as monsters). `ABP_Hero` blends Attack 01 over locomotion when `bIsAttacking` is true; loop is off. No damage or cursor-facing yet. |
| **Files / systems** | `TheGoldenAgePlayerCharacter.h/.cpp`; `Content/_Main/Input/IA_Attack`, `IMC_Default`; `ABP_Hero`. |
| **Reason** | First player combat input: one-shot attack animation on the Hero. |
| **Follow-up** | Live Coding. Log in as Hero, left-click: attack plays once; clicks during the swing are ignored until the clip ends. Explorer should not react. Combine with future cursor targeting for attack facing. |

### 2026-11-09 — Per-monster detection and attack range columns

| Field | Detail |
|-------|--------|
| **Summary** | Public `monster` rows now store `detection_range` and `attack_range` (cm, horizontal). `monster_tick` reads those values; `0` falls back to the kind defaults (Chest 500/500, Ghost Fish 250/120). `MakeMonster` seeds explicit values on insert. Chase speed, stop distance, and turn rate stay kind constants in `ConfigForKind`. Edit ranges in SpacetimeDB (dashboard/SQL); clients do not consume them yet. |
| **Files / systems** | `spacetimedb/src/lib.cpp`; generated `FMonsterType.DetectionRange` / `AttackRange`. |
| **Reason** | Designers should tune aggro and swing range per row without recompiling the module. |
| **Follow-up** | Published with additive migration (existing rows default to `0` and keep prior behavior). Live Coding so bindings match. Re-seed or set columns on existing rows if you want non-zero stored values. New `seed_monsters` rows get kind defaults written. |

### 2026-11-09 — Monster respawn position on client

| Field | Detail |
|-------|--------|
| **Summary** | `UTheGoldenAgeMonsterSync::ApplyRow` cleared motion snapshots **after** queuing the respawn transform, so the only row update left the client with no samples until `monster_tick` moved the monster again. Clear stale samples before `ApplyServerState`, then `FlushPresentedTransform()` so the spawn point shows immediately. |
| **Files / systems** | `UTheGoldenAgeMonsterSync`, `ATheGoldenAgeMonster`. |
| **Reason** | After respawn the monster stayed at the death spot until the player entered detection range. |
| **Follow-up** | Live Coding. `DamageMonster <id> 100`, wait for respawn; the monster should appear at its spawn without walking into range. |

### 2026-11-09 — Server monster health and respawn

| Field | Detail |
|-------|--------|
| **Summary** | `monster.health` (default 100) is server-owned like players. `damage_monster` subtracts from a row by id. At 0 the server clears attack flags, stops `monster_tick` AI for that row, and schedules `respawn_monster` one second later. Respawn sets health to 100 and teleports the row to `spawn_position` / `spawn_rotation`. Clients copy health onto `ATheGoldenAgeMonster`, show the shared health bar widget, push `bIsDead` to the Anim Instance, and stop attack presentation while dead. Console: `DamageMonster <id> <amount>`. |
| **Files / systems** | `spacetimedb/src/lib.cpp`; generated `ModuleBindings`; `ATheGoldenAgeMonster`, chest/ghost subclasses; `UTheGoldenAgeMonsterSync`; `ATheGoldenAgePlayerController`; `ABP_ChestMonster` / `ABP_GhostFish` (`bIsDead` variable added; AnimGraph die blend still needs wiring — see Blueprint bullets above). |
| **Reason** | Monsters should take damage, show a bar, play die once, and return to their spawn after one second. |
| **Follow-up** | Published with `--delete-data=on-conflict` (reordered `monster` columns). **All player accounts were wiped**; recreate logins. `seed_monsters` re-ran after publish. Live Coding required. Wire die blends on `ABP_ChestMonster` and `ABP_GhostFish` if not already done. Log in as Hero, note outliner labels `ChestMonster_1` / `GhostFish_2` (typical ids after fresh seed). `DamageMonster 1 40` shortens the chest bar. `DamageMonster 1 100` from full health should stop attacks; about 1 s later the monster is full health back at (-30, 420, 70). Explorer role uses `DamageMonster 2` for the fish. |

### 2026-11-09 — Respawn one second after death

| Field | Detail |
|-------|--------|
| **Summary** | When `player.health` reaches 0, a private timer calls `respawn_player` one second later. That sets health to 100 and the transform to the unset value `(0, 0, 0)`. Clients treat that as the `Lvl_Main` spawn anchor, teleport the pawn there, and the owning client can walk again. Transform writes are ignored while health is 0. Logging in already dead schedules the same timer. |
| **Files / systems** | `spacetimedb/src/lib.cpp`; `UTheGoldenAgePlayerSync`; `ATheGoldenAgePlayerCharacter`. |
| **Reason** | A dead player should return to the default spawn with full health after the die clip has been visible for one second. |
| **Follow-up** | Published to `maincloud` database `c2009abca22226b9b908c5d99782eb9da9ffa21e9de7158c7f17a6c84c3d5b13` on 2026-11-09. The plan only created private `player_respawn_timer`. Player rows were kept. `spacetime generate` skipped that private table and wrote `FPlayerRespawnTimerType` only. It also wrote `Source/TheGoldenAge/TheGoldenAge.cpp` and `TheGoldenAge.h` again; those copies were deleted. Live Coding is still required. Stop PIE, compile, log in, move away from the spawn, then `DamageLocalPlayer 100`. The die clip plays and WASD does nothing. About one second later the bar is full, the body is back on the placed spawn, and WASD moves again. A second client should see the same death and the same return. |

### 2026-11-09 — Death blend used the false pose

| Field | Detail |
|-------|--------|
| **Summary** | Blend Poses by Bool treats the first pose as true. The die clip was on the false pose, so a living player played death and a dead player fell back to idle while movement stayed disabled. `ABP_Hero` and `ABP_Explorer` now put the die clip on the true pose. |
| **Files / systems** | `ABP_Hero`, `ABP_Explorer`. |
| **Reason** | Full health showed the die animation. Health 0 showed idle and blocked movement. |
| **Follow-up** | No Live Coding. Stop PIE and play again. Idle or walk at full health. `DamageLocalPlayer 100` should play the die clip once and hold the last frame. WASD stays disabled after that. |

### 2026-11-09 — Monster sync could not see the database connection

| Field | Detail |
|-------|--------|
| **Summary** | `UTheGoldenAgeMonsterSync` includes `SpacetimeDBClient.g.h` so `UDbConnection` is a complete type when it reads `Conn->Db`. The header only forward-declares that class. Regenerating bindings removed the old transitive include. |
| **Files / systems** | `TheGoldenAgeMonsterSync.cpp`. |
| **Reason** | The editor build failed with C2027 on `Conn->Db`. |
| **Follow-up** | Live Coding, or a full editor compile if Live Coding was not running. |

### 2026-11-09 — Player health is server-owned

| Field | Detail |
|-------|--------|
| **Summary** | `player.health` is the hit points. New and existing rows default to 100. `damage_player` subtracts from the logged-in caller and clamps at 0. `UTheGoldenAgePlayerSync` copies the row onto every pawn, including the local one, and the bar and die clip follow that value. `DamageLocalPlayer` only sends the reducer. |
| **Files / systems** | `spacetimedb/src/lib.cpp`; generated `ModuleBindings` (`FPlayerType.Health`, `DamagePlayer`); `UTheGoldenAgeHealthComponent`; `ATheGoldenAgePlayerCharacter`; `UTheGoldenAgePlayerSync`. |
| **Reason** | Health and death should be the same on every client. |
| **Follow-up** | Published to `maincloud` database `c2009abca22226b9b908c5d99782eb9da9ffa21e9de7158c7f17a6c84c3d5b13` on 2026-11-09. The plan added `player.health` with default 100 and did not delete data. `spacetime generate` wrote `Source/TheGoldenAge/TheGoldenAge.cpp` and `TheGoldenAge.h` again; those copies were deleted. Live Coding is still required. Stop PIE, compile, then log in on two clients with the same account family or two accounts. On one client, `DamageLocalPlayer 40` should shorten the bar on both clients. `DamageLocalPlayer 100` from full health should play the die clip once on both. Monsters still do not deal damage. A client built before this schema cannot connect until it is recompiled. |

### 2026-11-09 — Player health, health bar, and death animation

| Field | Detail |
|-------|--------|
| **Summary** | Players have `UTheGoldenAgeHealthComponent` (`MaxHealth` 100). A screen-space bar hangs below the feet. At health 0 the pawn stops moving and `bIsDead` selects the die clip once: `Anim_Die01_TinyHero` on `ABP_Hero`, `Anim_DieA_AnimalHero` on `ABP_Explorer`. Loop is off, so the last frame holds. Nothing in the game deals damage yet. PIE console: `DamageLocalPlayer 40`. |
| **Files / systems** | `UTheGoldenAgeHealthComponent`; `UTheGoldenAgeHealthBarWidget`; `ATheGoldenAgePlayerCharacter`; `ATheGoldenAgePlayerController::DamageLocalPlayer`; `ABP_Hero`; `ABP_Explorer`. |
| **Reason** | Players need hit points, a bar under the character, and the imported death animation. |
| **Follow-up** | Live Coding, then stop PIE if it is running. Log in and confirm the green bar under the character. `DamageLocalPlayer 40` should shorten it and turn it yellow, then red. `DamageLocalPlayer 100` from full health should stop movement and play the die clip once. The body should hold the last frame. Health is local only. Monsters still do not deal damage. |

### 2026-11-09 — Server-authoritative monster tick

| Field | Detail |
|-------|--------|
| **Summary** | The module runs monster detection, facing, straight-line chase, and attack flags in `monster_tick` every 50 ms. Clients no longer claim a row or run AI. They interpolate position and yaw about 100 ms behind the latest sample, and they still finish the current attack cycle after `loop_attack` clears. The Chest Monster does not move. The Ghost Fish moves on XY at 250 cm/s and stops at 120 cm. Z stays at the spawn height. `claim_monster`, `update_monster`, `release_monster`, the `owner` column, and `ATheGoldenAgeMonsterAIController` are gone. `AIModule` and `NavigationSystem` were removed from `TheGoldenAge.Build.cs`. |
| **Files / systems** | `spacetimedb/src/lib.cpp`; generated `ModuleBindings`; `ATheGoldenAgeMonster`, `ATheGoldenAgeChestMonster`, `ATheGoldenAgeGhostFish`; `UTheGoldenAgeMonsterSync`; `UTheGoldenAgePlayerSync`; `Config/DefaultEngine.ini` class redirect. |
| **Reason** | The claiming client was the only one that saw a smooth chase. Every other client rendered that client's reports after a network delay. |
| **Follow-up** | Published to maincloud with `--delete-data=on-conflict` because removing `owner` is not an automatic migration. That wiped player accounts. `init` seeded both monsters and the 20 Hz timer. `ensure_monster_tick` was called and found the timer already present. `spacetime generate` rewrote the bindings and again wrote `Source/TheGoldenAge/TheGoldenAge.cpp` and `TheGoldenAge.h`; those copies were deleted. The module entry stays `Private/TheGoldenAge.cpp` and `Public/TheGoldenAge.h`. Live Coding is still manual. Old Blueprint properties (`DetectionRange`, `AttackRange`, chase speeds, `AIControllerClass`) are unused. The fish passes through walls. |

### 2026-11-09 — Revert Ghost Fish position interpolation

| Field | Detail |
|-------|--------|
| **Summary** | Removed the passive-client position lerp. A client that does not own a Ghost Fish teleports to each reported position again. Yaw still turns at `FacingTurnRate`. The owning client still pathfinds. Attack range is unchanged. |
| **Files / systems** | `ATheGoldenAgeMonster`, `ATheGoldenAgeGhostFish`. |
| **Reason** | The interpolation change was reverted. |
| **Follow-up** | Live Coding. On a second client the chase should look stepped again. The owner’s chase is unchanged. |

### 2026-11-09 — Passive clients interpolate the Ghost Fish chase

| Field | Detail |
|-------|--------|
| **Summary** | A client that does not own a Ghost Fish no longer teleports it to each `update_monster` position. It lerps from the current visual position to the new sample. The playback time is the gap since the previous sample, clamped to 0.05–0.15 s, which matches the owner's 20 Hz reports during a chase. A correction of 500 cm or more still snaps. Yaw was already turning at `FacingTurnRate`. The Chest Monster still snaps. The owning client is unchanged and still pathfinds. |
| **Files / systems** | `ATheGoldenAgeMonster` (`SetRemotePosition`, `InterpolateRemotePosition`); `ATheGoldenAgeGhostFish::WantsRemotePositionInterpolation`. |
| **Reason** | Position reports are at most 20 per second, so snapping the chase looks stepped on every client except the owner. |
| **Follow-up** | Live Coding. Use two clients. On the owner, walk into the Ghost Fish detection range and let it chase. On the other client, the fish should slide along that path instead of popping every few centimeters. It can sit about one sample (roughly 10–40 cm) behind the owner’s fish and catch up when the chase stops. Turning still uses `FacingTurnRate`. The Chest Monster should not slide. No schema change. |

### 2026-11-09 — Ghost Fish attacks inside AttackRange

| Field | Detail |
|-------|--------|
| **Summary** | `ATheGoldenAgeGhostFish` has `AttackRange` (default 120 cm, horizontal, actor origin to actor origin). A player inside `DetectionRange` still starts the NavMesh chase and can claim the server row. `bLoopAttack` becomes true only when the closest detected player is also inside `AttackRange`. Stepping back out of attack range, while still detected, keeps the chase going and finishes the swing already playing. The path now stops at `AcceptanceRadius` center to center, so that 120 cm attack range is reachable. The Chest Monster is unchanged. |
| **Files / systems** | `ATheGoldenAgeGhostFish`; `ATheGoldenAgeMonsterAIController` (`bStopOnOverlap` false). `BP_GhostFish` inherits the C++ default until that property is overridden. |
| **Reason** | Detection should pull the Ghost Fish toward a player. The attack should wait until the player is close enough to hit. |
| **Follow-up** | Live Coding. On `BP_GhostFish`, `DetectionRange` is 250 and `AttackRange` defaults to 120. Keep `AttackRange` at least as large as `AcceptanceRadius` (120), or the fish stops before it can attack. Log in as Hero, step inside 250 cm but stay outside 120 cm: the fish should walk toward you and stay idle. Step inside 120 cm: it should face you and loop the attack. Step back between 120 and 250: it should follow again and finish the current swing, then idle. Leave 250 cm: it should stop, finish the swing, and the claim should drop. No damage. |

### 2026-11-09 — Ghost Fish chases on the NavMesh

| Field | Detail |
|-------|--------|
| **Summary** | While this client owns a Ghost Fish, `ATheGoldenAgeMonsterAIController` projects the fish and the closest detected player onto the NavMesh and calls `MoveToActor`. Partial paths are rejected. The fish faces the player when the path fails or when it is inside `AcceptanceRadius` (120 cm). Walk speed is 250. Leaving range stops the path and still finishes the current attack. `Lvl_Main` has `NavMeshBoundsVolume_0` covering the floor (about -4200 to 4200 cm, height -800 to 1200). |
| **Files / systems** | `TheGoldenAge.Build.cs` (`AIModule`, `NavigationSystem`); `ATheGoldenAgeMonster` authority hooks; `Source/TheGoldenAge/Public/AI/TheGoldenAgeMonsterAIController.h` and `Private/AI/TheGoldenAgeMonsterAIController.cpp`; `ATheGoldenAgeGhostFish`; `Lvl_Main`. |
| **Reason** | A detected player inside the NavMesh should be approached, not only faced. |
| **Follow-up** | `Build.cs` changed, so Live Coding is not enough. Close the editor and compile `TheGoldenAgeEditor`, then reopen. In `Lvl_Main`, press `P` and confirm a green NavMesh over the floor, including the Ghost Fish spawn at (-510, 440, 70). Log in as Hero and step inside 250 cm. The fish should walk to about 120 cm, then face and attack. Step somewhere the NavMesh does not cover: it should stop walking and only face you. Leave range: it stops, finishes the swing, and idles. A second client should see the same path as position snaps. `BP_GhostFish` should show AI Controller Class `TheGoldenAgeMonsterAIController` and Auto Possess AI Disabled. No damage. Other clients do not interpolate position. |

### 2026-11-09 — Hero movement uses the forward clip only

| Field | Detail |
|-------|--------|
| **Summary** | `ABP_Hero` plays idle battle when `BattleMoveDirection` is 0, and `Anim_MoveFWD_Battle_InPlace_TinyHero` for every other value. Back, left, and right no longer have their own clips. Play rate still scales that forward clip. `ABP_Explorer` is unchanged. |
| **Files / systems** | `ABP_Hero`. Comment in `ATheGoldenAgePlayerCharacter::UpdateBattleLocomotionAnimation`. |
| **Reason** | Hero locomotion only needs the forward in-place animation. |
| **Follow-up** | No Live Coding. The Anim Blueprint is already compiled. Play as Hero and move in each direction. The pose should stay the forward battle move, and idle should return when you stop. |

### 2026-11-09 — Hero and Explorer use Anim Blueprints

| Field | Detail |
|-------|--------|
| **Summary** | `BP_Hero` and `BP_Explorer` play locomotion through `ABP_Hero` and `ABP_Explorer` instead of a single animation node. The character still picks the dominant move direction and the speed scale, then copies `BattleMoveDirection` and `LocomotionPlayRate` onto the Anim Instance. The Anim Graph blends idle and the directional clips (0.1 s). Explorer still uses the Animal Hero in-place sprint for every move direction. |
| **Files / systems** | `ATheGoldenAgePlayerCharacter`; `ABP_Hero`; `ABP_Explorer`; mesh Anim Class on `BP_Hero` and `BP_Explorer`. |
| **Reason** | Later locomotion clips should be added in the Anim Graph, the same way monster clips live in their Anim Blueprints. |
| **Follow-up** | Live Coding. Log in as Hero and as Explorer. Idle, then walk forward, back, left, and right. The hero should use the four in-place battle clips. The explorer should sprint in place for every direction. Changing speed should change the move clip's play rate. A remote pawn should still switch clips from position snaps. |

### 2026-11-09 — `wasm-opt` is on the user PATH

| Field | Detail |
|-------|--------|
| **Summary** | Binaryen 133 is installed at `C:\Users\ws65620703\binaryen\binaryen-version_133\bin`, and that `bin` directory is on the Windows user `PATH`. `wasm-opt --version` reports `133`. |
| **Files / systems** | Local Binaryen install. No game or module source change. |
| **Reason** | `spacetime publish` looks for `wasm-opt` and previously uploaded the module unoptimised because the tool was missing. |
| **Follow-up** | Terminals and Cursor that were already open keep their old `PATH` until they are restarted. The module already on `maincloud` stays unoptimised until the next publish. |

### 2026-11-09 — `loop_attack` stays false when no player is nearby

| Field | Detail |
|-------|--------|
| **Summary** | Chest Monster and Ghost Fish set `bLoopAttack` true only while a player is inside `DetectionRange`. Idle and the finishing attack cycle keep it false, and that value is reported with `update_monster`. `release_monster`, disconnect cleanup, and a new seed also store `loop_attack` false. |
| **Files / systems** | `ATheGoldenAgeChestMonster`, `ATheGoldenAgeGhostFish`, `ATheGoldenAgeMonster` idle default, `spacetimedb/src/lib.cpp`. |
| **Reason** | After the last player left, the client set `bLoopAttack` true again for idle, and `release_monster` wrote the same true value into the `monster` table. |
| **Follow-up** | Published to `maincloud` database `c2009abca22226b9b908c5d99782eb9da9ffa21e9de7158c7f17a6c84c3d5b13` on 2026-11-09. No schema change, so the client bindings stay valid. `wasm-opt` was not installed; the module uploaded unoptimised. Rows already sitting idle keep their old `loop_attack` true until the next claim and release. Live Coding, then stop PIE if it is running. Walk into a monster and back out: while you are in range `loop_attack` is true; after the last swing and after release it is false. |

### 2026-11-09 — Monster updates are no longer sent at 100 Hz

| Field | Detail |
|-------|--------|
| **Summary** | The owner still sends `update_monster` immediately when `bIsAttacking` or `bLoopAttack` changes. Position and rotation wait at least 0.05 s, and are sent only after the monster moves 10 cm or yaws 5 degrees. A monster that has finished turning sends nothing. Other clients teleport to the reported position and turn toward the latest yaw at `FacingTurnRate` (480 deg/s on the Chest Monster and Ghost Fish). The player transform stays at 100 Hz. No schema change. |
| **Files / systems** | `ATheGoldenAgeMonster::ReportOwnedState` and `TurnTowardServerYaw`; `GetFacingTurnRate` on the Chest Monster and Ghost Fish. |
| **Reason** | A turning monster was adding one reducer call per owned monster at 100 Hz on top of the player's own updates. |
| **Follow-up** | Live Coding, then stop PIE if it is running. With two clients, walk around a monster on client A. Client B should see a continuous turn, a little behind A, and the attack should still start with the swing. An idle monster should not keep calling `update_monster`. |

### 2026-11-09 — Server-persistent monsters

| Field | Detail |
|-------|--------|
| **Summary** | The public `monster` table stores kind, spawn transform, live transform, owner, and attack flags. `UTheGoldenAgeMonsterSync` spawns `BP_ChestMonster` (`kind` 0) at (-30, 420, 70) and `BP_GhostFish` (`kind` 1) at (-510, 440, 70) from those rows. The first logged-in client that sees a player inside `DetectionRange` calls `claim_monster` and then runs the local face-and-attack logic. It calls `update_monster` at 100 Hz (`SyncIntervalSeconds` 0.01) only when position, rotation, or the attack flags change. It calls `release_monster` after the player leaves and the current attack cycle finishes. Other clients snap to the row and play the same anim flags. Disconnect, or a connection switching usernames, clears that player's claims and sets the monster idle. The two hand-placed actors were removed from `Lvl_Main`. |
| **Files / systems** | `spacetimedb/src/lib.cpp`; `UTheGoldenAgeMonsterSync`; `UTheGoldenAgePlayerSync` (table and reducer callbacks); `ATheGoldenAgeMonster`, `ATheGoldenAgeChestMonster`, `ATheGoldenAgeGhostFish`; `Lvl_Main`. |
| **Reason** | Monsters should stay on the server the same way players do, while the behaviour still runs on a client. |
| **Follow-up** | Publish, seed, and regenerate bindings before Live Coding. From the repo: `spacetime publish c2009abca22226b9b908c5d99782eb9da9ffa21e9de7158c7f17a6c84c3d5b13 --server maincloud --module-path "K:/UE_repos/TheGoldenAge/spacetimedb" --yes=remote,migrate,break-clients`, then `spacetime call c2009abca22226b9b908c5d99782eb9da9ffa21e9de7158c7f17a6c84c3d5b13 seed_monsters --server maincloud --yes`, then `spacetime generate --lang unrealcpp --uproject-dir "K:/UE_repos/TheGoldenAge" --module-path "K:/UE_repos/TheGoldenAge/spacetimedb" --unreal-module-name TheGoldenAge --yes`. `init` will not seed the existing database. The owner is trusted. Monsters do not move yet. `BP_GhostFish` still needs reparenting to `ATheGoldenAgeGhostFish` after Live Coding. `spacetime generate` also wrote a second `TheGoldenAge.cpp` and `TheGoldenAge.h` at `Source/TheGoldenAge/`. Those copies were removed. The module entry stays `Private/TheGoldenAge.cpp` and `Public/TheGoldenAge.h`. If generate writes the root copies again, delete them before compiling. Unreal Build Tool rejects two inputs with the same filename. |

### 2026-11-09 — Ghost Fish has its own monster class

| Field | Detail |
|-------|--------|
| **Summary** | Added `ATheGoldenAgeGhostFish`, a child of `ATheGoldenAgeMonster`. It copies the Chest Monster face-and-attack tick: closest player, `bIsAttacking`, and `bLoopAttack` until the sequence whose name contains `Attack` finishes. `BP_GhostFish` is still parented to `ATheGoldenAgeChestMonster` until that Blueprint is reparented after Live Coding. |
| **Files / systems** | `TheGoldenAgeGhostFish.h/.cpp`. `BP_GhostFish` (`ABP_GhostFish`, `DetectionRange` 250) and the placed `Lvl_Main` actor stay on the Chest Monster class until reparent. `BP_Swarm08` stays on `ATheGoldenAgeChestMonster`. |
| **Reason** | Ghost Fish needs its own class so later behaviour can change without editing the Chest Monster. |
| **Follow-up** | Live Coding. If the new class is missing from the parent picker, restart the editor once so the new reflected type is registered. Then reparent `BP_GhostFish` to `ATheGoldenAgeGhostFish`, compile the Blueprint, and save. |

### 2026-11-09 — Hero still saw the Chest Monster after login

| Field | Detail |
|-------|--------|
| **Summary** | Monster visibility now uses the pawn that was just possessed, and the local pawn applies it again each tick. `AController::Possess` calls `PossessedBy` before `SetPawn`, so the old lookup still saw no local Hero and left every monster visible. |
| **Files / systems** | `ATheGoldenAgeMonster::ApplyLocalViewerVisibility`; `ATheGoldenAgePlayerCharacter::PossessedBy` and the first local tick. |
| **Reason** | Logging in as Hero still showed both the Chest Monster and Ghostfish. |
| **Follow-up** | Live Coding, then stop PIE if it is running. Log in as Hero: Ghostfish visible, Chest Monster hidden. Log in as Explorer: the opposite. |

### 2026-11-09 — Actor tags use capital case

| Field | Detail |
|-------|--------|
| **Summary** | The role and monster actor tags are `Hero`, `Explorer`, `Trap`, `Ghost`, and `Monster`, matching `Player`. |
| **Files / systems** | `ATheGoldenAgePlayerCharacter`, `ATheGoldenAgeMonster`, `BP_Hero`, `BP_Explorer`, `BP_ChestMonster`, `BP_GhostFish`, placed actors in `Lvl_Main`. |
| **Reason** | Tag names should use a capital first letter. |
| **Follow-up** | Live Coding, then stop PIE if it is running. The behavior is unchanged because these are the same tags with new spelling. |

### 2026-11-09 — Role tags hide the other monster

| Field | Detail |
|-------|--------|
| **Summary** | Chest Monster is tagged `trap` and `monster`. Ghostfish is tagged `ghost` and `monster`. Hero is tagged `hero` (and `Player`). Explorer is tagged `explorer` (and `Player`). After the local pawn is possessed, a hero sees ghost monsters and an explorer sees trap monsters. Monster detection still gathers only actors tagged `Player`. |
| **Files / systems** | `ATheGoldenAgeMonster::ApplyLocalViewerVisibility`; `ATheGoldenAgePlayerCharacter` role tags; `BP_ChestMonster`, `BP_GhostFish`, `BP_Hero`, `BP_Explorer`; `Lvl_Main` Ghostfish at (370, 420, 70) and the placed Chest Monster tags. |
| **Reason** | Each role should see only its monster type, while both roles remain detectable as players. |
| **Follow-up** | Live Coding, then stop PIE if it is running and play `Lvl_Main`. Log in as Hero and confirm Ghostfish is visible and the Chest Monster is not. Log in as Explorer and confirm the opposite. Walk into either creature: it still faces and attacks a nearby `Player`, including the role that cannot see it. `BP_Swarm08` has none of these tags, so both roles still see it. Hidden monsters still collide. |

### 2026-11-09 — Swarm08 idle and attack

| Field | Detail |
|-------|--------|
| **Summary** | `BP_Swarm08` uses the Chest Monster parent, detection, facing, and capsule. The mesh is polyart `Swarm08_SK`. `ABP_Swarm08` plays looping `Swarm08_Idle_Anim` until a player is inside `DetectionRange` (250), then `Swarm08_Attack_Anim`. Leaving range finishes the current attack cycle before idle, same as the Chest Monster. One instance is in `Lvl_Main` at (-30, 920, 70). |
| **Files / systems** | `BP_Swarm08`; `ABP_Swarm08`; polyart `Swarm08_Idle_Anim` and `Swarm08_Attack_Anim` (`bLoop`); `Lvl_Main` actor `BP_Swarm08_C_0`. |
| **Reason** | Swarm08 should behave like the Chest Monster, with only idle and attack for now. |
| **Follow-up** | Live Coding is not required for these assets. Stop PIE if it is running, then play `Lvl_Main`. Walk to the Swarm08 north of the Chest Monster. The Anim Blueprint preview mesh is unset. |

### 2026-11-09 — Role choice was sending an empty username

| Field | Detail |
|-------|--------|
| **Summary** | Clicking Hero or Explorer logged in with an empty username, so the server rejected it as an invalid name. `SubmitLogin` now copies the credentials before it clears the pending fields. |
| **Files / systems** | `UTheGoldenAgePlayerSync::SubmitLogin`. |
| **Reason** | The role buttons passed `PendingUsername` by reference, and that string was reset before the reducer call. |
| **Follow-up** | Live Coding, then create a new account and choose Hero or Explorer. Login should proceed with the typed username. |

### 2026-11-09 — New players choose Hero or Explorer

| Field | Detail |
|-------|--------|
| **Summary** | After a new username and password, login asks for Hero or Explorer before the player row is created. Existing usernames log in immediately and keep the stored role. The client spawns and possesses `BP_Hero` or `BP_Explorer`. `BP_Explorer` is now a `ATheGoldenAgePlayerCharacter`, same movement, camera, and input as `BP_Hero`, with the dog mesh and Animal Hero clips. |
| **Files / systems** | `spacetimedb/src/lib.cpp` (`player.role`, `login` role argument, default `0` for rows that already exist); Unreal bindings `FPlayerType.Role` and `FLoginArgs.Role`; `UTheGoldenAgeLoginWidget`; `UTheGoldenAgePlayerSync`; `ETheGoldenAgePlayerRole`; `BP_Explorer`. |
| **Reason** | A new account should pick an appearance, and both roles should play with the same character logic. |
| **Follow-up** | Module published to `maincloud` on 2026-11-09 (`player.role` default 0; existing rows kept). Live Coding is still required before PIE, because the published row layout no longer matches the old client. Explorer strafe clips do not exist in the Animal Hero pack, so every move direction uses the forward in-place walk. |

### 2026-11-09 — Chest Monster finishes the current attack before idle

| Field | Detail |
|-------|--------|
| **Summary** | Leaving `DetectionRange` no longer cuts Attack 01. `bLoopAttack` goes false so the cycle already playing runs to its last frame, then `bIsAttacking` becomes false and idle battle resumes. Walking back into range during that cycle makes the attack loop again. |
| **Files / systems** | `ATheGoldenAgeChestMonster`; `ABP_ChestMonster` (`bLoopAttack` on the Attack 01 Loop Animation pin). |
| **Reason** | The blend was switching to idle on the same frame the player left, so the swing stopped mid-animation. |
| **Follow-up** | Live Coding, then stop PIE if it is running and play again. Walk out of range mid-swing and confirm Attack 01 finishes before idle. |

### 2026-11-08 — Placed Chest Monster was still on single-node playback

| Field | Detail |
|-------|--------|
| **Summary** | The `BP_ChestMonster` instance in `Lvl_Main` kept `AnimationSingleNode` and the idle clip after the Blueprint default moved to `ABP_ChestMonster`. Facing still ran in C++, and the attack clip never started. The instance mesh now uses `ABP_ChestMonster`. |
| **Files / systems** | `Lvl_Main` actor `BP_ChestMonsterPolyart_C_1` mesh. |
| **Reason** | The placed actor did not pick up the Blueprint Anim Class change. |
| **Follow-up** | Stop PIE and play again. Walk into range and confirm Attack 01. |

### 2026-11-08 — Chest Monster uses an Animation Blueprint

| Field | Detail |
|-------|--------|
| **Summary** | `ABP_ChestMonster` in `Content/_Main/Blueprint/` plays looping idle battle or Attack 01 from `bIsAttacking` (blend time 0). `BP_ChestMonster` uses that Anim Blueprint. `ATheGoldenAgeChestMonster` no longer calls `PlayAnimation`; each tick it copies `bIsAttacking` onto the Anim Instance. |
| **Files / systems** | `ABP_ChestMonster`; `BP_ChestMonster` mesh Anim Class; `TheGoldenAgeChestMonster.h/.cpp`. |
| **Reason** | Existing and later Chest Monster animation should be authored in an Animation Blueprint. |
| **Follow-up** | Live Coding. Place `BP_ChestMonster` in `Lvl_Main` and walk inside `DetectionRange`. Add further clips in `ABP_ChestMonster`. |

### 2026-11-08 — Revert finishing the Chest Monster attack cycle

| Field | Detail |
|-------|--------|
| **Summary** | Removed the “play out the current Attack 01 cycle” behavior. Leaving `DetectionRange` switches back to idle battle on that frame again. |
| **Files / systems** | `ATheGoldenAgeChestMonster`. |
| **Reason** | Requested revert of the previous change. |
| **Follow-up** | Live Coding. Walk out of range mid-swing and confirm idle starts immediately. |

### 2026-11-08 — Chest Monster finishes the current attack cycle

| Field | Detail |
|-------|--------|
| **Summary** | When the last player leaves `DetectionRange`, Attack 01 stops looping and plays out the cycle already in progress, then idle battle resumes. Re-entering range during that cycle makes the attack loop again. |
| **Files / systems** | `ATheGoldenAgeChestMonster::HandleNearbyPlayers`. |
| **Reason** | Leaving range was cutting the swing off on the same frame. |
| **Follow-up** | Reverted the same day. Do not treat this behavior as current. |

### 2026-11-08 — Shared monster detection; Chest Monster keeps the attack

| Field | Detail |
|-------|--------|
| **Summary** | `ATheGoldenAgeMonster` (abstract) owns `DetectionRange` and each tick calls `HandleNearbyPlayers` with every actor tagged `Player` inside that horizontal range. `ATheGoldenAgeChestMonster` now subclasses it and still faces the closest player, looping Attack 01, or idle battle when the list is empty. |
| **Files / systems** | `TheGoldenAgeMonster.h/.cpp`; `TheGoldenAgeChestMonster` reparented in C++. |
| **Reason** | Later monsters should share player detection and supply their own reaction. |
| **Follow-up** | Live Coding. `BP_ChestMonsterPolyart` is already parented to `ATheGoldenAgeChestMonster`. Place it in `Lvl_Main` to test. No damage yet. |

### 2026-11-08 — Chest Monster faces nearby players and loops Attack 01

| Field | Detail |
|-------|--------|
| **Summary** | Every `ATheGoldenAgePlayerCharacter` has actor tag `Player`. `ATheGoldenAgeChestMonster` finds the closest tagged actor inside `DetectionRange` (default 500, horizontal), yaws toward that actor, and loops `ChestMonster_Attack01_ANIM`. With nobody in range it loops idle battle. |
| **Files / systems** | `TheGoldenAgeChestMonster.h/.cpp`; `TheGoldenAgePlayerCharacter` tag; `BP_TinyHeroPolyart` tag `Player`; `ChestMonster_Attack01_ANIM` `bLoop`. |
| **Reason** | First monster reaction: proximity, facing, and one attack clip, with range editable on the Blueprint. |
| **Follow-up** | After Live Coding, reparent `BP_ChestMonsterPolyart` from `ACharacter` to `ATheGoldenAgeChestMonster` and save. Place it in `Lvl_Main` to test. No damage yet. |

### 2026-11-08 — Chest Monster Blueprint (polyart, idle battle)

| Field | Detail |
|-------|--------|
| **Summary** | Added `BP_ChestMonsterPolyart` under `Content/_Main/Blueprint/`. It is an `ACharacter` using the polyart Chest Monster skeletal mesh, that mesh's physics asset, and a looping idle battle clip. No AI or other animations. |
| **Files / systems** | `Content/_Main/Blueprint/BP_ChestMonsterPolyart`; `ChestMonster_IdleBattle_ANIM` (`bLoop` set true). Mesh and physics asset unchanged (already referenced `ChestMonster_Skeleton` and `ChestMonster_PhysicsAsset`). |
| **Reason** | First monster Blueprint, visual only, so later AI can start from a placed character. |
| **Follow-up** | Place it in `Lvl_Main` when a spawn point is chosen. Add move/attack clips and AI later. Polyart mesh material slot is `DefaultPBR_MAT` (pack import). |

### 2026-11-08 — User compiles manually; agents do not trigger Live Coding

| Field | Detail |
|-------|--------|
| **Summary** | Agents no longer run Live Coding or any other compile after a task. The user compiles manually in the open editor when the work is done. |
| **Files / systems** | `.cursor/rules/unreal-implementation-workflow.mdc`; `PROJECT_CONTEXT.md` — [After making changes](#after-making-changes), [Build and testing](#build-and-testing), [AI agent responsibilities](#ai-agent-responsibilities). |
| **Reason** | Compilation stays under the user's control. |
| **Follow-up** | None. |

### 2026-11-08 — Always-on rule to maintain PROJECT_CONTEXT.md

| Field | Detail |
|-------|--------|
| **Summary** | Added `.cursor/rules/project-context.mdc` (`alwaysApply: true`). Before each task, read `PROJECT_CONTEXT.md`. After each task, update it with the relevant result. |
| **Files / systems** | `.cursor/rules/project-context.mdc`, `.gitignore` (track `.cursor/rules/` only), `PROJECT_CONTEXT.md`. |
| **Reason** | Make the existing context workflow automatic for every agent task, and keep the rule in the repo. |
| **Follow-up** | None. |

### 2026-11-08 — Remote player movement animations

| Field | Detail |
|-------|--------|
| **Summary** | Other online pawns now play the same battle move clips as the local pawn while their snapped transform is changing, and return to idle after they stop. |
| **Files / systems** | `ATheGoldenAgePlayerCharacter` presentation velocity; `UTheGoldenAgePlayerSync::ConfigurePawnPresence` keeps remote actor tick enabled. |
| **Reason** | Remote pawns were teleported with movement disabled and actor tick off, so `GetVelocity()` stayed zero and the idle single-node clip never switched. |
| **Follow-up** | In a two-client session, move one character and confirm the other window shows forward/back/left/right clips, then idle when movement stops. |

### 2026-11-08 — Require Live Coding compile after each task

| Field | Detail |
|-------|--------|
| **Summary** | Agents must run Unreal Live Coding after each implementation task and confirm successful compilation before treating the task as done. |
| **Files / systems** | `PROJECT_CONTEXT.md` — [After making changes](#after-making-changes), [Build and testing](#build-and-testing), [AI agent responsibilities](#ai-agent-responsibilities). |
| **Reason** | Catch C++ compile failures in the open editor before a task is reported complete. |
| **Follow-up** | None. |

### 2026-11-08 — Character stuck on floor while walk anim played

| Field | Detail |
|-------|--------|
| **Summary** | Removed the Z-up plane constraint on `ATheGoldenAgePlayerCharacter`. The capsule sat ~0.5 cm into `Floor_0` and could not be lifted, so movement sweeps failed while velocity still drove the walk animation. |
| **Files / systems** | `TheGoldenAgePlayerCharacter.cpp`; `BP_TinyHeroPolyart` CharacterMovement `bConstrainToPlane` cleared and saved. |
| **Reason** | Editor log: `is stuck and failed to move` against `Floor_0`, normal +Z, location Z=95.50. |
| **Follow-up** | PIE again after Live Coding. |

### 2026-11-08 — Player movement and battle locomotion (`BP_TinyHeroPolyart`)

| Field | Detail |
|-------|--------|
| **Summary** | Added `ATheGoldenAgeGameMode`, `ATheGoldenAgePlayerController`, `ATheGoldenAgePlayerCharacter`; reparented `BP_TinyHeroPolyart`; Enhanced Input assets; four battle in-place move clips + idle via `AnimationSingleNode`. |
| **Files / systems** | `Source/TheGoldenAge/*Player*`, `Config/DefaultEngine.ini`, `Content/_Main/Input/`, `Content/RPGHeroSquad/CharacterBP/BP_TinyHeroPolyart` |
| **Reason** | First playable top-down movement using existing Tiny Hero assets. |
| **Follow-up** | Commit new/changed assets with LFS; verify feel in PIE; add mouse targeting when implementing combat. |

### 2026-11-08 — Document gameplay design and development standards

| Field | Detail |
|-------|--------|
| **Summary** | Expanded `PROJECT_CONTEXT.md` with intended 3D top-down action RPG perspective, *Hades*-inspired camera, *Hades*/MOBA hybrid controls (WASD movement-facing, mouse ground targeting), Enhanced Input policy, C++/Blueprint split, code quality rules, folder guidance, and system responsibilities. Distinguished **[Design]** from **[Impl]** throughout. |
| **Files / systems** | `PROJECT_CONTEXT.md` only (no gameplay code changes). |
| **Reason** | Align agents and developers on long-term input architecture and implementation conventions before first gameplay classes land. |
| **Implementation notes** | Verified: `Source/` still has no `UCLASS` gameplay types; Enhanced Input defaults in config/Build.cs only; no project Input Action assets in Git. |
| **Follow-up** | Implement Player Controller, Character, camera, and first `IA_*` / `IMC_*` assets per [Planned gameplay](#planned-gameplay-design-documented-not-coded). |

### 2026-11-08 — Remove unused `Lvl_M` map

| Field | Detail |
|-------|--------|
| **Summary** | Deleted `Content/_Main/Lvl_M.umap` (not used). Default maps unchanged (`Lvl_Main` only). |
| **Files / systems** | `Content/_Main/Lvl_M.umap` (removed); `PROJECT_CONTEXT.md` |
| **Reason** | Team decision — map will not be used. |
| **Follow-up** | Commit deletion with `git rm` so remote/history no longer ship the asset. |

### 2026-11-08 — Configure Git LFS and UE git exclusions

| Field | Detail |
|-------|--------|
| **Summary** | Added Git LFS patterns for UE and media assets; extended `.gitignore` for IDE/MCP/OS junk; documented team Git/LFS rules in this file. Ran `git lfs install` (hooks updated). **No commit or history rewrite performed.** |
| **Files / systems** | `.gitattributes`, `.gitignore`, `PROJECT_CONTEXT.md` |
| **Reason** | Support collaborative UE development and large binaries (`Content/RPGHeroSquad/`, future Fab imports). |
| **Implementation notes** | LFS: `.uasset`, `.umap`, `fbx`, textures, audio, video, fonts; `Content/**/*.obj` only (avoids C++ `*.obj` in `.gitignore`). Ignore: `.idea/`, `.vscode/`, `.cursor/`, `.codex/`, `.gemini/`, `.mcp.json`, `.DS_Store`, `Thumbs.db`. |
| **Follow-up** | Commit `.gitattributes` + `.gitignore` first; then add content with LFS; optional `git lfs migrate` for old maps; stop tracking `.idea/` if team agrees. Ensure GitHub LFS storage/billing for ~64 MiB+ squad content. |

### 2026-11-08 — Create shared project context document

| Field | Detail |
|-------|--------|
| **Summary** | Added `PROJECT_CONTEXT.md` at repository root after full codebase inspection. |
| **Files / systems** | `PROJECT_CONTEXT.md` (new); references `Source/`, `Config/`, `Content/_Main/`, `TheGoldenAge.uproject`. |
| **Reason** | Enable consistent multi-agent and team development with a single source of truth. |
| **Implementation notes** | Document reflects verified empty-template state: no gameplay C++, two maps, UE 5.8, Enhanced Input defaults, MCP editor plugins. Unknowns explicitly marked. |
| **Dependencies / architecture** | None code-related; process dependency on agents updating this file after each meaningful change. |
| **Follow-up** | When gameplay begins: add GameMode/Pawn, content folders, and update Sections B, D, F; resolve CommonUI. |

---

## Git, Git LFS, and Asset Management Guidelines

Shared rules for **all developers and AI agents**. Remote: `https://github.com/shuang-shawn/TheGoldenAge.git` (Git LFS endpoint enabled on GitHub).

### Prerequisites (each machine)

1. Install [Git LFS](https://git-lfs.com/) (project verified with **3.3.0** on Windows).
2. Clone, then run: `git lfs install` (once per user account).
3. After pull: `git lfs pull` if assets look like small text pointer files instead of binaries.

### Asset management

- All Unreal binary assets **must** be tracked through Git LFS where configured in `.gitattributes` (`.uasset`, `.umap`, textures, audio, etc.).
- **Imported Fab / marketplace content** (e.g. `Content/RPGHeroSquad/`): commit **all** dependencies (meshes, materials, textures, skeletons, animations). Open referencers in editor before push to catch missing pieces.
- **Do not** commit generated UE folders: `Binaries/`, `Intermediate/`, `Saved/`, `DerivedDataCache/`, build artifacts (see `.gitignore`).
- Before adding large binaries, confirm extension is in `.gitattributes` (`git check-attr filter -- <path>` should report `filter: lfs`).
- **`*.obj`:** C++ object files are excluded by `*.obj` in `.gitignore`. 3D Wavefront models under `Content/**/*.obj` are LFS-tracked only if force-added or placed under `Content/` with team awareness — prefer **FBX/GLB** for source art.
- Preserve third-party **licenses and attribution** (Fab/Epic/marketplace) in `Content/` or `Docs/` as required by the license.
- Do not commit **secrets** (Android File Server tokens, API keys, MCP credentials).

### Blueprint and map collaboration

- Avoid editing the **same** `.uasset` or `.umap` at the same time across machines/agents — Git cannot merge UE binaries meaningfully.
- Coordinate **ownership** of major Blueprints, maps (e.g. `Lvl_Main`), and gameplay systems.
- Do not overwrite another developer's work without understanding its purpose.
- Commit often; keep commits **focused** (one map, one feature, or one content pack).
- If a binary conflict occurs, **do not** pick a side blindly — coordinate with the last editor of that asset.

### Git workflow

1. `git pull` (and `git lfs pull`) before starting work.
2. Review `git status` and existing uncommitted changes (especially another agent's WIP).
3. After adding binaries, verify: `git lfs ls-files` lists new paths; files are not 130-byte `version https://git-lfs.github.com/spec/v1` stubs on disk when opened in UE.
4. Commit `.gitattributes` and `.gitignore` when tracking or exclusion rules change.
5. **Never** `git push --force` or rewrite **shared** history without explicit team agreement.
6. Push order for new LFS setup: commit **`.gitattributes` first**, then LFS content (GitHub must know patterns before objects upload).

### AI agent responsibilities

**Before modifying the project**

1. Read `PROJECT_CONTEXT.md` (including this section).
2. Check `git status` and `git diff`.
3. Understand uncommitted work; do not clobber another developer or agent's changes.

**After modifying the project**

1. **Do not compile.** Leave Live Coding to the user (see [After making changes](#after-making-changes)).
2. Review `git diff` and `git lfs status` (if available).
3. Confirm new binaries are LFS-tracked, not plain blobs.
4. Update `PROJECT_CONTEXT.md` if Git conventions, content layout, or repo state changed materially.
5. Add a [Development Change Log](#h-development-change-log) entry for meaningful repo/config changes.

### Current repository state (LFS)

Verified 2026-12-05 on `main` (`git-lfs` 3.3.0). Hooks are installed (`filter.lfs.required=true`, `pre-push`, `post-checkout`, `post-commit`, `post-merge`).

| Item | Status |
|------|--------|
| **LFS rules in `.gitattributes`** | Committed on `main` |
| **`git lfs ls-files` on HEAD** | **663** pointers: 645 `.uasset`, 16 `.umap`, 2 `.png` (`Content/Slate/Cursor.png`, `Plugins/SpacetimeDbSdk/Resources/Icon128.png`) |
| **Working tree assets** | `Content/` on disk matches those tracked files. `*_BuiltData.uasset` stays gitignored. |
| **History** | `git lfs migrate info` reports ~220 MB already in LFS (796/797 historical LFS objects). Two old `.umap` blobs (~50 KB) are still plain Git. |
| **Optional history rewrite** | Not required. Run `git lfs migrate import` only with team agreement; it rewrites history and needs a force-push. |

**Optional migration plan (do not run without team + remote coordination)**

1. Ensure everyone has pushed or backed up work; announce maintenance window.
2. Commit and push current `.gitattributes` on `main`.
3. On a clean clone, migrate history (example — adjust includes as needed):

   ```bash
   git lfs migrate import --include="*.umap,*.uasset" --everything
   ```

4. All collaborators: **re-clone** or hard-reset to the new history per Git LFS migrate docs; **never** mix old and new history.
5. Force-push only if **all** team members agree and GitHub is the single source of truth.

**Stop tracking IDE metadata (recommended follow-up)**

`.idea/` is still in the initial commit but now **gitignored**. To remove from the index without deleting local files:

```bash
git rm -r --cached .idea/
git commit -m "Stop tracking Rider .idea metadata"
```

### Adding more binary assets

`Content/RPGHeroSquad/` and `Content/MonsterForSurvivalGame/` are already on `main` as LFS pointers.

1. Confirm the extension is in `.gitattributes` (`git check-attr filter -- <path>` reports `filter: lfs`).
2. `git add` the new files.
3. Verify: `git lfs status` and `git lfs ls-files` list the new paths before commit.
4. Commit and push. GitHub stores the objects on the LFS endpoint.

---

## Appendix: Environment setup (optional)

| Item | Notes |
|------|--------|
| **Engine** | Install UE **5.8** and associate with `TheGoldenAge.uproject` |
| **Git LFS** | Required for content work; `git lfs install` after clone |
| **unreal-mcp** | Optional; run local server on port 8000 if using Cursor/VS MCP configs (gitignored under `.cursor/`, `.vscode/`) |
| **Android File Server** | If used, tokens live in `Config/DefaultEngine.ini` — **rotate/regenerate if leaked**; do not commit secrets to shared docs |

---

## Quick reference

| Question | Answer |
|----------|--------|
| Default map? | `Content/_Main/Lvl_Main` |
| Game module? | `Source/TheGoldenAge/` |
| Intended genre / camera? | **3D top-down action RPG** (*Hades*-style); [Gameplay design requirements](#gameplay-design-requirements) |
| Player controls (design)? | WASD movement; mouse ground targeting for combat; no idle cursor-facing |
| Input system? | **Enhanced Input** (project assets **not** created yet) |
| C++ vs Blueprint? | C++ core; Blueprint children for tuning |
| Default pawn? | `BP_TinyHeroPolyart` via `ATheGoldenAgeGameMode` |
| Any custom C++ gameplay classes? | **Yes** — GameMode, PlayerController, PlayerCharacter |
| Multiplayer? | **Not configured** |
| Where to log agent work? | [Development Change Log](#h-development-change-log) |
| Git LFS / assets? | [Git, Git LFS, and Asset Management Guidelines](#git-git-lfs-and-asset-management-guidelines) |

---

*End of PROJECT_CONTEXT.md*
