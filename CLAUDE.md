# RocketLander - Modern C++23 Space Business Simulation

## Project Overview

A modern C++23 rocket landing game combining realistic physics simulation with space business economics. Players must master precise landing skills while managing a rocket company through contracts, research, and financial decisions.

## Core Technology Stack

### Graphics & Rendering
- **Vulkan** with **vk-bootstrap** for modern GPU-accelerated rendering
- **Dear ImGui** for UI (contracts, upgrades, economics dashboard)
- **stb_image** for texture loading
- **GLM** for mathematics (vectors, matrices, quaternions)

### Physics
- **Box2D** or **Bullet Physics** for realistic rocket dynamics
- Custom atmospheric drag and gravity models
- Thrust vectoring and fuel consumption simulation

### Modern C++23 Features
- **Modules** for clean code organization
- **Coroutines** for async contract loading and background simulations
- **Ranges** for efficient data processing
- **std::expected** for error handling
- **std::format** for string formatting

### Build System
- **CMake 3.28+** with C++23 support
- **vcpkg** or **Conan 2.0** for dependency management

## Game Architecture

### Core Systems (ECS Pattern)
```cpp
// Modern C++23 with modules
import rocket_engine;
import physics_system;
import economics_system;
import contract_system;
```

**Entity Components:**
- `Transform` - Position, rotation, velocity
- `RocketComponent` - Fuel, thrust, mass, engines
- `PhysicsBody` - Collision, aerodynamics
- `EconomicData` - Company finances, reputation
- `Contract` - Mission objectives, payments, deadlines

### Game Systems
1. **Physics System** - Realistic rocket mechanics
2. **Economics System** - Financial management
3. **Contract System** - Mission generation and tracking
4. **Research System** - Technology upgrades
5. **Rendering System** - Slightly retro visual style
6. **Input System** - Precise landing controls

## Gameplay Mechanics

### Landing Physics
- **Atmospheric drag** varying by planet/moon
- **Thrust vectoring** for precise control
- **Fuel consumption** based on throttle and burn time  
- **Gravity wells** unique to each celestial body
- **Terrain collision** with damage system

### Planets & Environments
1. **Earth** - Dense atmosphere, high gravity
2. **Moon** - No atmosphere, low gravity  
3. **Mars** - Thin atmosphere, moderate gravity
4. **Europa** - Icy surface, low gravity
5. **Titan** - Thick atmosphere, low gravity

### Economics & Contracts

**Contract Types:**
- **Satellite Deployment** - Precision orbit insertion
- **Cargo Delivery** - Mass-sensitive payloads  
- **Crew Transport** - Safety-critical missions
- **Research Missions** - Science equipment delivery
- **Emergency Rescue** - Time-critical, high-reward

**Economic Factors:**
- **Fuel Costs** - Variable market prices
- **Insurance** - Based on success rate
- **Reputation** - Affects contract availability
- **Research Funding** - Unlock better technology

## Physics Implementation

### Realistic Rocket Dynamics
```cpp
struct RocketPhysics {
    glm::vec2 position, velocity, acceleration;
    float mass, fuel_mass, thrust_force;
    float drag_coefficient, gravity_scale;
    std::array<Engine, 4> engines; // Main + RCS thrusters
};
```

**Key Physics Features:**
- **Variable mass** as fuel burns
- **Thrust vectoring** with gimbal limits  
- **Atmospheric drag** F = ½ρv²CdA
- **Gravitational forces** with realistic falloff
- **Angular momentum** for realistic rotation
- **Fuel slosh dynamics** affecting center of mass

### Multi-body Dynamics
- **Planetary systems** with accurate orbital mechanics
- **Tidal forces** near large bodies
- **N-body gravitational simulation** for complex trajectories

## Economics & Business Management

### Financial System
```cpp
struct CompanyFinances {
    std::int64_t cash_balance;
    std::int32_t reputation_score;
    float insurance_rate;
    std::vector<Contract> active_contracts;
    std::chrono::steady_clock::time_point founded_date;
};
```

### Dynamic Pricing Model
- **Fuel costs** fluctuate based on market conditions
- **Contract payments** scale with difficulty and reputation
- **Insurance premiums** based on historical success rate
- **Research costs** increase exponentially with technology level

### Progression System
**Research Trees:**
- **Engine Technology** - More efficient, powerful engines
- **Fuel Systems** - Better fuel efficiency, lighter tanks
- **Avionics** - Improved autopilot, navigation systems
- **Materials** - Lighter, stronger rocket components
- **Life Support** - Crew mission capabilities

