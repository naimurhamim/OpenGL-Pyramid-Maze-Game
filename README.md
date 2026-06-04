```
  ██████╗ ██╗   ██╗██████╗  █████╗ ███╗   ███╗██╗██████╗ 
  ██╔══██╗╚██╗ ██╔╝██╔══██╗██╔══██╗████╗ ████║██║██╔══██╗
  ██████╔╝ ╚████╔╝ ██████╔╝███████║██╔████╔██║██║██║  ██║
  ██╔═══╝   ╚██╔╝  ██╔══██╗██╔══██║██║╚██╔╝██║██║██║  ██║
  ██║        ██║   ██║  ██║██║  ██║██║ ╚═╝ ██║██║██████╔╝
  ╚═╝        ╚═╝   ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝     ╚═╝╚═╝╚═════╝ 
  ███╗   ███╗ █████╗ ███████╗███████╗
  ████╗ ████║██╔══██╗╚══███╔╝██╔════╝
  ██╔████╔██║███████║  ███╔╝ █████╗  
  ██║╚██╔╝██║██╔══██║ ███╔╝  ██╔══╝  
  ██║ ╚═╝ ██║██║  ██║███████╗███████╗
  ╚═╝     ╚═╝╚═╝  ╚═╝╚══════╝╚══════╝
```

# 🏛️ Pyramid Maze — Horror Survival Maze Game

### *A 3D Procedural Horror Maze Set Inside an Ancient Pyramid — 4 Enemy Types, 3 Traps, Keys, Potions & Full Atmospheric FX — Built with C++ and OpenGL/GLUT*

> **An atmospheric horror survival game set inside and outside an ancient pyramid.**
> Navigate a procedurally generated 45×45 maze carved by recursive backtracking, collect Gold and Silver keys to unlock sealed doors, defeat Skeletons, Wraiths, Spiders, and Ghosts, and survive spike traps, poison gas, and falling rocks.
> Features flaming torches with flicker lighting, blood splatters, cobwebs, blinking wall eyes, a central mummy boss chamber, jump scares, screen flicker, atmospheric fog, and a fully animated outside pyramid environment with birds and clouds.

