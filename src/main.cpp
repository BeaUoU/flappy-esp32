#include <Arduino.h>
#include <TFT_eSPI.h>
#include "config.h"
#include "renderer.h"
#include "ranking_server.h"

TFT_eSPI tft = TFT_eSPI();
TFT_eSprite canvas = TFT_eSprite(&tft);
GameData game;

enum BtnId { B_UP = 0, B_DOWN, B_LEFT, B_RIGHT, B_OPT, B_SPEC };

struct ButtonState {
    uint8_t pin;
    bool stableState;
    bool lastReading;
    bool justPressed;
    unsigned long lastDebounceMs;
};

ButtonState btns[6] = {
    {BTN_UP,      false, false, false, 0},
    {BTN_DOWN,    false, false, false, 0},
    {BTN_LEFT,    false, false, false, 0},
    {BTN_RIGHT,   false, false, false, 0},
    {BTN_OPT,     false, false, false, 0},
    {BTN_SPECIAL, false, false, false, 0}
};

const unsigned long DEBOUNCE_MS = 22;
unsigned long lastFrameMs = 0;

void updateButtons() {
    unsigned long now = millis();
    for (int i = 0; i < 6; i++) {
        btns[i].justPressed = false;
        bool reading = (digitalRead(btns[i].pin) == LOW);
        if (reading != btns[i].lastReading) {
            btns[i].lastDebounceMs = now;
        }
        if ((now - btns[i].lastDebounceMs) > DEBOUNCE_MS) {
            if (reading != btns[i].stableState) {
                btns[i].stableState = reading;
                if (reading) btns[i].justPressed = true;
            }
        }
        btns[i].lastReading = reading;
    }
}

void beep(int freq, int dur) {
    tone(BUZZER_PIN, freq, dur);
}

void spawnCoinNear(const Pipe &p) {
    game.coin.active = true;
    game.coin.x = p.x + (PIPE_W / 2) - (COIN_SIZE / 2);
    game.coin.y = p.topH + (p.gap / 2) - (COIN_SIZE / 2) + random(-8, 9);
}

void configurePipe(int idx, float startX, bool allowSurprise) {
    int dynamicGap = max(38, 48 - (game.score / 6));
    game.pipes[idx].x = startX;
    game.pipes[idx].gap = dynamicGap;
    game.pipes[idx].topH = random(16, PLAY_H - dynamicGap - 16);
    game.pipes[idx].scored = false;

    bool surprise = allowSurprise && (game.score >= 4) && (random(0, 100) < 28);
    game.pipes[idx].isSurprise = surprise;
    game.pipes[idx].warningActive = surprise;
    game.pipes[idx].warningStartMs = millis();
    game.pipes[idx].speedMult = surprise ? 1.45f : 1.0f;

    if (!game.coin.active && !surprise) {
        spawnCoinNear(game.pipes[idx]);
    }
}

void startNewRun() {
    game.state = STATE_COUNTDOWN;
    game.countdownStartMs = millis();
    game.lastCountdownStep = -1;
    game.birdY = PLAY_H / 2.0f - 6.0f;
    game.birdVy = 0.0f;
    game.score = 0;
    game.coins = 0;
    game.matchCode[0] = '\0';
    game.dayPhase = PHASE_MORNING;
    game.nextPhase = PHASE_AFTERNOON;
    game.phaseBlend = 0;
    game.phaseTimerMs = 0.0f;
    game.slowMoActive = false;
    game.timeScale = 1.0f;
    game.coin.active = false;

    configurePipe(0, SCREEN_W + 20, false);
    configurePipe(1, SCREEN_W + 20 + 96, false);
}

void triggerGameOver() {
    game.state = STATE_DYING;
    game.dyingStartMs = millis();
    game.birdVy = -3.0f;
    game.slowMoActive = false;
    game.timeScale = 1.0f;
    beep(160, 120);
}

void updateDayCycle(float dtMs) {
    const float PHASE_DURATION_MS = 25000.0f;
    const float FADE_DURATION_MS  = 6000.0f;

    game.phaseTimerMs += dtMs;
    if (game.phaseTimerMs >= PHASE_DURATION_MS) {
        game.phaseTimerMs -= PHASE_DURATION_MS;
        game.dayPhase = (DayPhase)((game.dayPhase + 1) % 3);
    }

    game.nextPhase = (DayPhase)((game.dayPhase + 1) % 3);
    float fadeStart = PHASE_DURATION_MS - FADE_DURATION_MS;

    if (game.phaseTimerMs > fadeStart) {
        float t = (game.phaseTimerMs - fadeStart) / FADE_DURATION_MS;
        game.phaseBlend = (uint8_t)(t * 255.0f);
    } else {
        game.phaseBlend = 0;
    }
}

