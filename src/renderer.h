#pragma once
#include <TFT_eSPI.h>
#include "config.h"
#include "cenario_sprites.h"
#include "game_sprites.h"

#define GAME_TRANSPARENT_COLOR 0x07E0

inline uint16_t getSkyColor(DayPhase phase) {
    if (phase == PHASE_AFTERNOON) return COL_SKY_AFTERNOON;
    if (phase == PHASE_NIGHT) return COL_SKY_NIGHT;
    return COL_SKY_MORNING;
}

inline const char* getSkinName(BirdSkin skin) {
    if (skin == SKIN_CYBER) return "CYBER";
    if (skin == SKIN_PHANTOM) return "PHANTOM";
    return "CLASSICO";
}

inline uint16_t lerp565(uint16_t c1, uint16_t c2, uint8_t t) {
    if (t == 0) return c1;
    if (t == 255) return c2;
    uint16_t inv = 256 - t;
    uint16_t r = (((c1 >> 11) & 0x1F) * inv + ((c2 >> 11) & 0x1F) * t) >> 8;
    uint16_t g = (((c1 >> 5)  & 0x3F) * inv + ((c2 >> 5)  & 0x3F) * t) >> 8;
    uint16_t b = (( c1        & 0x1F) * inv + ( c2        & 0x1F) * t) >> 8;
    return (r << 11) | (g << 5) | b;
}

inline void drawSprite(
    TFT_eSprite &canvas,
    const uint16_t* data,
    int x0, int y0, int w, int h,
    bool flipY = false,
    int scale = 1,
    int maxY = SCREEN_H,
    bool tintMode = false,
    uint16_t tintColor = TFT_WHITE
) {
    for (int y = 0; y < h; y++) {
        int srcY = flipY ? (h - 1 - y) : y;
        int row = srcY * w;
        for (int x = 0; x < w; x++) {
            uint16_t c = pgm_read_word(&data[row + x]);
            if (c == GAME_TRANSPARENT_COLOR) continue;
            if (tintMode) c = tintColor;

            if (scale == 1) {
                int dx = x0 + x;
                int dy = y0 + y;
                if (dx >= 0 && dx < SCREEN_W && dy >= 0 && dy < maxY) {
                    canvas.drawPixel(dx, dy, c);
                }
            } else {
                int dx = x0 + x * scale;
                int dy = y0 + y * scale;
                if (dx + scale > 0 && dx < SCREEN_W && dy + scale > 0 && dy < maxY) {
                    canvas.fillRect(dx, dy, scale, scale, c);
                }
            }
        }
    }
}

inline void drawTextOutlined(
    TFT_eSprite &canvas,
    const String &txt,
    int x, int y,
    uint8_t font,
    uint8_t datum,
    uint16_t fg,
    uint16_t outline = COL_UI_OUTLINE,
    bool dropShadow = false
) {
    canvas.setTextDatum(datum);
    canvas.setTextColor(outline);
    if (dropShadow) {
        canvas.drawString(txt, x + 1, y + 2, font);
        canvas.drawString(txt, x,     y + 2, font);
    }
    canvas.drawString(txt, x - 1, y,     font);
    canvas.drawString(txt, x + 1, y,     font);
    canvas.drawString(txt, x,     y - 1, font);
    canvas.drawString(txt, x,     y + 1, font);
    canvas.setTextColor(fg);
    canvas.drawString(txt, x,     y,     font);
}

inline void drawPixelBox(
    TFT_eSprite &canvas,
    int x, int y, int w, int h,
    uint16_t fill, uint16_t topLight, uint16_t botShadow, uint16_t border = COL_UI_OUTLINE
) {
    canvas.fillRect(x + 1, y + 1, w - 2, h - 2, fill);
    canvas.drawFastHLine(x + 1, y + 1, w - 2, topLight);
    canvas.drawFastHLine(x + 1, y + h - 2, w - 2, botShadow);
    if (h >= 8) {
        canvas.drawFastHLine(x + 1, y + h - 3, w - 2, botShadow);
    }
    canvas.drawFastHLine(x + 1, y, w - 2, border);
    canvas.drawFastHLine(x + 1, y + h - 1, w - 2, border);
    canvas.drawFastVLine(x, y + 1, h - 2, border);
    canvas.drawFastVLine(x + w - 1, y + 1, h - 2, border);
}

