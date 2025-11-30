/**
 * @file ws-4.3-garden.ino
 * @brief Generative Fractal Tree Garden for Waveshare ESP32-S3-Touch-LCD-4.3
 *
 * A minimalist Zen garden featuring:
 * - Recursive fractal tree that grows in real-time
 * - Cherry blossom flowers at branch tips
 * - Touch interactions: tap to add, swipe to prune, drag for wind
 *
 * Hardware: Waveshare ESP32-S3-Touch-LCD-4.3 (800x480, GT911 touch)
 */

#include <Arduino.h>
#include <esp_display_panel.hpp>
#include <lvgl.h>
#include "lvgl_v8_port.h"
#include "garden.h"

using namespace esp_panel::drivers;
using namespace esp_panel::board;

// Global garden instance
Garden* garden = nullptr;

void setup() {
    Serial.begin(115200);
    Serial.println("ESP32-S3 Zen Garden");
    Serial.println("===================");

    // Initialize board (LCD + Touch + IO Expander)
    Serial.println("Initializing board...");
    Board* board = new Board();
    board->init();

#if LVGL_PORT_AVOID_TEARING_MODE
    // Configure frame buffers for anti-tearing
    auto lcd = board->getLCD();
    lcd->configFrameBufferNumber(LVGL_PORT_DISP_BUFFER_NUM);

#if ESP_PANEL_DRIVERS_BUS_ENABLE_RGB && CONFIG_IDF_TARGET_ESP32S3
    // Configure bounce buffer for RGB LCD on ESP32-S3
    auto lcd_bus = lcd->getBus();
    if (lcd_bus->getBasicAttributes().type == ESP_PANEL_BUS_TYPE_RGB) {
        static_cast<BusRGB*>(lcd_bus)->configRGB_BounceBufferSize(
            lcd->getFrameWidth() * 10
        );
    }
#endif
#endif

    // Start board
    if (!board->begin()) {
        Serial.println("ERROR: Board initialization failed!");
        while (1) { delay(1000); }
    }
    Serial.println("Board initialized successfully");

    // Initialize LVGL
    Serial.println("Initializing LVGL...");
    if (!lvgl_port_init(board->getLCD(), board->getTouch())) {
        Serial.println("ERROR: LVGL initialization failed!");
        while (1) { delay(1000); }
    }
    Serial.println("LVGL initialized successfully");

    // Create Garden
    Serial.println("Creating Zen Garden...");
    lvgl_port_lock(-1);
    garden = new Garden();
    garden->init();
    lvgl_port_unlock();

    Serial.println("===================");
    Serial.println("Zen Garden Ready!");
    Serial.println("Watch the tree grow...");
}

void loop() {
    // LVGL timer handles animation via callback
    // Just need a small delay to prevent watchdog issues
    delay(5);
}
