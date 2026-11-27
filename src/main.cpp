#include <Arduino.h>
#include <TFT_eSPI.h>

#define BTN_UP      14
#define BTN_DOWN    27
#define BTN_LEFT    26
#define BTN_RIGHT   33
#define BTN_OPT     32
#define BTN_SPECIAL 13
#define BUZZER_PIN  25

TFT_eSPI tft = TFT_eSPI();
TFT_eSprite canvas = TFT_eSprite(&tft);

struct Button {
    uint8_t pin;
    const char* name;
    bool pressed;
    bool lastState;
    unsigned long lastDebounce;
};

Button buttons[6] = {
    {BTN_UP,      "UP",   false, false, 0},
    {BTN_DOWN,    "DOWN", false, false, 0},
    {BTN_LEFT,    "LEFT", false, false, 0},
    {BTN_RIGHT,   "RGHT", false, false, 0},
    {BTN_OPT,     "OPT",  false, false, 0},
    {BTN_SPECIAL, "SPEC", false, false, 0}
};

const unsigned long DEBOUNCE_MS = 25;

void updateButtons() {
    unsigned long now = millis();
    for (int i = 0; i < 6; i++) {
        bool reading = (digitalRead(buttons[i].pin) == LOW);
        if (reading != buttons[i].lastState) {
            buttons[i].lastDebounce = now;
        }
        if ((now - buttons[i].lastDebounce) > DEBOUNCE_MS) {
            if (reading && !buttons[i].pressed) {
                tone(BUZZER_PIN, 600 + (i * 120), 40);
            }
            buttons[i].pressed = reading;
        }
        buttons[i].lastState = reading;
    }
}

void drawButtonBox(int x, int y, int w, int h, const char* label, bool active) {
    uint16_t fill = active ? TFT_GREEN : TFT_DARKGREY;
    uint16_t text = active ? TFT_BLACK : TFT_WHITE;

    canvas.fillRoundRect(x, y, w, h, 4, fill);
    canvas.drawRoundRect(x, y, w, h, 4, TFT_WHITE);
    canvas.setTextColor(text, fill);
    canvas.setTextDatum(MC_DATUM);
    canvas.drawString(label, x + w / 2, y + h / 2, 1);
}

void setup() {
    Serial.begin(115200);
    pinMode(BUZZER_PIN, OUTPUT);

    for (int i = 0; i < 6; i++) {
        pinMode(buttons[i].pin, INPUT_PULLUP);
    }

    tft.init();
    tft.setRotation(1);
    tft.fillScreen(TFT_BLACK);

    canvas.setColorDepth(16);
    canvas.createSprite(160, 128);
}

void loop() {
    updateButtons();

    canvas.fillSprite(TFT_NAVY);
    canvas.setTextColor(TFT_YELLOW, TFT_NAVY);
    canvas.setTextDatum(TC_DATUM);
    canvas.drawString("TESTE HARDWARE - FASE 1", 80, 6, 1);

    drawButtonBox(36, 30, 32, 22, "UP",   buttons[0].pressed);
    drawButtonBox(36, 82, 32, 22, "DOWN", buttons[1].pressed);
    drawButtonBox(4,  56, 32, 22, "LEFT", buttons[2].pressed);
    drawButtonBox(68, 56, 32, 22, "RGHT", buttons[3].pressed);

    drawButtonBox(112, 36, 40, 26, "OPT",  buttons[4].pressed);
    drawButtonBox(112, 74, 40, 26, "SPEC", buttons[5].pressed);

    canvas.pushSprite(0, 0);
    delay(16);
}