inline void drawRetroPanel(TFT_eSprite &canvas, int x, int y, int w, int h) {
    canvas.fillRect(x + 2, y + h, w - 2, 2, COL_UI_OUTLINE);
    drawPixelBox(canvas, x, y, w, h, COL_UI_WOOD, COL_UI_WOOD_LT, COL_UI_WOOD_DK);
    drawPixelBox(canvas, x + 3, y + 3, w - 6, h - 6, COL_UI_CREAM, COL_UI_CREAM_LT, COL_UI_CREAM_DK);
}

inline void drawRetroButton(TFT_eSprite &canvas, int x, int y, int w, int h, const char* label, bool selected) {
    if (selected) {
        drawPixelBox(canvas, x, y, w, h, COL_UI_GOLD, COL_UI_GOLD_LT, COL_UI_GOLD_DK);
        canvas.setTextDatum(MC_DATUM);
        canvas.setTextColor(COL_UI_OUTLINE);
        canvas.drawString(label, x + w / 2, y + h / 2, 1);

        int bounce = ((millis() / 220) % 2);
        int ax = x - 8 + bounce;
        int ay = y + h / 2;
        canvas.fillTriangle(ax, ay - 4, ax, ay + 4, ax + 5, ay, COL_UI_OUTLINE);
        canvas.fillTriangle(ax + 1, ay - 2, ax + 1, ay + 2, ax + 4, ay, COL_UI_GOLD_LT);
    } else {
        drawPixelBox(canvas, x, y, w, h, COL_UI_WOOD, COL_UI_WOOD_LT, COL_UI_WOOD_DK);
        canvas.setTextDatum(MC_DATUM);
        canvas.setTextColor(COL_UI_OUTLINE);
        canvas.drawString(label, x + w / 2, y + h / 2 + 1, 1);
        canvas.setTextColor(COL_UI_CREAM_LT);
        canvas.drawString(label, x + w / 2, y + h / 2, 1);
    }
}

inline void drawMiniCrown(TFT_eSprite &canvas, int x, int y) {
    canvas.fillRect(x, y + 1, 7, 4, COL_UI_OUTLINE);
    canvas.drawPixel(x + 1, y + 1, COL_UI_GOLD_LT);
    canvas.drawPixel(x + 3, y,     COL_UI_OUTLINE);
    canvas.drawPixel(x + 3, y + 1, COL_UI_GOLD_LT);
    canvas.drawPixel(x + 5, y + 1, COL_UI_GOLD_LT);
    canvas.drawFastHLine(x + 1, y + 2, 5, COL_UI_GOLD);
    canvas.drawFastHLine(x + 1, y + 3, 5, COL_UI_GOLD_DK);
}

inline void drawMiniArrow(TFT_eSprite &canvas, int x, int y, bool right) {
    if (right) {
        canvas.fillTriangle(x, y - 5, x, y + 5, x + 6, y, COL_UI_OUTLINE);
        canvas.fillTriangle(x + 1, y - 3, x + 1, y + 3, x + 4, y, COL_UI_GOLD_LT);
    } else {
        canvas.fillTriangle(x + 6, y - 5, x + 6, y + 5, x, y, COL_UI_OUTLINE);
        canvas.fillTriangle(x + 5, y - 3, x + 5, y + 3, x + 2, y, COL_UI_GOLD_LT);
    }
}

inline void drawParallaxLayer(TFT_eSprite &canvas, const uint16_t* spriteA, const uint16_t* spriteB, uint8_t blend, int y0, int w, int h, float scrollX, float speed) {
    int offset = ((int)(scrollX * speed)) % w;
    if (offset < 0) offset += w;

    for (int y = 0; y < h; y++) {
        int row = y * w;
        for (int x = 0; x < SCREEN_W; x++) {
            int sx = (x + offset) % w;
            uint16_t c1 = pgm_read_word(&spriteA[row + sx]);
            if (c1 == TRANSPARENT_COLOR) continue;

            uint16_t color = c1;
            if (blend > 0) {
                uint16_t c2 = pgm_read_word(&spriteB[row + sx]);
                if (c2 != TRANSPARENT_COLOR) {
                    color = lerp565(c1, c2, blend);
                }
            }
            canvas.drawPixel(x, y0 + y, color);
        }
    }
}

