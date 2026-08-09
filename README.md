# Unreal Engine 5 Zombie Survival Wave Shooter

A third-person zombie survival shooter developed in C++ and Blueprints using Unreal Engine 5.2.

The player must survive ten increasingly large waves of zombies while managing health, stamina, and ammunition. Walker, runner, and brute enemies patrol the environment, detect the player, pursue them using Unreal Engine navigation, and attack at close range. An automatic assault rifle, resource pickups, an inventory interface, and a complete HUD support the main gameplay loop.

## Features

- Ten-wave survival mode with an increasing number of enemies
- Walker, runner, and brute zombie variants
- Navigation mesh based spawning, patrolling, pursuit, and attack behaviour
- Sight and proximity based player detection
- Automatic hitscan assault rifle with ammunition and reloading
- Muzzle flash, impact particles, zombie ragdolls, and combat audio
- Health, stamina, sprinting, crouching, and stamina-limited jumping
- Health, ammunition, and stamina pickups
- Inventory interface with pickup prompts and item actions
- HUD showing player status, ammunition, inventory, and wave progress
- Main menu, game over screen, and victory screen
- Enhanced Input support for keyboard, mouse, and controller
- C++ gameplay systems exposed to Blueprints for asset-specific configuration and presentation

## Maps

| Map | Purpose |
| --- | --- |
| `MainMenu_Level` | Main menu and entry point for the game |
| `Gameplay_Level` | Playable survival environment containing the wave, AI, combat, pickup, and HUD systems |

`MainMenu_Level` is configured as the default editor and game map. Both maps are stored under `Content/ThirdPerson/Maps`.

## Controls

| Key or input | Action |
| --- | --- |
| <kbd>W</kbd> / <kbd>A</kbd> / <kbd>S</kbd> / <kbd>D</kbd> | Move |
| Mouse movement | Look and aim |
| Left mouse button | Fire the equipped weapon |
| <kbd>R</kbd> | Reload |
| Hold <kbd>Left Shift</kbd> | Sprint while stamina is available |
| <kbd>Left Ctrl</kbd> | Toggle crouching |
| <kbd>Space</kbd> | Jump while enough stamina is available |
| <kbd>E</kbd> | Pick up a nearby item |
| <kbd>I</kbd> | Open or close the inventory |

Equivalent controller actions are included in the Enhanced Input mapping context.

## Requirements

- Windows 10 or Windows 11
- Unreal Engine 5.2
- Visual Studio 2022 with the **Game development with C++** workload
- MSVC v143 platform toolset
- Windows 10 SDK or Windows 11 SDK
- A DirectX 12-compatible graphics device with Shader Model 6 support
- Git LFS for downloading the Unreal Engine binary assets

## Building and running

1. Install Git LFS if it is not already installed, then clone the repository:

   ```powershell
   git lfs install
   git clone https://github.com/JackGore02/ue5-zombie-survival-wave-shooter.git
   cd ue5-zombie-survival-wave-shooter
   ```

2. Right-click `ZombieWaveShooter.uproject` and select **Generate Visual Studio project files**.
3. Open `ZombieWaveShooter.sln` in Visual Studio 2022.
4. Select **Development Editor** and **Win64**.
5. Choose **Build > Build Solution** or press <kbd>Ctrl</kbd>+<kbd>Shift</kbd>+<kbd>B</kbd>.
6. Open `ZombieWaveShooter.uproject` in Unreal Engine 5.2.
7. Start the game from `MainMenu_Level`, or open `Gameplay_Level` and press **Play**.

Generated `Binaries`, `DerivedDataCache`, `Intermediate`, `Saved`, and Visual Studio solution files are intentionally excluded from the repository. Unreal Engine and Visual Studio recreate them locally when required.

## Gameplay

- The player begins with 100 health and 100 stamina.
- The game contains ten waves, beginning with five zombies and adding two more enemies to each successive wave.
- Zombies are selected from weighted walker, runner, and brute variants and spawned at valid random navigation mesh locations.
- Zombies patrol between reachable positions until sight or proximity detection alerts them to the player.
- Alerted zombies pursue the player, rotate towards them, and use animation-driven close-range attacks.
- The assault rifle fires repeated line traces from the camera, consumes magazine ammunition, and can be replenished from reserve ammunition.
- Sprinting drains stamina continuously, while jumping consumes a fixed amount. Stamina regenerates while the player is grounded and not actively sprinting.
- Health, ammunition, and stamina pickups are distributed among configured spawn points at the beginning of the game.
- The HUD reports health, stamina, ammunition, inventory contents, the current wave, and the number of remaining zombies.
- Eliminating every zombie immediately begins the next wave.
- Surviving all ten waves displays the victory screen. Losing all health displays the game over screen.

