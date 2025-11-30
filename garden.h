/**
 * @file garden.h
 * @brief Generative Fractal Tree for ESP32-S3 with LVGL v8
 *
 * Features:
 * - Recursive fractal tree that grows in real-time
 * - Cherry blossom flowers at branch tips
 * - Japanese scenery background (mountains, sun, sky gradient)
 * - Ambient wind sway (continuous gentle oscillation)
 * - Touch interactions: tap for falling petals, swipe to prune, drag for wind
 * - Minimalist Japanese Zen aesthetic
 */

#ifndef GARDEN_H
#define GARDEN_H

#include <Arduino.h>
#include <lvgl.h>
#include <esp_heap_caps.h>
#include <math.h>

// ============================================================================
// Configuration Constants
// ============================================================================
namespace GardenConfig {
    // Screen dimensions
    static constexpr int SCREEN_WIDTH = 800;
    static constexpr int SCREEN_HEIGHT = 480;

    // Colors - Tree
    static constexpr uint32_t COLOR_BRANCH = 0x2C1810;          // Dark brown
    static constexpr uint32_t COLOR_BLOSSOM_PINK = 0xFFB7C5;
    static constexpr uint32_t COLOR_BLOSSOM_WHITE = 0xFFF0F5;
    static constexpr uint32_t COLOR_BLOSSOM_CENTER = 0xFFD700;  // Gold

    // Colors - Sky (sunrise/sunset)
    static constexpr uint32_t COLOR_SKY_TOP = 0x87CEEB;         // Light sky blue
    static constexpr uint32_t COLOR_SKY_BOTTOM = 0xFFB6C1;      // Light pink

    // Colors - Sun
    static constexpr uint32_t COLOR_SUN = 0xFFDAB9;             // Peach puff
    static constexpr uint32_t COLOR_SUN_GLOW = 0xFFE4B5;        // Moccasin

    // Colors - Mountains (back to front)
    static constexpr uint32_t COLOR_MOUNTAIN_FAR = 0xB8A9C9;    // Light purple
    static constexpr uint32_t COLOR_MOUNTAIN_MID = 0x8B7BA8;    // Medium purple
    static constexpr uint32_t COLOR_MOUNTAIN_NEAR = 0x5D4E75;   // Dark purple

    // Colors - Ground
    static constexpr uint32_t COLOR_GROUND = 0x4A3728;          // Dark earth
    static constexpr uint32_t COLOR_GRASS = 0x3D5229;           // Dark olive green

    // Tree parameters
    static constexpr float TRUNK_LENGTH = 90.0f;
    static constexpr float LENGTH_RATIO = 0.72f;
    static constexpr float BRANCH_ANGLE = 0.45f;      // ~25 degrees base
    static constexpr float ANGLE_VARIANCE = 0.10f;    // +/-10% random
    static constexpr float LENGTH_VARIANCE = 0.15f;   // +/-15% random
    static constexpr int MAX_DEPTH = 8;
    static constexpr float GROWTH_SPEED = 0.025f;     // Per frame

    // Rendering
    static constexpr int TRUNK_WIDTH = 7;
    static constexpr int MIN_BRANCH_WIDTH = 1;

    // Cherry blossoms
    static constexpr int BLOSSOM_PETALS = 5;
    static constexpr int BLOSSOM_RADIUS = 5;

    // Wind
    static constexpr float WIND_FACTOR = 0.002f;
    static constexpr float WIND_DECAY = 0.92f;

    // Touch
    static constexpr int TAP_THRESHOLD = 25;
    static constexpr unsigned long TAP_DURATION_MS = 350;
    static constexpr int SWIPE_MIN_DIST = 60;

    // Animation
    static constexpr int UPDATE_INTERVAL_MS = 33;  // ~30 FPS

    // Memory
    static constexpr int MAX_BRANCHES = 600;

    // Ambient Wind
    static constexpr float AMBIENT_WIND_SPEED = 0.05f;     // Oscillation speed
    static constexpr float AMBIENT_WIND_STRENGTH = 0.15f;  // Max sway amount

    // Falling Petals
    static constexpr int MAX_FALLING_PETALS = 10;
    static constexpr float PETAL_GRAVITY = 0.03f;
    static constexpr float PETAL_DRIFT = 0.5f;
    static constexpr float PETAL_FALL_SPEED = 1.0f;
    static constexpr float PETAL_ROT_SPEED = 0.1f;
}