inline void drawBackground(TFT_eSprite &canvas, const GameData &g) {
    uint16_t skyA = getSkyColor(g.dayPhase);
    uint16_t skyB = getSkyColor((DayPhase)g.nextPhase);
    uint16_t sky = lerp565(skyA, skyB, g.phaseBlend);
    canvas.fillSprite(sky);

    const int CLOUD_SPAN = SCREEN_W + 40;
    int ox = ((int)g.cloudOffset) % CLOUD_SPAN;
    if (ox < 0) ox += CLOUD_SPAN;

    bool showStars = (g.dayPhase == PHASE_NIGHT) || (g.nextPhase == PHASE_NIGHT && g.phaseBlend > 0);
    if (showStars) {
        uint8_t starAlpha = (g.dayPhase == PHASE_NIGHT) ? (255 - g.phaseBlend) : g.phaseBlend;
        uint16_t starCol = lerp565(sky, TFT_WHITE, starAlpha);
        int sox = ((int)g.cloudOffset) % SCREEN_W;
        if (sox < 0) sox += SCREEN_W;
        for (int i = 0; i < 12; i++) {
            int sx = (i * 29 - sox + SCREEN_W) % SCREEN_W;
            int sy = 14 + (i * 19) % 65;
            canvas.drawPixel(sx, sy, starCol);
        }
    }

    bool showClouds = (g.dayPhase != PHASE_NIGHT) || (g.nextPhase != PHASE_NIGHT && g.phaseBlend > 0);
    if (showClouds) {
        uint16_t colA = (g.dayPhase == PHASE_NIGHT) ? sky : (g.dayPhase == PHASE_AFTERNOON ? 0xFED7 : TFT_WHITE);
        uint16_t colB = (g.nextPhase == PHASE_NIGHT) ? sky : (g.nextPhase == PHASE_AFTERNOON ? 0xFED7 : TFT_WHITE);
        uint16_t cloudCol = lerp565(colA, colB, g.phaseBlend);

        for (int i = 0; i < 3; i++) {
            int cx = (i * 66 - ox + CLOUD_SPAN) % CLOUD_SPAN - 30;
            int cy = 18 + (i % 2) * 16;
            canvas.fillRoundRect(cx, cy, 26, 9, 4, cloudCol);
            canvas.fillRoundRect(cx + 6, cy - 4, 14, 8, 4, cloudCol);
        }
    }

    int idxA = (g.dayPhase == PHASE_AFTERNOON) ? 1 : (g.dayPhase == PHASE_NIGHT) ? 2 : 0;
    int idxB = (g.nextPhase == PHASE_AFTERNOON) ? 1 : (g.nextPhase == PHASE_NIGHT) ? 2 : 0;

    drawParallaxLayer(canvas, montanhas_frames[idxA], montanhas_frames[idxB], g.phaseBlend, MONTANHAS_Y, MONTANHAS_W, MONTANHAS_H, g.groundOffset, 0.15f);
    drawParallaxLayer(canvas, cidade_fundo_frames[idxA], cidade_fundo_frames[idxB], g.phaseBlend, CIDADE_FUNDO_Y, CIDADE_FUNDO_W, CIDADE_FUNDO_H, g.groundOffset, 0.35f);
    drawParallaxLayer(canvas, cidade_dia_frames[idxA], cidade_dia_frames[idxB], g.phaseBlend, CIDADE_DIA_Y, CIDADE_DIA_W, CIDADE_DIA_H, g.groundOffset, 0.60f);
    drawParallaxLayer(canvas, chao_frames[idxA], chao_frames[idxB], g.phaseBlend, CHAO_Y, CHAO_W, CHAO_H, g.groundOffset, 1.00f);
}