void updatePlaying(float dtMs) {
    if (btns[B_OPT].justPressed) {
        game.pauseIndex = 0;
        game.state = STATE_PAUSED;
        beep(500, 40);
        return;
    }

    updateDayCycle(dtMs);

    if (btns[B_SPEC].justPressed && !game.slowMoActive && game.coins >= COINS_FOR_SPECIAL) {
        game.slowMoActive = true;
        game.slowMoStartMs = millis();
        game.coins = 0;
        game.timeScale = 0.42f;
        beep(440, 120);
    }

    if (game.slowMoActive && (millis() - game.slowMoStartMs >= SLOWMO_DURATION_MS)) {
        game.slowMoActive = false;
        game.timeScale = 1.0f;
        beep(880, 60);
    }

    float birdStep = dtMs / 16.666f;
    float worldStep = birdStep * game.timeScale;

    if (btns[B_UP].justPressed) {
        game.birdVy = -2.2f;
        beep(650, 25);
    }

    game.birdVy += 0.13f * birdStep;
    if (game.birdVy > 2.8f) game.birdVy = 2.8f;
    game.birdY += game.birdVy * birdStep;

    float baseSpeed = min(3.0f, 1.55f + (game.score * 0.045f));

    game.groundOffset += baseSpeed * worldStep;
    game.cloudOffset += (baseSpeed * 0.25f) * worldStep;

    for (int i = 0; i < MAX_PIPES; i++) {
        Pipe &p = game.pipes[i];

        if (p.warningActive) {
            if (millis() - p.warningStartMs >= 450) {
                p.warningActive = false;
                p.x = SCREEN_W + 4;
                beep(950, 35);
            }
            continue;
        }

        p.x -= baseSpeed * p.speedMult * worldStep;

        if (!p.scored && (p.x + PIPE_W) < BIRD_X) {
            p.scored = true;
            game.score++;
            beep(1250, 40);
        }

        if (p.x < -PIPE_CAP_W - 4) {
            int other = (i == 0) ? 1 : 0;
            float nextX = max((float)SCREEN_W + 10.0f, game.pipes[other].x + 92.0f);
            configurePipe(i, nextX, true);
        }

        int bx1 = BIRD_X + 2;
        int bx2 = BIRD_X + BIRD_W - 2;
        int by1 = (int)game.birdY + 2;
        int by2 = (int)game.birdY + BIRD_H - 2;

        if (bx2 > p.x && bx1 < p.x + PIPE_W) {
            if (by1 < p.topH || by2 > p.topH + p.gap) {
                triggerGameOver();
                return;
            }
        }
    }

    if (game.coin.active) {
        game.coin.x -= baseSpeed * worldStep;
        if (game.coin.x < -COIN_SIZE) {
            game.coin.active = false;
        } else {
            bool hitX = (BIRD_X + BIRD_W > game.coin.x) && (BIRD_X < game.coin.x + COIN_SIZE);
            bool hitY = (game.birdY + BIRD_H > game.coin.y) && (game.birdY < game.coin.y + COIN_SIZE);
            if (hitX && hitY) {
                game.coin.active = false;
                if (!game.slowMoActive && game.coins < COINS_FOR_SPECIAL) {
                    game.coins++;
                }
                beep(1550, 35);
            }
        }
    }

    if (game.birdY < 0 || game.birdY + BIRD_H >= PLAY_H) {
        triggerGameOver();
    }
}

void setup() {
    setCpuFrequencyMhz(160);
    Serial.begin(115200);
    pinMode(BUZZER_PIN, OUTPUT);
    for (int i = 0; i < 6; i++) {
        pinMode(btns[i].pin, INPUT_PULLUP);
    }

    randomSeed(analogRead(34) + micros());

    tft.init();
    tft.setRotation(1);
    tft.fillScreen(TFT_BLACK);

    canvas.setColorDepth(16);
    canvas.createSprite(SCREEN_W, SCREEN_H);

    rankingInit(game.highScore);
    lastFrameMs = millis();
}