// ============================================================================
// Branch Structure
// ============================================================================
struct Branch {
    float start_x, start_y;
    float angle;
    float base_angle;          // Original angle (for wind reset)
    float length;
    int depth;
    bool is_growing;
    bool is_pruned;
    bool has_children;
    float growth_progress;     // 0.0 to 1.0
    int left_child_idx;        // Index in pool, -1 if none
    int right_child_idx;
    int parent_idx;

    // Calculated end point
    float end_x() const {
        return start_x + cos(angle) * length * growth_progress;
    }
    float end_y() const {
        return start_y - sin(angle) * length * growth_progress;  // Y inverted
    }
};

// ============================================================================
// Falling Petal Structure
// ============================================================================
struct FallingPetal {
    float x, y;           // Current position
    float vx, vy;         // Velocity (vy positive = falling)
    float rotation;       // Current rotation angle
    float rot_speed;      // Rotation speed
    float drift_phase;    // Phase for drift oscillation
    bool active;          // Is this petal falling?
    bool is_pink;         // Color (pink or white)
};

// ============================================================================
// Garden Class
// ============================================================================
class Garden {
private:
    lv_obj_t* canvas;
    lv_color_t* canvas_buffer;
    lv_color_t* background_buffer;  // Pre-rendered Japanese scenery

    // Branch pool
    Branch branches[GardenConfig::MAX_BRANCHES];
    int branch_count;
    int trunk_idx;

    // Wind state
    float wind_offset;
    float target_wind;
    float ambient_wind_phase;  // For continuous gentle sway

    // Falling petals
    FallingPetal petals[GardenConfig::MAX_FALLING_PETALS];

    // Touch state
    bool touch_active;
    int touch_start_x, touch_start_y;
    int touch_current_x, touch_current_y;
    unsigned long touch_start_time;

    // Animation timer
    lv_timer_t* animation_timer;

    // Pre-computed colors
    lv_color_t color_branch;
    lv_color_t color_blossom_pink;
    lv_color_t color_blossom_white;
    lv_color_t color_blossom_center;

    // ========================================================================
    // Initialization
    // ========================================================================

    int allocateBranch() {
        if (branch_count >= GardenConfig::MAX_BRANCHES) {
            return -1;
        }
        int idx = branch_count++;
        branches[idx] = Branch();
        branches[idx].left_child_idx = -1;
        branches[idx].right_child_idx = -1;
        branches[idx].parent_idx = -1;
        branches[idx].is_pruned = false;
        branches[idx].has_children = false;
        branches[idx].growth_progress = 0.0f;
        branches[idx].is_growing = false;
        return idx;
    }

    float randomVariance(float base, float variance) {
        float v = (random(2000) - 1000) / 1000.0f;  // -1 to 1
        return base * (1.0f + v * variance);
    }

    void initTree() {
        branch_count = 0;

        // Create trunk
        trunk_idx = allocateBranch();
        if (trunk_idx < 0) return;

        Branch& trunk = branches[trunk_idx];
        trunk.start_x = GardenConfig::SCREEN_WIDTH / 2.0f;
        trunk.start_y = GardenConfig::SCREEN_HEIGHT - 20;
        trunk.angle = M_PI / 2;  // Straight up
        trunk.base_angle = trunk.angle;
        trunk.length = GardenConfig::TRUNK_LENGTH;
        trunk.depth = 0;
        trunk.is_growing = true;
        trunk.growth_progress = 0.0f;
    }

    void createChildren(int parent_idx) {
        if (parent_idx < 0) return;
        Branch& parent = branches[parent_idx];

        if (parent.depth >= GardenConfig::MAX_DEPTH - 1) return;
        if (parent.is_pruned) return;
        if (parent.has_children) return;

        // Random angle variance
        float angle_var = randomVariance(GardenConfig::BRANCH_ANGLE, GardenConfig::ANGLE_VARIANCE);
        float length_left = randomVariance(parent.length * GardenConfig::LENGTH_RATIO, GardenConfig::LENGTH_VARIANCE);
        float length_right = randomVariance(parent.length * GardenConfig::LENGTH_RATIO, GardenConfig::LENGTH_VARIANCE);

        // Left child
        int left_idx = allocateBranch();
        if (left_idx >= 0) {
            Branch& left = branches[left_idx];
            left.start_x = parent.end_x();
            left.start_y = parent.end_y();
            left.angle = parent.angle + angle_var;
            left.base_angle = left.angle;
            left.length = length_left;
            left.depth = parent.depth + 1;
            left.is_growing = true;
            left.parent_idx = parent_idx;
            parent.left_child_idx = left_idx;
        }

        // Right child
        int right_idx = allocateBranch();
        if (right_idx >= 0) {
            Branch& right = branches[right_idx];
            right.start_x = parent.end_x();
            right.start_y = parent.end_y();
            right.angle = parent.angle - angle_var;
            right.base_angle = right.angle;
            right.length = length_right;
            right.depth = parent.depth + 1;
            right.is_growing = true;
            right.parent_idx = parent_idx;
            parent.right_child_idx = right_idx;
        }

        parent.has_children = true;
    }

