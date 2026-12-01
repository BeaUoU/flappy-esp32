#pragma once
#include <Arduino.h>

#define BTN_UP      14
#define BTN_DOWN    27
#define BTN_LEFT    26
#define BTN_RIGHT   33
#define BTN_OPT     32
#define BTN_SPECIAL 13
#define BUZZER_PIN  25

#define SCREEN_W    160
#define SCREEN_H    128
#define GROUND_H    16
#define PLAY_H      (SCREEN_H - GROUND_H)

#define BIRD_X      32
#define BIRD_W      16
#define BIRD_H      12

#define PIPE_W      24
#define PIPE_CAP_W  26
#define PIPE_CAP_H  12
#define MAX_PIPES   2

#define COIN_SIZE   8
#define COINS_FOR_SPECIAL 3
#define SLOWMO_DURATION_MS 5000

#define COL_SKY_MORNING   0x667F
#define COL_SKY_AFTERNOON 0xFC66
#define COL_SKY_NIGHT     0x0865
#define COL_GROUND_TOP    0x5E27
#define COL_GROUND_BASE   0xBC89
#define COL_PIPE_GREEN    0x2E45
#define COL_PIPE_DARK     0x1B83
#define COL_PIPE_SURPRISE 0xE1C4
#define COL_GOLD          0xFEA0
#define COL_SLOWMO        0x2F5E

#define COL_UI_OUTLINE    0x30A2 
#define COL_UI_CREAM_LT   0xFFDC 
#define COL_UI_CREAM      0xF737 
#define COL_UI_CREAM_DK   0xDDF1 
#define COL_UI_TEXT_DARK  0x7A87 
#define COL_UI_WOOD_LT    0xC3C9 
#define COL_UI_WOOD       0x9AC7 
#define COL_UI_WOOD_DK    0x69C4 
#define COL_UI_GOLD_LT    0xFF91 
#define COL_UI_GOLD       0xF5C5 
#define COL_UI_GOLD_DK    0xC3A3 
#define COL_UI_RED_LT     0xFC72 
#define COL_UI_RED        0xE1E9 
#define COL_UI_RED_DK     0x98E5 
#define COL_UI_CYAN_LT    0xA7FF 
#define COL_UI_CYAN_DK    0x04BD 

enum GameState {
    STATE_MENU,
    STATE_SKINS,
    STATE_COUNTDOWN,
    STATE_PLAYING,
    STATE_PAUSED,
    STATE_DYING,
    STATE_GAME_OVER
};

enum DayPhase {
    PHASE_MORNING = 0,
    PHASE_AFTERNOON = 1,
    PHASE_NIGHT = 2
};

enum BirdSkin {
    SKIN_CLASSIC = 0,
    SKIN_CYBER = 1,
    SKIN_PHANTOM = 2,
    SKIN_COUNT = 3
};

struct Pipe {
    float x;
    int topH;
    int gap;
    bool scored;
    bool isSurprise;
    bool warningActive;
    unsigned long warningStartMs;
    float speedMult;
};

struct Coin {
    float x;
    float y;
    bool active;
};

struct GameData {
    GameState state = STATE_MENU;
    int menuIndex = 0;
    int pauseIndex = 0;
    BirdSkin selectedSkin = SKIN_CLASSIC;
    DayPhase dayPhase = PHASE_MORNING;
    DayPhase nextPhase = PHASE_AFTERNOON;
    uint8_t phaseBlend = 0;
    float phaseTimerMs = 0.0f;

    float birdY = 50.0f;
    float birdVy = 0.0f;

    Pipe pipes[MAX_PIPES];
    Coin coin;

    int score = 0;
    int highScore = 0;
    int coins = 0;

    bool slowMoActive = false;
    unsigned long slowMoStartMs = 0;
    float timeScale = 1.0f;

    float groundOffset = 0.0f;
    float cloudOffset = 0.0f;

    unsigned long countdownStartMs = 0;
    int lastCountdownStep = -1;

    unsigned long dyingStartMs = 0;
    unsigned long gameOverStartMs = 0;
    char matchCode[6] = "";
};