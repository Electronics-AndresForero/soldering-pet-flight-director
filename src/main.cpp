#include <Arduino.h>
#include <SPI.h>
#include <TFT_eSPI.h> // Graphics and font library for ST7735

// Initialize the display
TFT_eSPI tft = TFT_eSPI();
TFT_eSprite spr = TFT_eSprite(&tft); // Sprite for off-screen drawing (smoother animation)

// --- Pin Definitions (Connect your sensors here) ---
// Hall Effect Sensors (one for each checklist item)
const int HALL_PINS[5] = {32, 33, 25, 26, 27}; // Example GPIOs, CHANGE as needed
const int NUM_HALLS = 5;

// Iron Sensor (Gatekeeper) - Using a simple button or IR sensor
const int IRON_SENSOR_PIN = 14; // Low = iron in holder, High = iron picked up?

// Optional Sponge Moisture Sensor (Analog)
const int SPONGE_SENSOR_PIN = 34; // Analog pin

// --- Program Variables ---
bool checklistStatus[5] = {false, false, false, false, false};
bool ironPickedUp = false;
unsigned long lastAnimationTime = 0;
int animationFrame = 0;
bool systemArmed = false; // True when checklist is complete

// --- Function to read all Hall Effect Sensors ---
void updateChecklist() {
    for (int i = 0; i < NUM_HALLS; i++) {
        // Hall sensor modules (like KY-003) are digital: LOW when magnet is near, HIGH when not.
        // We'll assume LOW means "checked". Use '!' to invert if your module works opposite.
        checklistStatus[i] = (digitalRead(HALL_PINS[i]) == LOW);
    }
    // Check if all items are true
    bool allChecked = true;
    for (int i = 0; i < NUM_HALLS; i++) {
        if (!checklistStatus[i]) {
            allChecked = false;
            break;
        }
    }
    systemArmed = allChecked;
}

// --- Function to draw the face based on status ---
void drawFace() {
    spr.createSprite(128, 160); // Create a sprite buffer the size of the screen
    spr.fillSprite(TFT_BLACK);  // Clear the sprite with black background

    // 1. Draw the Head (a simple circle)
    spr.fillCircle(64, 70, 50, TFT_DARKGREY); // Head at (64,70) radius 50
    spr.fillCircle(64, 70, 48, TFT_LIGHTGREY); // Inner circle for 'face' color

    // 2. Draw Eyes (they move or change based on animation)
    int leftEyeX = 40, rightEyeX = 88;
    int eyeY = 50;

    if (!systemArmed && ironPickedUp) {
        // --- GATEKEEPER MODE: Panicked, arms outstretched ---
        // Draw X eyes
        tft.drawLine(35, 45, 45, 55, TFT_RED);
        tft.drawLine(45, 45, 35, 55, TFT_RED);
        tft.drawLine(83, 45, 93, 55, TFT_RED);
        tft.drawLine(93, 45, 83, 55, TFT_RED);
        // Draw a "STOP" sign or message
        spr.setTextColor(TFT_RED, TFT_BLACK);
        spr.drawCentreString("CHECKLIST!", 64, 110, 1);
        spr.drawCentreString("COMPLETE FIRST", 64, 130, 1);
    } else if (systemArmed) {
        // --- HAPPY MODE: Big smile, twinkling eyes (LAUNCH CLEAR!) ---
        spr.fillCircle(leftEyeX, eyeY, 8, TFT_WHITE); // White of eye
        spr.fillCircle(rightEyeX, eyeY, 8, TFT_WHITE);
        spr.fillCircle(leftEyeX-2, eyeY-1, 3, TFT_BLACK); // Pupil (looks slightly to side)
        spr.fillCircle(rightEyeX+2, eyeY-1, 3, TFT_BLACK);
        // Smile
        spr.drawWideLine(40, 85, 60, 95, 3, TFT_BLACK);
        spr.drawWideLine(88, 85, 68, 95, 3, TFT_BLACK);
        // Celebration Text
        spr.setTextColor(TFT_GREEN, TFT_BLACK);
        spr.drawCentreString("LAUNCH CLEAR!", 64, 120, 1);
    } else {
        // --- NEUTRAL/WAITING MODE: Blinking, patient expression ---
        // Simple blink animation based on time
        if (millis() % 2000 < 100) { // Blink for 100ms every 2 seconds
            spr.fillCircle(leftEyeX, eyeY, 8, TFT_BLACK); // Closed eye
            spr.fillCircle(rightEyeX, eyeY, 8, TFT_BLACK);
        } else {
            spr.fillCircle(leftEyeX, eyeY, 8, TFT_WHITE);
            spr.fillCircle(rightEyeX, eyeY, 8, TFT_WHITE);
            spr.fillCircle(leftEyeX, eyeY, 3, TFT_BLACK); // Pupil
            spr.fillCircle(rightEyeX, eyeY, 3, TFT_BLACK);
        }
        // Neutral mouth (small line)
        spr.drawWideLine(50, 90, 78, 90, 2, TFT_BLACK);
    }

    // 3. Draw the checklist status on the lower part of the screen
    for (int i = 0; i < NUM_HALLS; i++) {
        int x = 10 + (i * 22); // Space them out
        int y = 140;
        if (checklistStatus[i]) {
            spr.fillCircle(x, y, 5, TFT_GREEN); // Green dot for checked
        } else {
            spr.drawCircle(x, y, 5, TFT_RED); // Red ring for unchecked
        }
    }

    // Push the sprite from memory to the actual screen
    spr.pushSprite(0, 0);
    spr.deleteSprite(); // Free memory
}

void setup() {
    Serial.begin(115200);
    Serial.println("Starting Flight Director Pet...");

    // Initialize display
    tft.init();
    tft.setRotation(1); // Adjust if your display orientation is wrong (0,1,2,3)
    tft.fillScreen(TFT_BLACK);

    // Configure sensor pins
    for (int i = 0; i < NUM_HALLS; i++) {
        pinMode(HALL_PINS[i], INPUT_PULLUP); // Use internal pull-up for digital sensors
    }
    pinMode(IRON_SENSOR_PIN, INPUT_PULLUP);

    // Optional: pinMode for sponge sensor (analog, no pullup needed)

    Serial.println("Setup complete.");
}

void loop() {
    // 1. Read all sensors
    updateChecklist();
    ironPickedUp = (digitalRead(IRON_SENSOR_PIN) == HIGH); // Adjust logic based on your sensor wiring

    // 2. Update the display (but not too fast - 30fps is fine)
    if (millis() - lastAnimationTime > 100) { // Update every 100ms (10 fps)
        lastAnimationTime = millis();
        drawFace();
    }

    // 3. Optional: Add small delay to prevent watchdog issues
    delay(10);
}