    // ========================================================================
    // Background Scenery Drawing
    // ========================================================================

    void drawSkyGradient(lv_color_t* buffer) {
        // Extract color components
        int r1 = (GardenConfig::COLOR_SKY_TOP >> 16) & 0xFF;
        int g1 = (GardenConfig::COLOR_SKY_TOP >> 8) & 0xFF;
        int b1 = GardenConfig::COLOR_SKY_TOP & 0xFF;
        int r2 = (GardenConfig::COLOR_SKY_BOTTOM >> 16) & 0xFF;
        int g2 = (GardenConfig::COLOR_SKY_BOTTOM >> 8) & 0xFF;
        int b2 = GardenConfig::COLOR_SKY_BOTTOM & 0xFF;

        // Draw gradient for entire screen
        for (int y = 0; y < GardenConfig::SCREEN_HEIGHT; y++) {
            float t = (float)y / GardenConfig::SCREEN_HEIGHT;
            uint8_t r = r1 + (int)((r2 - r1) * t);
            uint8_t g = g1 + (int)((g2 - g1) * t);
            uint8_t b = b1 + (int)((b2 - b1) * t);
            lv_color_t color = lv_color_make(r, g, b);

            for (int x = 0; x < GardenConfig::SCREEN_WIDTH; x++) {
                buffer[y * GardenConfig::SCREEN_WIDTH + x] = color;
            }
        }
    }

    void drawSun(lv_color_t* buffer) {
        // Draw sun near horizon
        int sun_x = 600;
        int sun_y = 180;
        int sun_radius = 50;

        lv_color_t sun_color = lv_color_hex(GardenConfig::COLOR_SUN);
        lv_color_t glow_color = lv_color_hex(GardenConfig::COLOR_SUN_GLOW);

        // Draw glow (larger, softer)
        for (int dy = -sun_radius - 20; dy <= sun_radius + 20; dy++) {
            for (int dx = -sun_radius - 20; dx <= sun_radius + 20; dx++) {
                int dist_sq = dx * dx + dy * dy;
                int glow_r = sun_radius + 20;
                if (dist_sq <= glow_r * glow_r) {
                    int px = sun_x + dx;
                    int py = sun_y + dy;
                    if (px >= 0 && px < GardenConfig::SCREEN_WIDTH &&
                        py >= 0 && py < GardenConfig::SCREEN_HEIGHT) {
                        if (dist_sq <= sun_radius * sun_radius) {
                            buffer[py * GardenConfig::SCREEN_WIDTH + px] = sun_color;
                        } else {
                            // Blend glow with existing color
                            buffer[py * GardenConfig::SCREEN_WIDTH + px] = glow_color;
                        }
                    }
                }
            }
        }
    }

    void drawMountainLayer(lv_color_t* buffer, const int* peaks, int num_peaks,
                           int base_y, lv_color_t color) {
        // Draw mountain silhouette from peaks
        for (int x = 0; x < GardenConfig::SCREEN_WIDTH; x++) {
            // Find y height at this x by interpolating between peaks
            int peak_y = base_y;

            for (int i = 0; i < num_peaks - 1; i++) {
                int x1 = peaks[i * 2];
                int y1 = peaks[i * 2 + 1];
                int x2 = peaks[(i + 1) * 2];
                int y2 = peaks[(i + 1) * 2 + 1];

                if (x >= x1 && x <= x2) {
                    float t = (float)(x - x1) / (x2 - x1);
                    peak_y = y1 + (int)((y2 - y1) * t);
                    break;
                }
            }

            // Fill from peak down to base
            for (int y = peak_y; y < base_y; y++) {
                if (y >= 0 && y < GardenConfig::SCREEN_HEIGHT) {
                    buffer[y * GardenConfig::SCREEN_WIDTH + x] = color;
                }
            }
        }
    }