inline void drawBirdPlaceholder(TFT_eSprite &canvas, int x, int y, float vy, BirdSkin skin, bool slowMo) {
    int skinIdx = (int)skin;
    if (skinIdx < 0 || skinIdx >= SKIN_COUNT) skinIdx = 0;

    // Usa apenas os 3 frames de voo (0, 1, 2); o frame 3 e exclusivo da morte
    static const int flapCycle[4] = {0, 1, 2, 1};
    int frame;
    if (vy < -0.5f) {
        frame = flapCycle[(millis() / 70) % 4];
    } else if (vy > 1.8f) {
        frame = 1;
    } else {
        frame = flapCycle[(millis() / 110) % 4];
    }

    if (slowMo) {
        drawSprite(canvas, bird_sprites[skinIdx][frame], x - 6, y, BIRD_W, BIRD_H, false, 1, PLAY_H, true, COL_UI_CYAN_DK);
        drawSprite(canvas, bird_sprites[skinIdx][frame], x - 3, y, BIRD_W, BIRD_H, false, 1, PLAY_H, true, COL_SLOWMO);
    }

    drawSprite(canvas, bird_sprites[skinIdx][frame], x, y, BIRD_W, BIRD_H, false, 1, PLAY_H);
}

inline void drawBirdDying(TFT_eSprite &canvas, int x, int y, BirdSkin skin) {
    int skinIdx = (int)skin;
    if (skinIdx < 0 || skinIdx >= SKIN_COUNT) skinIdx = 0;
    bool flash = ((millis() / 70) % 2 == 0);
    drawSprite(canvas, bird_sprites[skinIdx][3], x, y, BIRD_W, BIRD_H, false, 1, PLAY_H, flash, COL_UI_CREAM_LT);
}

inline void drawPipes(TFT_eSprite &canvas, const GameData &g) {
    for (int i = 0; i < MAX_PIPES; i++) {
        const Pipe &p = g.pipes[i];

        if (p.warningActive) {
            int wy = p.topH + (p.gap / 2) - 9;
            if (wy < 18) wy = 18;
            if (wy > PLAY_H - 20) wy = PLAY_H - 20;
            bool blink = ((millis() / 80) % 2 == 0);
            uint16_t bg = blink ? COL_UI_RED : COL_UI_GOLD;
            uint16_t lt = blink ? COL_UI_RED_LT : COL_UI_GOLD_LT;
            uint16_t dk = blink ? COL_UI_RED_DK : COL_UI_GOLD_DK;
            drawPixelBox(canvas, SCREEN_W - 18, wy, 15, 17, bg, lt, dk);
            drawTextOutlined(canvas, "!", SCREEN_W - 11, wy + 8, 2, MC_DATUM, COL_UI_CREAM_LT);
            continue;
        }

        int px = (int)p.x;
        int typeIdx = p.isSurprise ? 1 : 0;

        int topBodyEnd = p.topH - CANO_BOCA_H;
        for (int y = 0; y < topBodyEnd; y += CANO_CORPO_H) {
            int maxRow = (y + CANO_CORPO_H > topBodyEnd) ? topBodyEnd : (y + CANO_CORPO_H);
            drawSprite(canvas, cano_corpo_sprites[typeIdx], px, y, CANO_CORPO_W, CANO_CORPO_H, false, 1, maxRow);
        }
        drawSprite(canvas, cano_boca_sprites[typeIdx], px - 1, topBodyEnd, CANO_BOCA_W, CANO_BOCA_H, true, 1, PLAY_H);

        int botY = p.topH + p.gap;
        if (botY < PLAY_H) {
            drawSprite(canvas, cano_boca_sprites[typeIdx], px - 1, botY, CANO_BOCA_W, CANO_BOCA_H, false, 1, PLAY_H);
            for (int y = botY + CANO_BOCA_H; y < PLAY_H; y += CANO_CORPO_H) {
                drawSprite(canvas, cano_corpo_sprites[typeIdx], px, y, CANO_CORPO_W, CANO_CORPO_H, false, 1, PLAY_H);
            }
        }
    }
}

inline void drawCoin(TFT_eSprite &canvas, const Coin &c) {
    if (!c.active) return;
    int cx = (int)c.x;
    int cy = (int)c.y;
    canvas.fillCircle(cx + 4, cy + 4, 4, COL_UI_OUTLINE);
    canvas.fillCircle(cx + 4, cy + 4, 3, COL_UI_GOLD);
    canvas.drawPixel(cx + 3, cy + 2, COL_UI_GOLD_LT);
    canvas.drawFastVLine(cx + 4, cy + 2, 4, COL_UI_CREAM_LT);
}

