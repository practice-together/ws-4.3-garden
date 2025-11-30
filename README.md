# Zen Garden - ESP32-S3 Fractal Tree Animation

A minimalist Japanese Zen garden featuring a generative fractal tree with cherry blossoms, running on the Waveshare ESP32-S3-Touch-LCD-4.3B.

![Hardware](https://www.waveshare.com/media/catalog/product/cache/1/thumbnail/465x320/17f82f742ffe127f42dca9de82fb58b1/e/s/esp32-s3-touch-lcd-4.3b-1.jpg)

## Features

### Visual Elements
- **Fractal Binary Tree** - Real-time growing tree using recursive algorithms
- **Cherry Blossoms** - 5-petal flowers with gold centers appear at branch tips
- **Japanese Scenery** - Layered mountains, rising sun with glow, gradient sky
- **Ambient Wind** - Continuous gentle swaying of all branches
- **Falling Petals** - Physics-based petal animation with drift and rotation

### Interactive Touch
- **Tap** - Release falling petals from nearby blossoms
- **Swipe** - Prune branches (slice through to remove)

## Hardware Requirements

### Required Hardware
- **Board**: [Waveshare ESP32-S3-Touch-LCD-4.3B](https://www.waveshare.com/esp32-s3-touch-lcd-4.3b.htm)
  - ESP32-S3 with 8MB PSRAM
  - 4.3" IPS LCD (800×480 resolution)
  - GT911 capacitive touch controller
  - RGB565 color format

### Specifications
| Feature | Value |
|---------|-------|
| Display | 800 × 480 pixels |
| Color Depth | 16-bit RGB565 |
| Frame Rate | ~30 FPS |
| Touch | Capacitive (GT911) |
| Memory | Uses PSRAM for framebuffers |

## Software Requirements

### Arduino IDE Setup
1. **ESP32 Board Package** (v3.x recommended)
   - Add URL: `https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json`
   - Install "esp32" by Espressif Systems

2. **Required Libraries**
   - `ESP32_Display_Panel` - Display driver
   - `LVGL` - Graphics library (v8.x)

### Board Settings
| Setting | Value |
|---------|-------|
| Board | ESP32S3 Dev Module |
| PSRAM | OPI PSRAM |
| Flash Size | 16MB |
| Partition Scheme | 16M Flash (3MB APP) |
| USB CDC On Boot | Enabled |

## Installation

1. Clone or download this repository
2. Open `ws-4.3-garden.ino` in Arduino IDE
3. Install required libraries via Library Manager
4. Select the correct board settings (see above)
5. Upload to your ESP32-S3

## Project Files

```
ws-4.3-garden/
├── ws-4.3-garden.ino          # Main sketch - initialization
├── garden.h                    # Garden class - all animation logic
├── lvgl_v8_port.h             # LVGL display/touch port header
├── lvgl_v8_port.cpp           # LVGL display/touch port implementation
├── esp_panel_board_custom_conf.h  # Display panel configuration
└── README.md                   # This file
```

## How It Works

### Tree Growth Algorithm
The tree uses a **recursive fractal binary tree** algorithm:

1. Start with a single trunk pointing upward
2. Each branch grows over time (0% → 100%)
3. When a branch completes, two child branches spawn
4. Children branch at angles ±25° from parent
5. Each level has ~72% the length of its parent
6. Growth stops at depth 8 (configurable)

```
Depth 0:  |         (trunk)
Depth 1:  /\        (2 branches)
Depth 2: /\/\       (4 branches)
  ...continues recursively...
```

### Branch Drawing
Uses **Bresenham's line algorithm** with variable thickness:
- Trunk: 7 pixels wide
- Branches thin as depth increases
- Minimum width: 1 pixel

### Cherry Blossoms
Drawn at terminal branch endpoints:
- 5 filled circles arranged in a flower pattern
- Each petal offset by 72° (360°/5)
- Gold center dot
- Alternating pink and white colors

### Wind Effect
Continuous **sine wave oscillation**:
```
angle = base_angle + sin(phase) × amplitude × depth_factor
```
- Deeper branches sway more than the trunk
- Creates natural, organic movement

### Falling Petals Physics
When tapped, petals fall with:
- **Gravity**: Constant downward acceleration
- **Drift**: Horizontal sine wave motion
- **Rotation**: Spinning as they fall
- **Landing**: Stop at ground level (y=430)

### Touch Detection
- **Tap**: Distance < 25px, duration < 350ms
- **Swipe**: Distance > 60px, uses line-segment intersection

## Configuration

Key parameters in `GardenConfig` namespace (`garden.h`):

### Tree Parameters
```cpp
TRUNK_LENGTH = 90.0f      // Initial trunk length (pixels)
LENGTH_RATIO = 0.72f      // Child/parent length ratio
BRANCH_ANGLE = 0.45f      // ~25° base branching angle
MAX_DEPTH = 8             // Maximum recursion depth
GROWTH_SPEED = 0.025f     // Growth per frame (0-1)
MAX_BRANCHES = 600        // Branch pool size
```

### Visual Parameters
```cpp
TRUNK_WIDTH = 7           // Trunk thickness (pixels)
MIN_BRANCH_WIDTH = 1      // Minimum branch thickness
BLOSSOM_PETALS = 5        // Petals per flower
BLOSSOM_RADIUS = 5        // Petal size (pixels)
```

### Wind Parameters
```cpp
AMBIENT_WIND_SPEED = 0.05f      // Oscillation speed
AMBIENT_WIND_STRENGTH = 0.15f   // Maximum sway amount
```

### Petal Physics
```cpp
MAX_FALLING_PETALS = 10   // Concurrent falling petals
PETAL_GRAVITY = 0.03f     // Downward acceleration
PETAL_DRIFT = 0.5f        // Horizontal drift amplitude
PETAL_FALL_SPEED = 1.0f   // Initial fall velocity
PETAL_ROT_SPEED = 0.1f    // Rotation speed
```

## Color Palette

### Tree
| Element | Color | Hex |
|---------|-------|-----|
| Branches | Dark Brown | `#2C1810` |
| Petals (Pink) | Light Pink | `#FFB7C5` |
| Petals (White) | Lavender Blush | `#FFF0F5` |
| Blossom Center | Gold | `#FFD700` |

### Background
| Element | Color | Hex |
|---------|-------|-----|
| Sky Top | Sky Blue | `#87CEEB` |
| Sky Bottom | Light Pink | `#FFB6C1` |
| Sun | Peach Puff | `#FFDAB9` |
| Sun Glow | Moccasin | `#FFE4B5` |

### Mountains
| Layer | Color | Hex |
|-------|-------|-----|
| Far (back) | Light Purple | `#B8A9C9` |
| Middle | Medium Purple | `#8B7BA8` |
| Near (front) | Dark Purple | `#5D4E75` |

### Ground
| Element | Color | Hex |
|---------|-------|-----|
| Earth | Dark Brown | `#4A3728` |
| Grass | Dark Olive | `#3D5229` |

## Architecture

### Memory Layout
```
PSRAM Usage:
├── Canvas Buffer     ~768 KB  (800×480×2 bytes)
├── Background Buffer ~768 KB  (pre-rendered scenery)
└── Branch Array      ~14 KB   (600 branches × 24 bytes)

Total PSRAM: ~1.5 MB
```

### Rendering Pipeline
1. **Background**: Copy pre-rendered scenery (memcpy)
2. **Tree**: Recursive branch drawing (Bresenham)
3. **Blossoms**: Draw flowers at terminal branches
4. **Petals**: Draw falling petal sprites
5. **Invalidate**: Signal LVGL to refresh display

### Update Loop (30 FPS)
```
┌─────────────────────────────────────────────┐
│  applyWind()         - Update branch angles │
│  updateGrowth()      - Grow active branches │
│  updateFallingPetals() - Physics simulation │
│  render()            - Draw everything      │
└─────────────────────────────────────────────┘
```

## Troubleshooting

### Display Issues
- **Black screen**: Check PSRAM settings (OPI PSRAM)
- **Garbled display**: Verify ESP32_Display_Panel library version
- **Slow refresh**: Ensure PSRAM is enabled

### Touch Not Working
- Touch requires LVGL event handlers
- Check GT911 I2C connection
- Verify `LV_OBJ_FLAG_CLICKABLE` is set on canvas

### Memory Errors
- Requires 8MB PSRAM
- Uses ~1.5MB for framebuffers
- Reduce `MAX_BRANCHES` if needed

## Technical Overlays (for video)

When showcasing this project:
- `Fractal Binary Tree - Recursive Algorithm`
- `Bresenham Line Algorithm for Branches`
- `5 Filled Circles + Gold Center` (blossoms)
- `Wind: sin(phase) × amplitude × depth_factor`
- `Physics: gravity + horizontal drift + rotation`
- `Touch: Line Intersection Detection` (pruning)

## License

MIT License - Feel free to use and modify for your projects.

## Credits

Built with:
- [LVGL](https://lvgl.io/) - Graphics library
- [ESP32_Display_Panel](https://github.com/esp-arduino-libs/ESP32_Display_Panel) - Display driver
- [Waveshare](https://www.waveshare.com/) - Hardware