    void drawMountains(lv_color_t* buffer) {
        // Far mountains (light purple, subtle)
        int far_peaks[] = {
            0, 220,  80, 180,  150, 200,  250, 160,  350, 190,
            450, 170,  550, 195,  650, 175,  750, 205,  800, 220
        };
        drawMountainLayer(buffer, far_peaks, 10, 280,
            lv_color_hex(GardenConfig::COLOR_MOUNTAIN_FAR));

        // Mid mountains (Mt Fuji style in center)
        int mid_peaks[] = {
            0, 300,  100, 260,  200, 290,  300, 240,
            400, 140,  500, 240,  // Mt Fuji peak
            600, 280,  700, 250,  800, 300
        };
        drawMountainLayer(buffer, mid_peaks, 9, 350,
            lv_color_hex(GardenConfig::COLOR_MOUNTAIN_MID));

        // Near mountains/hills (darkest)
        int near_peaks[] = {
            0, 380,  100, 340,  200, 370,  300, 350,
            400, 360,  500, 340,  600, 365,  700, 345,  800, 380
        };
        drawMountainLayer(buffer, near_peaks, 9, 430,
            lv_color_hex(GardenConfig::COLOR_MOUNTAIN_NEAR));
    }

    void drawGround(lv_color_t* buffer) {
        lv_color_t ground_color = lv_color_hex(GardenConfig::COLOR_GROUND);
        lv_color_t grass_color = lv_color_hex(GardenConfig::COLOR_GRASS);

        // Ground starts at y=430
        for (int y = 430; y < GardenConfig::SCREEN_HEIGHT; y++) {
            for (int x = 0; x < GardenConfig::SCREEN_WIDTH; x++) {
                // Add some grass texture variation
                if (y < 440 && (x + y) % 5 == 0) {
                    buffer[y * GardenConfig::SCREEN_WIDTH + x] = grass_color;
                } else {
                    buffer[y * GardenConfig::SCREEN_WIDTH + x] = ground_color;
                }
            }
        }
    }

    void renderSceneryBackground() {
        // Render all static scenery layers to background buffer
        drawSkyGradient(background_buffer);
        drawSun(background_buffer);
        drawMountains(background_buffer);
        drawGround(background_buffer);
    }

    // ========================================================================
    // Drawing Functions
    // ========================================================================

    void clearCanvas() {
        // Fast copy pre-rendered background
        memcpy(canvas_buffer, background_buffer,
            GardenConfig::SCREEN_WIDTH * GardenConfig::SCREEN_HEIGHT * sizeof(lv_color_t));
    }

    void drawLine(int x0, int y0, int x1, int y1, int thickness, lv_color_t color) {
        // Bresenham's line algorithm with thickness
        int dx = abs(x1 - x0);
        int dy = abs(y1 - y0);
        int sx = x0 < x1 ? 1 : -1;
        int sy = y0 < y1 ? 1 : -1;
        int err = dx - dy;

        while (true) {
            // Draw thick point
            for (int tx = -thickness/2; tx <= thickness/2; tx++) {
                for (int ty = -thickness/2; ty <= thickness/2; ty++) {
                    int px = x0 + tx;
                    int py = y0 + ty;
                    if (px >= 0 && px < GardenConfig::SCREEN_WIDTH &&
                        py >= 0 && py < GardenConfig::SCREEN_HEIGHT) {
                        canvas_buffer[py * GardenConfig::SCREEN_WIDTH + px] = color;
                    }
                }
            }

            if (x0 == x1 && y0 == y1) break;

            int e2 = 2 * err;
            if (e2 > -dy) { err -= dy; x0 += sx; }
            if (e2 < dx) { err += dx; y0 += sy; }
        }
    }

    void drawFilledCircle(int cx, int cy, int radius, lv_color_t color) {
        for (int dy = -radius; dy <= radius; dy++) {
            for (int dx = -radius; dx <= radius; dx++) {
                if (dx * dx + dy * dy <= radius * radius) {
                    int px = cx + dx;
                    int py = cy + dy;
                    if (px >= 0 && px < GardenConfig::SCREEN_WIDTH &&
                        py >= 0 && py < GardenConfig::SCREEN_HEIGHT) {
                        canvas_buffer[py * GardenConfig::SCREEN_WIDTH + px] = color;
                    }
                }
            }
        }
    }

