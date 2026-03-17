// ============================================================
// test_main.cpp  –  Bitmap Sprite Test (v6 – Clean Background)
//
// This version assumes all sprites have a pure black background
// (0x0000). Export your PNGs from your image editor with the
// background erased/filled black, then run through image2cpp
// with "Background color → Black". No transparency tricks
// needed — the sprite sits cleanly on a black screen.
//
// image2cpp settings (must match what you used before):
//   - Canvas size:    64 × 64
//   - Background:     Black
//   - Color format:   RGB565 (16-bit, big-endian)
//   - Swap bytes:     YES
//
// Buttons (active LOW — pin to GND, no resistor needed):
//   GPIO 12 → NEUTRAL  (blinks every 2.4 s)
//   GPIO 13 → PANIC
//   GPIO 16 → HAPPY    (blinks every 2.4 s)
// ============================================================

#include <Arduino.h>
#include <SPI.h>
#include <TFT_eSPI.h>
#include "sprites.h"

TFT_eSPI    tft = TFT_eSPI();
TFT_eSprite buf = TFT_eSprite(&tft);   // full-screen double buffer

// ── Screen geometry (landscape after setRotation(1)) ────────
const int SCR_W = 160;
const int SCR_H = 128;

// ── Sprite placement: centred ────────────────────────────────
const int SPR_X = (SCR_W - SPRITE_W) / 2;   // = 48
const int SPR_Y = (SCR_H - SPRITE_H) / 2;   // = 32

// ── Background is always black to match sprite background ────
#define COL_BG  0x0000

// ── Buttons ─────────────────────────────────────────────────
const int BTN_NEUTRAL = 12;
const int BTN_PANIC   = 13;
const int BTN_HAPPY   = 16;

// ── State ────────────────────────────────────────────────────
enum AnimState { NEUTRAL, PANIC, HAPPY };
AnimState currentState = NEUTRAL;

// ── Checklist dots ───────────────────────────────────────────
bool checklistStatus[5] = {false, false, false, false, false};
int  checkDotIndex      = 0;
unsigned long lastDotTime  = 0;
const int     DOT_INTERVAL = 700;

// ── Blink ────────────────────────────────────────────────────
const unsigned long BLINK_CYCLE    = 2400;
const unsigned long BLINK_DURATION = 130;

// ── Frame rate ───────────────────────────────────────────────
unsigned long lastFrameTime = 0;
const int     FRAME_MS      = 80;   // ~12 fps

// ── Overlay colors ───────────────────────────────────────────
#define COL_GREEN    0x07E0
#define COL_RED      0xF800
#define COL_OUTLINE  0x2965
#define COL_YELLOW   0xFFE0
#define COL_PINK_TXT 0xFB56
#define COL_WHITE    0xFFFF

const char*    STATE_LABEL[] = { "WAITING...", "CHECK LIST!", "LAUNCH CLEAR!" };
const uint16_t STATE_COLOR[] = { COL_YELLOW, COL_PINK_TXT, COL_GREEN };

// -------------------------------------------------------
// pushSpriteToBuf()
//
// Draws a PROGMEM const RGB565 array into the sprite buffer.
// TFT_eSprite::pushImage requires a non-const pointer, so
// we use const_cast here — this is safe because pushImage
// only reads the data, never writes to it.
// -------------------------------------------------------
void pushSpriteToBuf(int x, int y, int w, int h, const uint16_t* data) {
    buf.pushImage(x, y, w, h, const_cast<uint16_t*>(data));
}