## Project structure

```text
ZombieWaveShooter.uproject
|-- Config/                                     # Engine, game, input, and editor settings
|-- Content/
|   `-- ThirdPerson/
|       |-- Maps/                               # Main menu and gameplay levels
|       |-- Blueprints/
|       |   |-- AI/Zombies/                     # Walker, runner, brute, and base zombie classes
|       |   |-- Character/                      # Playable survivor configuration
|       |   |-- Core/                           # Menu and survival game modes
|       |   |-- Gameplay/                       # Weapons, pickups, and spawn manager
|       |   `-- HUD/                            # Gameplay HUD configuration
|       |-- Input/                              # Enhanced Input actions and mapping context
|       |-- UMG/                                # Menus, HUD panels, inventory, and result screens
|       |-- Animations/                         # Player and zombie animation assets
|       |-- Characters/                         # Survivor and zombie meshes
|       |-- Meshes/                             # Weapon, pickup, and environment meshes
|       |-- Materials/                          # Character, object, and environment materials
|       |-- Textures/                           # Character, object, and environment textures
|       |-- SFX/                                # Weapon, player, zombie, and pickup audio
|       `-- VFX/                                # Muzzle flash and impact particle effects
|-- Source/
|   |-- ZombieWaveShooter.Target.cs             # Game target
|   |-- ZombieWaveShooterEditor.Target.cs       # Editor target
|   `-- ZombieWaveShooter/
|       |-- AI/
|       |   `-- ZombieBase.*                    # Detection, navigation, combat, and death behaviour
|       |-- Character/
|       |   `-- ZombieWaveShooterCharacter.*    # Movement, stamina, health, input, and weapon control
|       |-- Core/
|       |   `-- ZombieWaveShooterGameMode.*     # Wave progression and win or loss states
|       |-- Gameplay/
|       |   |-- SpawnManager.*                  # Weighted pickup and zombie spawning
|       |   |-- WeaponBase.*                    # Hitscan firing, ammunition, effects, and audio
|       |   `-- PickupBase.*                    # Base class for Blueprint pickup actors
|       |-- UI/
|       |   `-- GameplayHUD.*                   # HUD and crosshair creation
|       |-- DataStructures/                     # Inventory, pickup, and zombie configuration types
|       `-- Interfaces/                         # Action, attack, and damage contracts
`-- Platforms/                                  # Platform-specific Unreal configuration
```

## How it works

`AZombieWaveShooterGameMode` owns the wave state. It begins at wave one, calculates the required enemy count from the base amount and per-wave increase, and asks `ASpawnManager` to create the zombies. Each enemy notifies the game mode when it dies. Clearing a wave advances immediately to the next one, while completing the final wave disables gameplay and displays the victory interface.

`ASpawnManager` uses weighted Blueprint class lists for both zombies and pickups. Zombie positions are chosen from reachable navigation mesh points and validated with ground traces, collision clearance checks, and navigation projection before spawning. Pickups are placed at shuffled target points, up to the configured maximum.

`AZombieBase` combines pawn sensing with a proximity sphere. Newly spawned zombies patrol random reachable points until they see or overlap the player. They then use an AI controller to follow the player, stop within attack range, rotate towards the target, and perform sphere-trace attacks timed by animation notifications. On death, movement and collision are disabled, the skeletal mesh enters ragdoll simulation, and the actor is removed after a delay.

`AZombieWaveShooterCharacter` handles Enhanced Input, third-person movement, health, stamina, sprinting, crouching, jumping, and weapon commands. `AWeaponBase` performs camera-directed line traces, applies damage to zombie actors, manages magazine and reserve ammunition, and creates the appropriate firing, impact, and audio feedback.

Blueprints configure the concrete player, enemy variants, assault rifle, pickups, maps, and presentation assets. UMG widgets display the crosshair, player status, ammunition, inventory, pickup prompts, wave information, menus, and final game state.

## Disclaimer

This project was developed as commissioned coursework for university assessment. The source code presented here is published solely for educational and portfolio purposes only. No permission is granted to reproduce, distribute, submit, or adapt it without prior written permission.