    void drawBranch(int idx) {
        if (idx < 0) return;
        Branch& b = branches[idx];

        if (b.is_pruned) return;
        if (b.growth_progress <= 0) return;

        // Calculate thickness based on depth
        int thickness = GardenConfig::TRUNK_WIDTH - b.depth;
        if (thickness < GardenConfig::MIN_BRANCH_WIDTH) {
            thickness = GardenConfig::MIN_BRANCH_WIDTH;
        }

        int x0 = (int)b.start_x;
        int y0 = (int)b.start_y;
        int x1 = (int)b.end_x();
        int y1 = (int)b.end_y();

        drawLine(x0, y0, x1, y1, thickness, color_branch);

        // Draw children
        if (b.has_children) {
            drawBranch(b.left_child_idx);
            drawBranch(b.right_child_idx);
        }
    }

    void drawBlossom(int cx, int cy, bool is_pink) {
        // Draw 5-petal cherry blossom (using pre-computed colors)
        lv_color_t petal_color = is_pink ? color_blossom_pink : color_blossom_white;

        int petal_radius = GardenConfig::BLOSSOM_RADIUS;

        // Draw petals
        for (int i = 0; i < GardenConfig::BLOSSOM_PETALS; i++) {
            float angle = i * (2 * M_PI / GardenConfig::BLOSSOM_PETALS) - M_PI / 2;
            int px = cx + cos(angle) * (petal_radius + 1);
            int py = cy + sin(angle) * (petal_radius + 1);
            drawFilledCircle(px, py, petal_radius - 1, petal_color);
        }

        // Draw center
        drawFilledCircle(cx, cy, 2, color_blossom_center);
    }

    void drawBlossoms(int idx) {
        if (idx < 0) return;
        Branch& b = branches[idx];

        if (b.is_pruned) return;
        if (b.growth_progress < 1.0f) return;

        // Draw blossoms at terminal branches (no children or max depth)
        if (!b.has_children || b.depth >= GardenConfig::MAX_DEPTH - 1) {
            int ex = (int)b.end_x();
            int ey = (int)b.end_y();
            // Alternate colors based on index
            drawBlossom(ex, ey, (idx % 2 == 0));
        }

        // Recurse to children
        if (b.has_children) {
            drawBlossoms(b.left_child_idx);
            drawBlossoms(b.right_child_idx);
        }
    }

    // ========================================================================
    // Growth Animation
    // ========================================================================

    void updateGrowth() {
        for (int i = 0; i < branch_count; i++) {
            Branch& b = branches[i];

            if (b.is_pruned) continue;

            if (b.is_growing) {
                b.growth_progress += GardenConfig::GROWTH_SPEED;

                if (b.growth_progress >= 1.0f) {
                    b.growth_progress = 1.0f;
                    b.is_growing = false;

                    // Create children when growth completes
                    if (b.depth < GardenConfig::MAX_DEPTH - 1) {
                        createChildren(i);
                    }
                }
            }

        }

        // Update positions based on parent end points
        updateBranchPositions(trunk_idx);
    }

    void updateBranchPositions(int idx) {
        if (idx < 0) return;
        Branch& b = branches[idx];

        if (b.has_children) {
            if (b.left_child_idx >= 0) {
                branches[b.left_child_idx].start_x = b.end_x();
                branches[b.left_child_idx].start_y = b.end_y();
                updateBranchPositions(b.left_child_idx);
            }
            if (b.right_child_idx >= 0) {
                branches[b.right_child_idx].start_x = b.end_x();
                branches[b.right_child_idx].start_y = b.end_y();
                updateBranchPositions(b.right_child_idx);
            }
        }
    }

    // ========================================================================
    // Wind Effect
    // ========================================================================

    void applyWind() {
        // Update ambient wind phase (continuous gentle sway)
        ambient_wind_phase += GardenConfig::AMBIENT_WIND_SPEED;
        if (ambient_wind_phase > 6.28318f) ambient_wind_phase -= 6.28318f;
        float ambient_sway = sin(ambient_wind_phase) * GardenConfig::AMBIENT_WIND_STRENGTH;

        // Apply ambient wind to all branches
        for (int i = 0; i < branch_count; i++) {
            Branch& b = branches[i];
            // Deeper branches sway more
            float depth_factor = (b.depth + 1) * 0.15f;
            b.angle = b.base_angle + ambient_sway * depth_factor;
        }
    }