void loop() {
    unsigned long now = millis();
    float dtMs = (float)(now - lastFrameMs);
    if (dtMs < 16.0f) {
        delay(1);
        return;
    }
    if (dtMs > 50.0f) dtMs = 50.0f;
    lastFrameMs = now;

    updateButtons();

    switch (game.state) {
        case STATE_MENU:
            game.groundOffset += 0.8f;
            game.cloudOffset += 0.2f;
            if (btns[B_UP].justPressed || btns[B_DOWN].justPressed) {
                game.menuIndex = (game.menuIndex + 1) % 2;
                beep(600, 25);
            }
            if (btns[B_SPEC].justPressed) {
                if (game.menuIndex == 0) startNewRun();
                else {
                    game.state = STATE_SKINS;
                    beep(750, 30);
                }
            }
            drawMainMenu(canvas, game);
            break;

        case STATE_SKINS:
            game.cloudOffset += 0.2f;
            if (btns[B_LEFT].justPressed) {
                game.selectedSkin = (BirdSkin)((game.selectedSkin + SKIN_COUNT - 1) % SKIN_COUNT);
                beep(650, 25);
            }
            if (btns[B_RIGHT].justPressed) {
                game.selectedSkin = (BirdSkin)((game.selectedSkin + 1) % SKIN_COUNT);
                beep(700, 25);
            }
            if (btns[B_SPEC].justPressed || btns[B_OPT].justPressed) {
                game.state = STATE_MENU;
                beep(800, 35);
            }
            drawSkinsMenu(canvas, game);
            break;

        case STATE_COUNTDOWN: {
            game.groundOffset += 0.8f;
            game.cloudOffset += 0.2f;

            unsigned long elapsed = millis() - game.countdownStartMs;
            int step = elapsed / 700;

            if (step != game.lastCountdownStep) {
                game.lastCountdownStep = step;
                if (step == 0) beep(523, 80);
                else if (step == 1) beep(587, 80);
                else if (step == 2) beep(659, 80);
                else if (step == 3) beep(1046, 150);
            }

            if (elapsed >= 2500) {
                game.state = STATE_PLAYING;
                game.birdVy = -1.6f;
            }

            int hoverY = (PLAY_H / 2 - 6) + (int)(sin(millis() / 150.0f) * 3.0f);
            drawBackground(canvas, game);
            drawBirdPlaceholder(canvas, BIRD_X, hoverY, 0, game.selectedSkin, false);
            drawHUD(canvas, game);
            drawCountdownOverlay(canvas, step);
            break;
        }

        case STATE_PLAYING:
            updatePlaying(dtMs);
            drawBackground(canvas, game);
            drawPipes(canvas, game);
            drawCoin(canvas, game.coin);
            drawBirdPlaceholder(canvas, BIRD_X, (int)game.birdY, game.birdVy, game.selectedSkin, game.slowMoActive);
            drawHUD(canvas, game);
            break;

        case STATE_PAUSED:
            if (btns[B_OPT].justPressed) {
                game.state = STATE_PLAYING;
                beep(700, 30);
            }
            if (btns[B_UP].justPressed || btns[B_DOWN].justPressed) {
                game.pauseIndex = (game.pauseIndex + 1) % 2;
                beep(600, 25);
            }
            if (btns[B_SPEC].justPressed) {
                if (game.pauseIndex == 0) game.state = STATE_PLAYING;
                else game.state = STATE_MENU;
                beep(750, 35);
            }
            drawBackground(canvas, game);
            drawPipes(canvas, game);
            drawCoin(canvas, game.coin);
            drawBirdPlaceholder(canvas, BIRD_X, (int)game.birdY, game.birdVy, game.selectedSkin, game.slowMoActive);
            drawPauseModal(canvas, game);
            break;

        case STATE_DYING: {
            float step = dtMs / 16.666f;
            game.birdVy += 0.35f * step;
            if (game.birdVy > 6.5f) game.birdVy = 6.5f;
            game.birdY += game.birdVy * step;

            bool hitGround = false;
            if (game.birdY + BIRD_H >= PLAY_H) {
                game.birdY = PLAY_H - BIRD_H;
                game.birdVy = 0;
                hitGround = true;
            }

            drawBackground(canvas, game);
            drawPipes(canvas, game);
            drawCoin(canvas, game.coin);
            drawBirdDying(canvas, BIRD_X, (int)game.birdY, game.selectedSkin);
            drawHUD(canvas, game);
            drawImpactFlash(canvas, game.dyingStartMs);

            if (hitGround && (millis() - game.dyingStartMs >= 700)) {
                game.state = STATE_GAME_OVER;
                game.gameOverStartMs = millis();
                rankingRegisterRun(game.score, game.selectedSkin, game.matchCode);
                if (game.score > game.highScore) {
                    game.highScore = game.score;
                    rankingSaveHighScore(game.highScore);
                    beep(1046, 180);
                } else {
                    beep(220, 200);
                }
            }
            break;
        }

        case STATE_GAME_OVER:
            if (millis() - game.gameOverStartMs > 300) {
                if (btns[B_UP].justPressed || btns[B_SPEC].justPressed) {
                    startNewRun();
                } else if (btns[B_OPT].justPressed) {
                    game.state = STATE_MENU;
                    beep(550, 35);
                }
            }
            drawBackground(canvas, game);
            drawPipes(canvas, game);
            drawBirdDying(canvas, BIRD_X, (int)game.birdY, game.selectedSkin);
            drawGameOverModal(canvas, game);
            break;
    }

    canvas.pushSprite(0, 0);
}