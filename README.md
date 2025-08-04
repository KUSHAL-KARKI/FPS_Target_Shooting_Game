# FPS Target Game

A simple and engaging first-person shooter target practice game built with OpenGL and C++.

## 🎯 Game Overview

Challenge your aim and reflexes in this fast-paced target shooting game! Choose between two exciting game modes and test your precision against both stationary and moving targets.

## 🎮 Game Modes

### Classic Mode
- **Objective**: Hit 15 targets within the time limit
- **Time Limit**: 30 seconds
- **Special Feature**: 3 targets move around to add extra challenge
- **Win Condition**: Destroy all targets before time runs out

### Time Attack Mode
- **Objective**: Hit as many targets as possible
- **Time Limit**: 15 seconds
- **Target Behavior**: New targets spawn automatically as you hit them
- **Strategy**: Focus on speed and accuracy for maximum score

## 🕹️ Controls

| Action | Control |
|--------|---------|
| **Move Forward** | `W` |
| **Move Backward** | `S` |
| **Move Left** | `A` |
| **Move Right** | `D` |
| **Look Around** | `Mouse Movement` |
| **Shoot** | `Left Mouse Button` |
| **Jump** | `Space` |
| **Toggle Mouse Cursor** | `Tab` |
| **Restart Game** | `R` |
| **Change Game Mode** | `N` |
| **Exit Game** | `Escape` |

## 🚀 Getting Started

### Prerequisites
- Windows OS
- OpenGL 3.3+ support
- GLFW library
- GLM mathematics library

### Installation
1. Clone or download the project files
2. Ensure `glfw3.dll` is in the same directory as the executable
3. Run `cutable.exe` to start the game

### Building from Source
```bash
g++ -g -std=c++17 -I./include src/glad.c src/*.cpp -L./lib -lglfw3dll -lopengl32 -lgdi32 -luser32 -lshell32 -o cutable.exe
```

## 📁 Project Structure

```
computer graphics/
├── include/              # Header files
│   ├── Game.h           # Main game class
│   ├── Target.h         # Target object class
│   ├── glad/            # OpenGL loader
│   ├── GLFW/            # Window management
│   └── KHR/             # Khronos headers
├── src/                 # Source files
│   ├── main.cpp         # Entry point
│   ├── Game.cpp         # Game logic implementation
│   ├── Target.cpp       # Target object implementation
│   └── glad.c           # OpenGL loader implementation
├── shaders/             # GLSL shader files
│   ├── target.vert/frag # Target rendering
│   ├── wall.vert/frag   # Wall rendering
│   ├── ground.vert/frag # Ground rendering
│   └── crosshair.vert/frag # Crosshair rendering
├── lib/                 # Static libraries
├── cutable.exe          # Game executable
├── glfw3.dll           # Required DLL
└── README.md           # This file
```

## 🎯 Gameplay Features

### Target System
- **Ray-casting Hit Detection**: Precise shooting mechanics
- **Moving Targets**: 3 targets in Classic mode move in 3D space
- **Target Spawning**: Directional spawning system for varied gameplay
- **Visual Feedback**: Targets disappear when hit

### Game Environment
- **3D Arena**: Enclosed environment with walls and ground
- **Wall Collision**: Prevents player from leaving the play area
- **Smooth Movement**: Physics-based camera movement with jumping
- **Crosshair**: Center-screen aiming reticle

### Game State Management
- **Real-time Stats**: Score and time displayed in window title
- **Completion Tracking**: Detailed completion time for Classic mode
- **Restart System**: Seamless game restart without relaunching
- **Mode Switching**: Easy switching between game modes

## 🏆 Scoring System

### Classic Mode
- **1 point** per target hit
- **Completion Time** tracked for personal records
- **Remaining Time** bonus displayed

### Time Attack Mode
- **1 point** per target hit
- **Unlimited Targets** - new ones spawn continuously
- **Speed Focus** - targets spawn closer for rapid gameplay

## 🔧 Technical Details

### Graphics
- **OpenGL 3.3+** for modern graphics pipeline
- **Shader-based Rendering** for all objects
- **3D Mathematics** using GLM library
- **Efficient Rendering** with VAO/VBO management

### Game Logic
- **Delta Time** based movement for smooth gameplay
- **Object-Oriented Design** with clean class structure
- **Memory Management** using smart pointers
- **State Machine** for game mode management

### Input Handling
- **GLFW Input** for keyboard and mouse
- **Mouse Capture** for FPS-style look controls
- **Collision Detection** for movement boundaries

## 📊 Game Statistics

When you complete Classic mode, you'll see:
- **Total Score**: Targets hit out of total targets
- **Completion Time**: How long it took to finish
- **Time Remaining**: Bonus time left over

## 🎮 Tips for Better Gameplay

1. **Lead Moving Targets**: Predict where moving targets will be
2. **Use Directional Audio Cues**: Listen for target positioning
3. **Master the Controls**: Smooth movement helps with accuracy
4. **Time Management**: Balance speed with precision in Time Attack
5. **Practice Restart**: Use `R` to quickly retry challenging runs

## 🛠️ Development

### Built With
- **C++17** - Core programming language
- **OpenGL** - Graphics rendering
- **GLFW** - Window and input management
- **GLM** - Mathematics library
- **GLAD** - OpenGL function loader

### Key Features Implemented
- Ray-casting for precise hit detection
- 3D target movement with boundary collision
- Shader-based rendering pipeline
- Real-time game state management
- Seamless restart and mode switching

## 📝 Version History

- **v1.0** - Initial release with basic shooting mechanics
- **v1.1** - Added two game modes (Classic and Time Attack)
- **v1.2** - Implemented restart system and mode switching
- **v1.3** - Added moving targets and completion time tracking
- **v1.4** - Final polish and cleanup

## 🤝 Contributing

This is a personal project, but feel free to fork and modify for your own use!

## 📄 License

This project is open source and available under standard terms.

---

**Enjoy the game and happy shooting!** 🎯

*Test your aim, beat your times, and master both game modes!*