inline void drawHUD(TFT_eSprite &canvas, const GameData &g) {
    drawTextOutlined(canvas, String(g.score), SCREEN_W / 2, 4, 2, TC_DATUM, COL_UI_CREAM_LT, COL_UI_OUTLINE, true);

    int ix = 4, iy = 5;
    bool ready = (!g.slowMoActive && g.coins >= COINS_FOR_SPECIAL);
    bool pulse = ((millis() / 160) % 2 == 0);
    uint16_t badgeCol = g.slowMoActive ? COL_SLOWMO : (ready ? (pulse ? COL_UI_CYAN_LT : COL_SLOWMO) : COL_UI_GOLD);
    uint16_t badgeLt  = g.slowMoActive ? COL_UI_CYAN_LT : (ready ? TFT_WHITE : COL_UI_GOLD_LT);
    uint16_t badgeDk  = g.slowMoActive ? COL_UI_CYAN_DK : (ready ? COL_UI_CYAN_DK : COL_UI_GOLD_DK);
    drawPixelBox(canvas, ix, iy, 10, 10, badgeCol, badgeLt, badgeDk);
    canvas.drawFastHLine(ix + 3, iy + 2, 4, COL_UI_OUTLINE);
    canvas.drawFastHLine(ix + 3, iy + 7, 4, COL_UI_OUTLINE);
    canvas.drawPixel(ix + 4, iy + 3, COL_UI_OUTLINE);
    canvas.drawPixel(ix + 5, iy + 3, COL_UI_OUTLINE);
    canvas.drawPixel(ix + 4, iy + 4, COL_UI_OUTLINE);
    canvas.drawPixel(ix + 5, iy + 5, COL_UI_OUTLINE);
    canvas.drawPixel(ix + 4, iy + 6, COL_UI_OUTLINE);
    canvas.drawPixel(ix + 5, iy + 6, COL_UI_OUTLINE);

    int barX = 15, barY = 6, barW = 41, barH = 8;
    int statusY = barY + 13; // Mais espaco abaixo da barra e do icone
    drawPixelBox(canvas, barX, barY, barW, barH, COL_UI_WOOD_DK, COL_UI_OUTLINE, COL_UI_WOOD);

    int innerX = barX + 1;
    int innerY = barY + 1;
    int innerW = barW - 2;
    int innerH = barH - 2;

    if (g.slowMoActive) {
        unsigned long elapsed = millis() - g.slowMoStartMs;
        float ratio = 1.0f - (float)elapsed / (float)SLOWMO_DURATION_MS;
        if (ratio < 0) ratio = 0;
        int fillW = (int)(innerW * ratio);
        if (fillW > 0) {
            canvas.fillRect(innerX, innerY, fillW, innerH, COL_SLOWMO);
            canvas.drawFastHLine(innerX, innerY, fillW, COL_UI_CYAN_LT);
            canvas.drawFastHLine(innerX, innerY + innerH - 1, fillW, COL_UI_CYAN_DK);
        }
        uint16_t frameCol = pulse ? COL_SLOWMO : COL_UI_CYAN_DK;
        canvas.drawRect(0, 0, SCREEN_W, SCREEN_H, frameCol);
        canvas.drawRect(1, 1, SCREEN_W - 2, SCREEN_H - 2, frameCol);

        drawTextOutlined(canvas, "SLOW!", ix, statusY, 1, TL_DATUM, COL_UI_CYAN_LT);
    } else {
        float ratio = (float)g.coins / (float)COINS_FOR_SPECIAL;
        if (ratio > 1.0f) ratio = 1.0f;
        int fillW = (int)(innerW * ratio);
        if (fillW > 0) {
            uint16_t fMain = ready ? (pulse ? COL_UI_CYAN_LT : COL_SLOWMO) : COL_UI_GOLD;
            uint16_t fLt   = ready ? TFT_WHITE : COL_UI_GOLD_LT;
            uint16_t fDk   = ready ? COL_UI_CYAN_DK : COL_UI_GOLD_DK;
            canvas.fillRect(innerX, innerY, fillW, innerH, fMain);
            canvas.drawFastHLine(innerX, innerY, fillW, fLt);
            canvas.drawFastHLine(innerX, innerY + innerH - 1, fillW, fDk);
        }
        for (int s = 1; s < COINS_FOR_SPECIAL; s++) {
            int dx = innerX + (innerW * s) / COINS_FOR_SPECIAL;
            canvas.drawFastVLine(dx, innerY, innerH, COL_UI_OUTLINE);
        }

        if (ready) {
            drawTextOutlined(canvas, "PRONTO!", ix, statusY, 1, TL_DATUM, pulse ? COL_UI_CYAN_LT : COL_UI_GOLD_LT);
        } else {
            drawTextOutlined(canvas, String(g.coins) + "/" + String(COINS_FOR_SPECIAL), ix, statusY, 1, TL_DATUM, COL_UI_CREAM_LT);
        }
    }
}