[![Made by](https://img.shields.io/badge/Made%20by-MD%20Naimur%20Rashid-7d3c98?style=flat-square)](#)
[![Year](https://img.shields.io/badge/Year-2026-7d3c98?style=flat-square)](#)
[![Course](https://img.shields.io/badge/Course-Computer%20Graphics%20%26%20Animation-orange?style=flat-square)](#)
[![C++](https://img.shields.io/badge/C++-00599C?style=flat-square&logo=c%2B%2B&logoColor=white)](#)
[![OpenGL](https://img.shields.io/badge/OpenGL-5586A4?style=flat-square&logo=opengl&logoColor=white)](#)
[![FreeGLUT](https://img.shields.io/badge/FreeGLUT-MinGW64-green?style=flat-square)](#)

---

## 🎬 Demo Video

[![Pyramid Maze Demo](https://img.youtube.com/vi/YOUR_VIDEO_ID_HERE/maxresdefault.jpg)](https://youtu.be/YOUR_VIDEO_ID_HERE)

**▶ [Watch Full Demo on YouTube](https://youtu.be/YOUR_VIDEO_ID_HERE)**

*(Replace `YOUR_VIDEO_ID_HERE` with your actual YouTube video ID)*

---

## 📸 What You Get

A complete horror survival experience spanning an outdoor pyramid scene and a procedurally generated interior maze. Below is a tour of the major features — every system is fully implemented and runs locally.

---

### 🗺️ 1. Procedural Maze Generation

> A **45×45 cell maze** carved using **recursive backtracking** (depth-first DFS). Every playthrough produces a unique layout. A handcrafted **central 9×9 chamber** is carved at the maze centre and connected by four cardinal corridors — this is where the **Mummy** awaits. 80 random extra passages prevent dead-end-only exploration.

---

### 👹 2. Four Enemy Types

> **Skeleton** (balanced, patrol + chase, 3 HP) · **Wraith** (fast-moving, high detection range) · **Spider** (low HP, erratic movement) · **Ghost** (all-rounder, random patrol axis). Enemies switch from patrol to chase mode when the player enters their detection range. Random enemy spawning continues throughout gameplay with a configurable cap of 30 simultaneous enemies.

---

### ⚠️ 3. Three Trap Types

> **Spike Trap** (25 damage, triggers on step) · **Poison Gas** (10 damage per tick, area linger) · **Falling Rocks** (20 damage, ceiling drop). Traps have cooldown timers and animated states. Randomly placed throughout open cells of the maze, excluding the outer border ring.

---

### 🔑 4. Key & Locked Door System

> A **Gold Key** and **Silver Key** are hidden in the maze. Locked doors block critical paths and require the matching key to open. Doors play an opening animation (`openAnim` lerp). The player's key inventory is displayed on the HUD at all times.

---

### 🧪 5. Potion System

> **Health Potions** are scattered throughout the maze (roughly 1-in-18 open cells). They bob and glow with an outer pulse. Enemies have a **35% chance** to drop a potion on death. Collecting a potion restores player energy. Potions rotate continuously so they are easy to spot from a distance.

---

### 🕯️ 6. Torch Lighting & Atmospheric Horror

> **Flaming torches** are placed throughout the maze walls with per-torch flicker intensity computed via sine offset. **Blood splatters** decorate floor and walls. **Cobwebs** appear in corners with ≥2 adjacent walls. **Blinking wall eyes** open and shut on their own timers. **Skull decorations** litter the floor. **Lightning flashes** and **screen flicker** fire at random horror events.

---

### 🌅 7. Outside Environment

> Before entering the pyramid, the player starts **outside** with a full exterior scene: animated **clouds** drifting across the sky, **birds** flapping overhead, the **pyramid structure** visible ahead, and atmospheric **fog** controlled by `globalFogDensity`. The `OUTSIDE` → `INSIDE` transition is triggered by approaching the pyramid entrance.

---

### 🎯 8. Full HUD, Screen Effects & Jump Scares

> **Energy bar** · **Ammo counter** · **Score** · **Key inventory** · **Reload indicator** · **Blood overlay** that fades in/out on damage · **Screen shake** · **Heartbeat phase** animation at low health · **Breath fog** effect · **Jump scare alpha flash** · **Whisper / creak event timers** for audio-ready horror hooks.

---

## ✨ Features

| Feature | Description |
|---|---|
| 🗺️ **Procedural Maze** | 45×45 recursive-backtracking DFS maze with central boss chamber every run |
| 👹 **Four Enemy Types** | Skeleton · Wraith · Spider · Ghost — patrol, chase, spawn animation, death timer |
| ⚠️ **Three Trap Types** | Spike · Poison Gas · Falling Rocks — cooldown, trigger, animated states |
| 🔑 **Key System** | Gold & Silver keys unlock sealed doors with open animation |
| 🧪 **Potion Drops** | Scattered health potions + 35% enemy death drop, bob & glow FX |
| 🕯️ **Torch Flicker** | Per-torch flicker intensity via sine offset, placed throughout maze walls |
| 🩸 **Blood & Cobwebs** | Floor/wall blood splatters, corner cobwebs, skull floor props |
| 👁️ **Wall Eyes** | Blinking eyes embedded in walls that open/shut independently |
| ⚡ **Horror Events** | Lightning flash, screen flicker, jump scares, whisper/creak timers |
| 🌅 **Dual Environment** | Outside pyramid scene (clouds, birds, fog) + inside maze (torches, horror) |
| 💊 **Particle System** | Dust, ember (torch), blood burst, spark — 500-particle pool |
| 🎮 **Game States** | Menu · Outside · Inside · Pause · Win · Game Over |
| 🔫 **Combat** | Shoot gun (30 ammo, 2 s reload), melee enemies on touch, score on kill |

---

## 🛠️ Tech Stack

| Component | Technology |
|---|---|
| **Language** | C++11 |
| **Graphics API** | OpenGL (Legacy / Fixed-Function Pipeline) |
| **Windowing & Input** | GLUT (`GL/glut.h`) |
| **Math** | Custom `Vec3` struct with +, -, *, length, normalize, dot |
| **Containers** | `std::vector`, `std::queue` for enemies, traps, particles, torches, props |
| **Maze Algorithm** | Recursive Backtracking DFS (`carveMaze`) |
| **Compiler** | MinGW64 `g++` (`C:\msys64\mingw64\bin\g++.exe`) |
| **Linker Flags** | `-lfreeglut -lopengl32 -lglu32 -mwindows` |
| **Platform Tested** | Windows 11 |

---

## 📁 Project Structure

```
pyramid-maze/
│
├── README.md                  # This file
│
└── 📁 src/
    ├── main.cpp               # Entire game — 3696 lines, single translation unit
    │                          #   ├── Constants, enums (GameState, EnemyType, TrapType)
    │                          #   ├── Vec3 math struct
    │                          #   ├── Player, Enemy, Trap, Particle, Torch structs
    │                          #   ├── Horror props: Skull, BloodSplatter, Cobweb, WallEyes
    │                          #   ├── Items: LockedDoor, KeyItem, Potion
    │                          #   ├── Maze generation (recursive DFS + chamber carving)
    │                          #   ├── Particle system (500-particle pool)
    │                          #   ├── Trap, potion, torch, prop setup & draw
    │                          #   ├── Enemy AI, spawn system, death animations
    │                          #   ├── Outside scene (pyramid, clouds, birds)
    │                          #   ├── Inside scene (maze walls, floor, ceiling, torches)
    │                          #   ├── Horror event system & HUD overlay
    │                          #   └── GLUT callbacks (display, idle, keyboard, mouse)
    └── output.exe             # Pre-compiled Windows executable
```

---

## 🚀 Getting Started

### Prerequisites

- **Windows OS**
- **MinGW64** with `g++` installed at `C:\msys64\mingw64\bin\g++.exe`
- **FreeGLUT**, **OpenGL**, and **GLU** libraries (included with MinGW64/MSYS2)

### 1. Open a terminal in the root folder

Navigate to the `ProjectsUnderVS` root directory (the folder containing `build.bat`).

### 2. Run the build script

**Option A — Double-click `build.bat`** from File Explorer, then type:
```
pyramid-maze
```

**Option B — From the command prompt:**
```cmd
build.bat
```
When prompted, enter `pyramid-maze` and press Enter.

### 3. Manual compile (advanced)

If you want to compile directly without the build script:
```cmd
C:\msys64\mingw64\bin\g++.exe "projects\pyramid-maze\src\main.cpp" ^
  -o "projects\pyramid-maze\src\output.exe" ^
  -I "C:\msys64\mingw64\include" ^
  -L "C:\msys64\mingw64\lib" ^
  -lfreeglut -lopengl32 -lglu32 -mwindows
```

### 4. Run the game

After a successful build the game launches automatically. You can also run the pre-built binary directly:
```cmd
projects\pyramid-maze\src\output.exe
```

### Controls

| Key / Input | Action |
|---|---|
| `W A S D` | Move forward / left / backward / right |
| `Shift` | Run (doubles movement speed, drains energy) |
| `Mouse` | Look around (yaw + pitch) |
| `Left Click` | Shoot |
| `R` | Reload (2-second reload animation) |
| `ESC` | Pause / resume |
| `Enter` | Confirm menu selection |

---

## ⚙️ How It Works

```
Startup — generateMaze() carves 45×45 DFS maze + central chamber
        ↓
Setup Pass — place torches, skulls, cobwebs, blood, wall eyes, traps,
             potions, keys, locked doors, initial enemies
        ↓
Game Loop (glutIdleFunc)
        ↓
State Check
   ├── MENU      → render title + options
   ├── OUTSIDE   → render pyramid exterior (clouds, birds, fog)
   ├── INSIDE    → run full horror simulation
   ├── PAUSE     → freeze world, overlay pause panel
   ├── WIN       → victory screen
   └── GAME_OVER → death screen + restart option
        ↓
[INSIDE update path]
        ↓
Player Update
   ├── WASD movement → canMoveTo() AABB collision vs maze tiles + locked doors
   ├── Mouse delta → yaw / pitch camera
   ├── Run speed check → energy drain
   ├── Damage cooldown tick
   └── Screen shake / blood overlay / heartbeat decay
        ↓
Enemy Update (per enemy)
   ├── Spawn animation timer (rise from ground)
   ├── Distance to player → switch patrol ↔ chase
   ├── canMoveTo() movement with wall avoidance
   ├── Touch range check → apply melee damage + blood overlay
   └── Death timer → remove + drop potion (35%)
        ↓
Trap Update
   ├── Player proximity check → trigger
   ├── Apply type damage (spike / poison / rock)
   └── Cooldown reset
        ↓
Horror Events
   ├── Lightning flash timer → screen white burst
   ├── Screen flicker toggle
   ├── Jump scare alpha pulse
   └── Ambient horror sound hooks (whisper / creak timers)
        ↓
Particle Update — gravity, lifetime, blood pool on floor
        ↓
Potion & Key Collect — proximity pickup, HUD update
        ↓
Render
   ├── Maze geometry (wall cubes, floor, ceiling quads)
   ├── Torches with flicker point lights
   ├── Horror props (skulls, cobwebs, blood, wall eyes)
   ├── Enemies + traps + potions + keys + locked doors
   ├── Mummy in central chamber
   ├── Particles
   └── 2D HUD (energy, ammo, score, keys, overlays)
```

---

## 📊 System Architecture

**1. State layer** — `GameState` enum (`MENU` → `OUTSIDE` → `INSIDE` → `PAUSE` → `WIN` → `GAME_OVER`) drives update and render paths independently.

**2. World layer** — `int maze[45][45]` encodes walls (`1`) and open cells (`0`). Collision uses `canMoveTo(x, z, radius)` with four-corner checks. Locked doors are overlaid as a separate collision layer.

**3. Generation layer** — `generateMaze()` calls recursive `carveMaze(r, c)` then carves the central chamber and four access corridors. 80 random wall removals create loops. Horror props are seeded from open-cell scans after generation.

**4. Entity layer** — All enemies, traps, particles, torches, and props live in `std::vector` pools. The particle pool is pre-allocated to 500 slots; unused slots flagged `alive = false` are recycled without new allocations.

**5. Horror layer** — Independent float timers (`lightningTimer`, `flickerTimer`, `whisperTimer`, `horrorEventTimer`) fire random atmospheric events each frame. Jump scares are triggered by proximity to specific cells.

**6. Rendering layer** — Fixed-function OpenGL 1.x. The outside scene uses `glFogf` distance fog and renders clouds/birds as animated geometry. Inside the maze, `GL_POINT_LIGHT` per torch simulates flickering illumination.

---

## 🤝 Contributing

1. Fork the repo
2. Create your feature branch: `git checkout -b feature/AmazingFeature`
3. Commit your changes: `git commit -m 'Add AmazingFeature'`
4. Push: `git push origin feature/AmazingFeature`
5. Open a Pull Request

---

## 📄 License

Licensed under the **MIT License**.

---

## 🙏 Acknowledgements

- **OpenGL** & **GLUT / FreeGLUT** — the rendering and windowing backbone used throughout this project.
- **MinGW64 / MSYS2** — GCC toolchain that enables OpenGL development on Windows.
- **Recursive Backtracking Maze Algorithm** — classical DFS-based perfect maze generation adapted for the pyramid interior.

---

## 👨‍💻 Author

**MD Naimur Rashid**

Department of IoT and Robotics Engineering  
University of Frontier Technology, Gazipur-1750, Bangladesh

[![GitHub](https://img.shields.io/badge/GitHub-naimurrashid-181717?style=for-the-badge&logo=github)](#)

---

## ⚠️ Disclaimer

This project is developed as a **university coursework submission** for Computer Graphics and Animation. It is a learning prototype and is not intended for commercial distribution.

---

*Built with ❤️ for real-time 3D graphics and procedural world generation.*

⭐ **If you found this project helpful, please give it a star!** ⭐