### Risk Management
- **Mission success rate** affects reputation and insurance
- **Equipment failure** chance based on usage and maintenance
- **Weather delays** on atmospheric planets
- **Market fluctuations** affecting profitability

## Visual Style & Art Direction

### Retro-Modern Aesthetic
- **Clean, geometric rocket designs** with subtle industrial details
- **Minimalist UI** with modern flat design and retro color palette
- **Procedural planet surfaces** with stylized but realistic textures  
- **Particle effects** for engine plumes and atmospheric entry
- **80s-inspired color scheme** - Cyan, magenta, amber accents on dark backgrounds

### Rendering Features
- **HDR rendering pipeline** with tone mapping
- **Real-time lighting** with shadow mapping
- **Atmospheric scattering** for realistic planet atmospheres
- **Trail rendering** for rocket exhaust and debris
- **Procedural starfields** with parallax scrolling

### UI Design Philosophy
- **Mission Control aesthetic** - Clean, functional displays
- **Data-driven interfaces** showing real telemetry
- **Contextual overlays** for physics debugging
- **Retro terminal styling** for system messages

## Project Structure

```
RocketLander/
├── CMakeLists.txt
├── vcpkg.json                 # Dependencies
├── src/
│   ├── main.cpp
│   ├── core/
│   │   ├── engine.cppm        # Main engine module  
│   │   ├── ecs.cppm           # Entity-Component System
│   │   └── math.cppm          # Math utilities
│   ├── physics/
│   │   ├── physics_system.cppm
│   │   ├── rocket_physics.cppm
│   │   └── orbital_mechanics.cppm
│   ├── economics/
│   │   ├── company.cppm
│   │   ├── contracts.cppm
│   │   └── market.cppm
│   ├── rendering/
│   │   ├── vulkan_renderer.cppm
│   │   ├── mesh.cppm
│   │   └── shader_manager.cppm
│   └── game/
│       ├── game_state.cppm
│       ├── missions.cppm
│       └── ui_system.cppm
├── assets/
│   ├── shaders/
│   ├── textures/
│   ├── models/
│   └── ui/
├── tests/
│   ├── physics_tests.cpp
│   ├── economics_tests.cpp
│   └── integration_tests.cpp
└── docs/
    ├── design_document.md
    ├── physics_reference.md
    └── api_reference.md
```

## Development Phases

### Phase 1: Core Foundation ✅ COMPLETED
- ✅ Basic Vulkan rendering setup (framework implemented)
- ✅ Physics integration with Box2D (realistic rocket dynamics)
- ✅ Simple rocket with basic controls (WASD + Space controls)
- ✅ Landing on single planet (multi-planet support included)
- ✅ Entity-Component-System architecture
- ✅ Game state management and input handling
- ✅ Unit tests and integration tests

**What Works Now:**
- Game engine with proper main loop
- Realistic rocket physics with fuel consumption
- Multi-planet environments (Earth, Moon, Mars, Europa, Titan)
- Keyboard controls for thrust and maneuvering
- Component-based architecture ready for expansion

**Current Status:** Foundational systems complete, ready for Phase 2 development.

### Phase 2: Game Systems ✅ COMPLETED
- ✅ **Economics system** - Company finances, market conditions, fuel costs
- ✅ **Contract system** - Mission generation, objectives, success/failure conditions
- ✅ **Landing targets** - Multiple precision targets with collision detection
- ✅ **Mission evaluation** - Precision, fuel efficiency, time bonuses
- ✅ **Research framework** - Technology upgrades affecting rocket performance
- ✅ **Multiple planets** - Earth, Moon, Mars, Europa, Titan support

### Phase 3: Visual System ✅ COMPLETED (BASIC)
- ✅ **2D Software Renderer** - Pixel-perfect rendering with OpenGL presentation
- ✅ **Rocket visualization** - Body, nose, fins with realistic colors
- ✅ **Landing pad rendering** - Pulsing targets with precision indicators
- ✅ **Camera system** - 2D camera with zoom and smooth following
- ✅ **Multi-layer rendering** - Background, world objects, UI, debug layers
- ✅ **Sky gradient background** - Atmospheric rendering with horizon line
- ✅ **Grid system** - Spatial reference lines for navigation
- 🔄 **ImGui UI system** - Contract management interface (next priority)