inline void drawMainMenu(TFT_eSprite &canvas, const GameData &g) {
    drawBackground(canvas, g);

    int logoX = (SCREEN_W - LOGO_W) / 2;
    int logoY = 5;
    drawSprite(canvas, logo_sprite, logoX, logoY, LOGO_W, LOGO_H);

    int birdBaseY = logoY + LOGO_H + 5;
    if (birdBaseY < 36) birdBaseY = 36;
    if (birdBaseY > 44) birdBaseY = 44;
    int floatY = birdBaseY + (int)(sin(millis() / 220.0f) * 3.0f);
    drawBirdPlaceholder(canvas, SCREEN_W / 2 - (BIRD_W / 2), floatY, 0.0f, g.selectedSkin, false);

    const char* items[2] = {"JOGAR", "SKINS"};
    for (int i = 0; i < 2; i++) {
        int y = 60 + i * 19;
        drawRetroButton(canvas, 44, y, 72, 16, items[i], g.menuIndex == i);
    }

    String rec = "RECORDE: " + String(g.highScore);
    int totalW = 9 + rec.length() * 6;
    int startX = (SCREEN_W - totalW) / 2;
    drawMiniCrown(canvas, startX, PLAY_H - 10);
    drawTextOutlined(canvas, rec, startX + 9, PLAY_H - 4, 1, BL_DATUM, COL_UI_GOLD_LT);
}

inline void drawSkinsMenu(TFT_eSprite &canvas, const GameData &g) {
    drawBackground(canvas, g);
    drawRetroPanel(canvas, 10, 8, 140, 98);

    drawTextOutlined(canvas, "ESCOLHER SKIN", SCREEN_W / 2, 15, 1, TC_DATUM, COL_UI_GOLD_LT);

    int boxX = 52, boxY = 27, boxW = 56, boxH = 38;
    drawPixelBox(canvas, boxX, boxY, boxW, boxH, COL_SKY_MORNING, COL_UI_CREAM_LT, COL_UI_WOOD_DK);

    static const int flapCycle[4] = {0, 1, 2, 1};
    int skinIdx = (int)g.selectedSkin;
    int frame = flapCycle[(millis() / 120) % 4];
    int bob = (int)(sin(millis() / 200.0f) * 2.0f);
    drawSprite(canvas, bird_sprites[skinIdx][frame], boxX + (boxW - BIRD_W * 2) / 2, boxY + 7 + bob, BIRD_W, BIRD_H, false, 2);

    int shift = ((millis() / 260) % 2);
    drawMiniArrow(canvas, boxX - 14 - shift, boxY + boxH / 2, false);
    drawMiniArrow(canvas, boxX + boxW + 8 + shift, boxY + boxH / 2, true);

    drawPixelBox(canvas, 44, 69, 72, 13, COL_UI_WOOD, COL_UI_WOOD_LT, COL_UI_WOOD_DK);
    canvas.setTextDatum(MC_DATUM);
    canvas.setTextColor(COL_UI_CREAM_LT);
    canvas.drawString(getSkinName(g.selectedSkin), SCREEN_W / 2, 75, 1);

    for (int i = 0; i < SKIN_COUNT; i++) {
        int dx = (SCREEN_W / 2) - 10 + i * 10;
        uint16_t col = (i == skinIdx) ? COL_UI_GOLD : COL_UI_CREAM_DK;
        canvas.fillCircle(dx, 87, 2, COL_UI_OUTLINE);
        canvas.drawPixel(dx, 87, col);
    }

    canvas.setTextDatum(MC_DATUM);
    canvas.setTextColor(COL_UI_TEXT_DARK);
    canvas.drawString("SPEC:OK  OPT:VOLTAR", SCREEN_W / 2, 96, 1);
}