    // ========================================================================
    // Falling Petals
    // ========================================================================

    int findNearestBlossom(int x, int y, float max_dist = 100.0f) {
        // Find the nearest terminal branch (blossom location)
        int nearest_idx = -1;
        float nearest_dist = max_dist;

        for (int i = 0; i < branch_count; i++) {
            Branch& b = branches[i];
            if (b.is_pruned || b.growth_progress < 1.0f) continue;

            // Only terminal branches have visible blossoms
            if (b.has_children && b.depth < GardenConfig::MAX_DEPTH - 1) continue;

            float ex = b.end_x();
            float ey = b.end_y();
            float dx = x - ex;
            float dy = y - ey;
            float dist = sqrt(dx * dx + dy * dy);

            if (dist < nearest_dist) {
                nearest_dist = dist;
                nearest_idx = i;
            }
        }
        return nearest_idx;
    }

    void spawnFallingPetal(float x, float y, bool is_pink) {
        // Find an inactive petal slot
        for (int i = 0; i < GardenConfig::MAX_FALLING_PETALS; i++) {
            if (!petals[i].active) {
                petals[i].x = x;
                petals[i].y = y;
                petals[i].vx = 0;
                petals[i].vy = GardenConfig::PETAL_FALL_SPEED;
                petals[i].rotation = random(628) / 100.0f;  // 0 to 2*PI
                petals[i].rot_speed = GardenConfig::PETAL_ROT_SPEED * (random(100) > 50 ? 1 : -1);
                petals[i].drift_phase = random(628) / 100.0f;
                petals[i].active = true;
                petals[i].is_pink = is_pink;
                return;
            }
        }
    }

    void updateFallingPetals() {
        for (int i = 0; i < GardenConfig::MAX_FALLING_PETALS; i++) {
            if (!petals[i].active) continue;

            FallingPetal& p = petals[i];

            // Apply gravity
            p.vy += GardenConfig::PETAL_GRAVITY;

            // Apply drift (side-to-side flutter)
            p.drift_phase += 0.1f;
            p.vx = sin(p.drift_phase) * GardenConfig::PETAL_DRIFT;

            // Update position
            p.x += p.vx;
            p.y += p.vy;

            // Update rotation
            p.rotation += p.rot_speed;

            // Deactivate when petal lands on ground (y=430)
            if (p.y >= 430) {
                p.y = 430;        // Rest on ground
                p.vy = 0;         // Stop falling
                p.vx = 0;         // Stop drifting
                p.active = false; // Deactivate
            }
        }
    }

    void drawFallingPetal(FallingPetal& p) {
        if (!p.active) return;

        lv_color_t petal_color = p.is_pink ? color_blossom_pink : color_blossom_white;

        // Draw a simple petal as a small ellipse/oval shape
        int petal_radius = 4;

        // Draw petal with slight rotation effect (stretched circle)
        float cos_r = cos(p.rotation);
        float sin_r = sin(p.rotation);

        for (int dy = -petal_radius; dy <= petal_radius; dy++) {
            for (int dx = -petal_radius - 1; dx <= petal_radius + 1; dx++) {
                // Create elongated ellipse shape
                float rx = dx / 1.5f;  // Stretch horizontally
                if (rx * rx + dy * dy <= petal_radius * petal_radius) {
                    // Apply rotation
                    int rotated_dx = (int)(dx * cos_r - dy * sin_r);
                    int rotated_dy = (int)(dx * sin_r + dy * cos_r);

                    int px = (int)p.x + rotated_dx;
                    int py = (int)p.y + rotated_dy;

                    if (px >= 0 && px < GardenConfig::SCREEN_WIDTH &&
                        py >= 0 && py < GardenConfig::SCREEN_HEIGHT) {
                        canvas_buffer[py * GardenConfig::SCREEN_WIDTH + px] = petal_color;
                    }
                }
            }
        }
    }

    void drawFallingPetals() {
        for (int i = 0; i < GardenConfig::MAX_FALLING_PETALS; i++) {
            if (petals[i].active) {
                drawFallingPetal(petals[i]);
            }
        }
    }

    // ========================================================================
    // Touch Handling
    // ========================================================================