**What Works Now:**
- Realistic contract generation (Satellite, Cargo, Crew, Research missions)
- Company reputation and financial tracking
- Landing precision evaluation system
- Market-driven fuel pricing and contract payments
- Technology research progression system

**What Works Now:**
- Complete visual rendering with rocket and landing pad display
- Real-time camera system following rocket movement
- Multi-layer rendering pipeline integrated with physics
- Sky gradient, horizon, and grid reference system
- All business simulation systems fully integrated

**Next Priority:** ImGui UI system for contract management and company dashboard

### Phase 4: Enhanced Visuals & UI (4-6 weeks) 🎯 CURRENT
- 🔄 **ImGui UI system** - Contract management, company dashboard, telemetry
- 🔄 **Planet switching UI** - Select different environments
- 🔄 **Particle effects** - Engine flames, landing dust, explosion effects
- 🔄 **Enhanced visuals** - Better textures, lighting effects, visual polish
- 🔄 **Audio integration** - Engine sounds, UI feedback, ambient audio
- ⭐ **Game balance** - Fine-tune economics, physics, and mission difficulty

**Goal:** Complete playable game with full UI and enhanced visual polish!

### Phase 5: Advanced Features (6-8 weeks)
- Multi-stage rockets with staging mechanics
- Orbital mechanics simulation with transfer orbits
- Advanced weather systems affecting missions
- Mission replay and trajectory analysis
- Multiplayer contracts and leaderboards (optional)

## Build Instructions

### Prerequisites
- **CMake 3.28+** with C++23 support
- **vcpkg** package manager
- **Modern C++ compiler** (GCC 13+, Clang 16+, or MSVC 19.35+)
- **Vulkan SDK** installed
- **GLFW development libraries**

### Dependencies (via vcpkg)
```bash
# Install vcpkg dependencies
vcpkg install vulkan glfw3 glm box2d imgui stb fmt gtest
```

### Building
```bash
# Clone and prepare
git clone <repository>
cd rocketlander

# Create build directory
mkdir build && cd build

# Configure with vcpkg
cmake .. -DCMAKE_TOOLCHAIN_FILE=[vcpkg-root]/scripts/buildsystems/vcpkg.cmake

# Build
cmake --build . --config Release

# Run tests
ctest

# Run the game
./RocketLander
```

### Controls
- **W/↑ or Space**: Main engine thrust
- **A/← D/→**: Rotate rocket
- **I J K L**: RCS thrusters (North/West/South/East)
- **ESC**: Quit game

### Current Features (Phase 3 Complete - Basic Visuals)
- **Complete space business simulation** with economics, contracts, and research
- **5 contract types** with realistic payment structures and objectives
- **3 landing targets** with precision-based mission evaluation
- **Multi-planet environments** (Earth, Moon, Mars, Europa, Titan)
- **Technology research system** affecting rocket performance
- **Market-driven economy** with dynamic fuel pricing
- **Company reputation system** affecting available contracts
- **2D Visual System** with software renderer and OpenGL presentation
- **Rocket and landing pad rendering** with proper camera system
- **Sky gradient background** with grid and horizon reference lines
- Realistic Falcon 9-inspired rocket physics with fuel consumption
- Real-time physics simulation at 60Hz

### Build Status
✅ **PHASE 3 COMPLETE - BASIC VISUAL SYSTEM WORKING**
- Complete visual rendering pipeline with OpenGL texture presentation
- 2D software renderer displaying rocket, landing pads, and environment
- Camera system with 2x zoom following rocket movement
- Multi-layer rendering (background, world objects, UI, debug)
- All systems integrated and running at ~27 FPS with visuals
- Fixed OpenGL compatibility issues with texture-based presentation

### Actual Build Commands (Tested)
```bash
# System requirements: Ubuntu with cmake, g++, vulkan-dev, glfw3-dev, glm-dev
mkdir build && cd build
cmake ..
make -j$(nproc)
./RocketLander  # Successfully runs!
```

## Development Notes

This design leverages modern C++23 features for clean, performant code while providing engaging gameplay that balances skill-based physics with strategic business management. The modular architecture allows for iterative development and easy expansion of features.

### Key Design Principles
- **Realistic physics** as the core challenge
- **Economic depth** without overwhelming complexity
- **Progressive difficulty** through contracts and research
- **Modern C++** best practices throughout
- **Modular architecture** for maintainability