inline void drawPauseModal(TFT_eSprite &canvas, const GameData &g) {
    drawRetroPanel(canvas, 22, 18, 116, 84);

    drawTextOutlined(canvas, "PAUSADO", SCREEN_W / 2, 26, 2, TC_DATUM, COL_UI_GOLD_LT);

    const char* items[2] = {"CONTINUAR", "MENU"};
    for (int i = 0; i < 2; i++) {
        int y = 52 + i * 20;
        drawRetroButton(canvas, 38, y, 84, 16, items[i], g.pauseIndex == i);
    }
}

inline void drawGameOverModal(TFT_eSprite &canvas, const GameData &g) {
    drawRetroPanel(canvas, 8, 4, 144, 104);
    drawPixelBox(canvas, 16, 10, 128, 17, COL_UI_RED, COL_UI_RED_LT, COL_UI_RED_DK);
    drawTextOutlined(canvas, "GAME OVER", SCREEN_W / 2, 18, 2, MC_DATUM, COL_UI_CREAM_LT);
    drawPixelBox(canvas, 16, 30, 128, 35, COL_UI_CREAM_LT, TFT_WHITE, COL_UI_CREAM_DK, COL_UI_WOOD);

    canvas.setTextDatum(ML_DATUM);
    canvas.setTextColor(COL_UI_TEXT_DARK);
    canvas.drawString("PONTOS",  24, 38, 1);
    canvas.drawString("RECORDE", 24, 55, 1);

    drawTextOutlined(canvas, String(g.score), 136, 38, 2, MR_DATUM, COL_UI_CREAM_LT);

    bool isNewRecord = (g.score > 0 && g.score >= g.highScore);
    if (isNewRecord) {
        drawMiniCrown(canvas, 92, 52);
    }
    drawTextOutlined(canvas, String(g.highScore), 136, 55, 2, MR_DATUM, COL_UI_GOLD_LT);

    if (g.matchCode[0] != '\0') {
        drawPixelBox(canvas, 16, 68, 128, 18, COL_UI_WOOD, COL_UI_WOOD_LT, COL_UI_WOOD_DK);
        drawTextOutlined(canvas, "COD: " + String(g.matchCode), SCREEN_W / 2, 77, 2, MC_DATUM, COL_UI_GOLD_LT);
    } else {
        drawPixelBox(canvas, 16, 68, 128, 18, COL_UI_CREAM_DK, COL_UI_CREAM, COL_UI_WOOD);
        canvas.setTextDatum(MC_DATUM);
        canvas.setTextColor(COL_UI_TEXT_DARK);
        canvas.drawString("1+ PT P/ CODIGO", SCREEN_W / 2, 77, 1);
    }

    canvas.setTextDatum(MC_DATUM);
    canvas.setTextColor(COL_UI_TEXT_DARK);
    canvas.drawString("SPEC:JOGAR  OPT:MENU", SCREEN_W / 2, 95, 1);
}

inline void drawCountdownOverlay(TFT_eSprite &canvas, int step) {
    const char* text = "3";
    uint16_t col = COL_UI_CREAM_LT;

    if (step == 0) {
        text = "3";
        col = COL_UI_RED_LT;
    } else if (step == 1) {
        text = "2";
        col = COL_UI_GOLD_LT;
    } else if (step == 2) {
        text = "1";
        col = COL_UI_CYAN_LT;
    } else {
        text = "VAI!";
        col = COL_UI_GOLD;
    }

    drawTextOutlined(canvas, text, SCREEN_W / 2, PLAY_H / 2, 4, MC_DATUM, col, COL_UI_OUTLINE, true);
}

inline void drawImpactFlash(TFT_eSprite &canvas, unsigned long dyingStartMs) {
    if (millis() - dyingStartMs < 90) {
        canvas.fillSprite(COL_UI_CREAM_LT);
    }
}