    float distanceToSegment(float px, float py, float x1, float y1, float x2, float y2) {
        float dx = x2 - x1;
        float dy = y2 - y1;
        float len_sq = dx * dx + dy * dy;

        if (len_sq < 0.001f) {
            return sqrt((px - x1) * (px - x1) + (py - y1) * (py - y1));
        }

        float t = max(0.0f, min(1.0f, ((px - x1) * dx + (py - y1) * dy) / len_sq));
        float proj_x = x1 + t * dx;
        float proj_y = y1 + t * dy;

        return sqrt((px - proj_x) * (px - proj_x) + (py - proj_y) * (py - proj_y));
    }

    int findNearestBranch(int x, int y, float max_dist = 50.0f) {
        int nearest_idx = -1;
        float nearest_dist = max_dist;

        for (int i = 0; i < branch_count; i++) {
            Branch& b = branches[i];
            if (b.is_pruned || b.growth_progress < 0.5f) continue;

            float dist = distanceToSegment(x, y, b.start_x, b.start_y, b.end_x(), b.end_y());
            if (dist < nearest_dist) {
                nearest_dist = dist;
                nearest_idx = i;
            }
        }
        return nearest_idx;
    }

    void pruneRecursive(int idx) {
        if (idx < 0) return;
        Branch& b = branches[idx];
        b.is_pruned = true;
        b.is_growing = false;
        pruneRecursive(b.left_child_idx);
        pruneRecursive(b.right_child_idx);
    }

    bool lineIntersectsBranch(int x1, int y1, int x2, int y2, Branch& b) {
        // Simple line segment intersection check
        float bx1 = b.start_x, by1 = b.start_y;
        float bx2 = b.end_x(), by2 = b.end_y();

        float d = (x1 - x2) * (by1 - by2) - (y1 - y2) * (bx1 - bx2);
        if (fabs(d) < 0.0001f) return false;

        float t = ((x1 - bx1) * (by1 - by2) - (y1 - by1) * (bx1 - bx2)) / d;
        float u = -((x1 - x2) * (y1 - by1) - (y1 - y2) * (x1 - bx1)) / d;

        return (t >= 0 && t <= 1 && u >= 0 && u <= 1);
    }

    void handleTap(int x, int y) {
        // Find nearest blossom and spawn a falling petal
        int nearest = findNearestBlossom(x, y, 100.0f);
        if (nearest >= 0) {
            Branch& b = branches[nearest];
            float ex = b.end_x();
            float ey = b.end_y();
            // Alternate colors based on branch index
            bool is_pink = (nearest % 2 == 0);
            spawnFallingPetal(ex, ey, is_pink);
        }
    }

    void handleSwipe(int x1, int y1, int x2, int y2) {
        // Check for branch intersections and prune
        for (int i = 0; i < branch_count; i++) {
            Branch& b = branches[i];
            if (b.is_pruned || b.growth_progress < 0.5f) continue;
            if (b.depth == 0) continue;  // Don't prune trunk

            if (lineIntersectsBranch(x1, y1, x2, y2, b)) {
                pruneRecursive(i);
                break;  // Only prune one branch per swipe
            }
        }
    }

    // ========================================================================
    // Rendering
    // ========================================================================

    void render() {
        clearCanvas();
        drawBranch(trunk_idx);
        drawBlossoms(trunk_idx);
        drawFallingPetals();
        lv_obj_invalidate(canvas);
    }

    // ========================================================================
    // Animation Timer Callback
    // ========================================================================

    static void animationCallback(lv_timer_t* timer) {
        Garden* g = (Garden*)timer->user_data;
        g->update();
    }