// -------------------------------------------------------
// drawFrame()
// Composes entire frame in RAM buffer, pushes once.
// -------------------------------------------------------
void drawFrame(AnimState state) {
    // 1. Clear buffer with black ──────────────────────────
    buf.fillSprite(COL_BG);

    // 2. Pick the right sprite ────────────────────────────
    const uint16_t* sprite = nullptr;
    switch (state) {
        case NEUTRAL: {
            bool blink = (millis() % BLINK_CYCLE < BLINK_DURATION);
            sprite = blink ? face_blink : face_neutral;
            break;
        }
        case PANIC:
            sprite = face_checklist_progress;
            break;
        case HAPPY: {
            bool blink = (millis() % BLINK_CYCLE < BLINK_DURATION);
            sprite = blink ? face_happy_blink : face_happy;
            break;
        }
    }

    // 3. Draw sprite into buffer ───────────────────────────
    if (sprite != nullptr) {
        pushSpriteToBuf(SPR_X, SPR_Y, SPRITE_W, SPRITE_H, sprite);
    }

    // 4. State label (below sprite) ───────────────────────
    int labelY = SPR_Y + SPRITE_H + 3;
    buf.setTextColor(STATE_COLOR[state], COL_BG);
    buf.drawCentreString(STATE_LABEL[state], SCR_W / 2, labelY, 2);

    // 5. Checklist dots (bottom row) ─────────────────────
    const int DOT_SPACING = 22;
    const int DOT_R       = 5;
    const int totalSpan   = (5 - 1) * DOT_SPACING;
    const int dotStartX   = (SCR_W - totalSpan) / 2;
    const int dotY        = SCR_H - 8;

    for (int i = 0; i < 5; i++) {
        int x = dotStartX + i * DOT_SPACING;
        if (checklistStatus[i]) {
            buf.fillCircle(x, dotY, DOT_R, COL_GREEN);
            buf.drawCircle(x, dotY, DOT_R, COL_OUTLINE);
        } else {
            buf.fillCircle(x, dotY, DOT_R, COL_BG);
            buf.drawCircle(x, dotY, DOT_R, COL_RED);
        }
    }

    // 6. Push entire composed frame to display ────────────
    buf.pushSprite(0, 0);
}

// -------------------------------------------------------
bool buttonPressed(int pin) {
    if (digitalRead(pin) == LOW) {
        delay(40);
        if (digitalRead(pin) == LOW) return true;
    }
    return false;
}

// -------------------------------------------------------
void setup() {
    Serial.begin(115200);
    Serial.println("=== Sprite Test v6 (clean background) ===");

    tft.init();
    tft.setRotation(1);            // landscape: 160 × 128
    tft.fillScreen(COL_BG);

    // Allocate double buffer once — 160×128×2 = 40 960 bytes
    buf.createSprite(SCR_W, SCR_H);
    if (!buf.getPointer()) {
        Serial.println("ERROR: sprite buffer allocation failed!");
        // If this prints, your board is out of RAM — reduce SCR_W/H
    } else {
        Serial.printf("Buffer OK. Free heap: %d bytes\n", ESP.getFreeHeap());
    }

    pinMode(BTN_NEUTRAL, INPUT_PULLUP);
    pinMode(BTN_PANIC,   INPUT_PULLUP);
    pinMode(BTN_HAPPY,   INPUT_PULLUP);

    for (int i = 0; i < 5; i++) checklistStatus[i] = false;
}

// -------------------------------------------------------
void loop() {
    if (buttonPressed(BTN_NEUTRAL)) {
        currentState = NEUTRAL;
        for (int i = 0; i < 5; i++) checklistStatus[i] = false;
        checkDotIndex = 0;
        Serial.println("[STATE] NEUTRAL");
        while (digitalRead(BTN_NEUTRAL) == LOW);
    }
    if (buttonPressed(BTN_PANIC)) {
        currentState = PANIC;
        Serial.println("[STATE] PANIC");
        while (digitalRead(BTN_PANIC) == LOW);
    }
    if (buttonPressed(BTN_HAPPY)) {
        currentState = HAPPY;
        for (int i = 0; i < 5; i++) checklistStatus[i] = true;
        checkDotIndex = 5;
        Serial.println("[STATE] HAPPY");
        while (digitalRead(BTN_HAPPY) == LOW);
    }

    if (currentState == NEUTRAL && millis() - lastDotTime > DOT_INTERVAL) {
        lastDotTime = millis();
        if (checkDotIndex < 5) {
            checklistStatus[checkDotIndex++] = true;
        } else {
            for (int i = 0; i < 5; i++) checklistStatus[i] = false;
            checkDotIndex = 0;
        }
    }

    if (millis() - lastFrameTime > FRAME_MS) {
        lastFrameTime = millis();
        drawFrame(currentState);
    }

    delay(10);
}