    static void touchCallback(lv_event_t* e) {
        Garden* g = (Garden*)lv_event_get_user_data(e);
        lv_event_code_t code = lv_event_get_code(e);
        lv_indev_t* indev = lv_indev_get_act();
        if (!indev) return;

        lv_point_t point;
        lv_indev_get_point(indev, &point);

        if (code == LV_EVENT_PRESSED) {
            g->touch_active = true;
            g->touch_start_x = point.x;
            g->touch_start_y = point.y;
            g->touch_current_x = point.x;
            g->touch_current_y = point.y;
            g->touch_start_time = millis();
        }
        else if (code == LV_EVENT_PRESSING) {
            g->touch_current_x = point.x;
            g->touch_current_y = point.y;
        }
        else if (code == LV_EVENT_RELEASED) {
            g->touch_active = false;

            int dx = g->touch_current_x - g->touch_start_x;
            int dy = g->touch_current_y - g->touch_start_y;
            int dist = sqrt(dx * dx + dy * dy);
            unsigned long duration = millis() - g->touch_start_time;

            if (dist < GardenConfig::TAP_THRESHOLD && duration < GardenConfig::TAP_DURATION_MS) {
                // It's a tap - add branch
                g->handleTap(g->touch_start_x, g->touch_start_y);
            }
            else if (dist > GardenConfig::SWIPE_MIN_DIST) {
                // It's a swipe - try to prune
                g->handleSwipe(g->touch_start_x, g->touch_start_y,
                              g->touch_current_x, g->touch_current_y);
            }
        }
    }

public:
    Garden() : canvas(nullptr), canvas_buffer(nullptr), background_buffer(nullptr),
               branch_count(0), trunk_idx(-1), wind_offset(0), target_wind(0),
               ambient_wind_phase(0),
               touch_active(false), touch_start_x(0), touch_start_y(0),
               touch_current_x(0), touch_current_y(0), touch_start_time(0),
               animation_timer(nullptr) {
        // Initialize petals as inactive
        for (int i = 0; i < GardenConfig::MAX_FALLING_PETALS; i++) {
            petals[i].active = false;
        }
    }

    ~Garden() {
        if (animation_timer) {
            lv_timer_del(animation_timer);
        }
        if (canvas_buffer) {
            heap_caps_free(canvas_buffer);
        }
        if (background_buffer) {
            heap_caps_free(background_buffer);
        }
    }

    void init() {
        // Initialize random seed
        randomSeed(analogRead(0) + millis());

        // Allocate canvas buffer in PSRAM
        size_t buf_size = GardenConfig::SCREEN_WIDTH * GardenConfig::SCREEN_HEIGHT * sizeof(lv_color_t);
        canvas_buffer = (lv_color_t*)heap_caps_malloc(buf_size, MALLOC_CAP_SPIRAM);

        if (!canvas_buffer) {
            Serial.println("ERROR: Failed to allocate canvas buffer!");
            return;
        }

        // Allocate background buffer for static scenery
        background_buffer = (lv_color_t*)heap_caps_malloc(buf_size, MALLOC_CAP_SPIRAM);

        if (!background_buffer) {
            Serial.println("ERROR: Failed to allocate background buffer!");
            heap_caps_free(canvas_buffer);
            canvas_buffer = nullptr;
            return;
        }

        // Create canvas
        canvas = lv_canvas_create(lv_scr_act());
        lv_canvas_set_buffer(canvas, canvas_buffer,
            GardenConfig::SCREEN_WIDTH, GardenConfig::SCREEN_HEIGHT, LV_IMG_CF_TRUE_COLOR);
        lv_obj_align(canvas, LV_ALIGN_TOP_LEFT, 0, 0);

        // Pre-compute colors
        color_branch = lv_color_hex(GardenConfig::COLOR_BRANCH);
        color_blossom_pink = lv_color_hex(GardenConfig::COLOR_BLOSSOM_PINK);
        color_blossom_white = lv_color_hex(GardenConfig::COLOR_BLOSSOM_WHITE);
        color_blossom_center = lv_color_hex(GardenConfig::COLOR_BLOSSOM_CENTER);

        // Render static Japanese scenery background
        Serial.println("Rendering scenery background...");
        renderSceneryBackground();
        Serial.println("Scenery rendered!");

        // Enable touch events on canvas
        lv_obj_add_flag(canvas, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_add_event_cb(canvas, touchCallback, LV_EVENT_PRESSED, this);
        lv_obj_add_event_cb(canvas, touchCallback, LV_EVENT_PRESSING, this);
        lv_obj_add_event_cb(canvas, touchCallback, LV_EVENT_RELEASED, this);

        // Initialize tree
        initTree();

        // Initial render
        render();

        // Create animation timer
        animation_timer = lv_timer_create(animationCallback,
            GardenConfig::UPDATE_INTERVAL_MS, this);

        Serial.println("Garden initialized!");
        Serial.println("- Tap to release falling petals");
        Serial.println("- Swipe to prune branches");
    }

    void update() {
        applyWind();
        updateGrowth();
        updateFallingPetals();
        render();
    }
};

#endif // GARDEN_H
