#pragma once
#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <Preferences.h>
#include "config.h"
#include "cenario_sprites.h"
#include "game_sprites.h"

#ifndef GAME_TRANSPARENT_COLOR
#define GAME_TRANSPARENT_COLOR 0x07E0
#endif

#define RANK_AP_SSID     "Flappy-ESP32"
#define RANK_AP_PASS     "flappy123"   
#define RANK_AP_CHANNEL  1
#define RANK_AP_MAX_CONN 8

#define RANK_MAX_ENTRIES 10
#define RANK_MAX_PENDING 12

struct RankEntry {
    char name[13];
    int score;
    uint8_t skin;
};

struct PendingRun {
    char code[5];
    int score;
    uint8_t skin;
    bool used;
};

static WebServer rankServer(80);
static DNSServer rankDns;
static Preferences rankPrefs;
static SemaphoreHandle_t rankMutex = nullptr;

static RankEntry rankBoard[RANK_MAX_ENTRIES];
static int rankCount = 0;

static PendingRun pendingRuns[RANK_MAX_PENDING];
static int pendingWriteIdx = 0;

static const char RANKING_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="pt-BR">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0">
<title>Flappy ESP32 - Ranking</title>
<style>
  * { box-sizing: border-box; margin: 0; padding: 0; }
  html, body { height: 100%; }
  body {
    background: #63CFFF;
    font-family: "Courier New", monospace;
    color: #311616;
    padding: 16px 12px 60px;
    min-height: 100vh;
    display: flex;
    flex-direction: column;
    align-items: center;
    overflow-x: hidden;
  }
  #bg {
    position: fixed;
    inset: 0;
    width: 100%;
    height: 100%;
    z-index: 0;
    image-rendering: pixelated;
    image-rendering: crisp-edges;
    cursor: pointer;
  }
  .wrap {
    position: relative;
    z-index: 1;
    width: 100%;
    max-width: 420px;
    pointer-events: none;
  }
  .wrap > * { pointer-events: auto; }
  .header {
    text-align: center;
    margin-bottom: 12px;
    display: flex;
    flex-direction: column;
    align-items: center;
    gap: 6px;
  }
  #logoCv {
    display: none;
    width: 240px;
    max-width: 82%;
    height: auto;
    image-rendering: pixelated;
    image-rendering: crisp-edges;
    filter: drop-shadow(0 4px 0 rgba(49, 22, 22, 0.45));
  }
  #logoFallback {
    background: #9C5A3C;
    border: 3px solid #311616;
    border-radius: 10px;
    padding: 8px 18px;
    color: #FFF08A;
    font-size: 24px;
    letter-spacing: 2px;
    text-shadow: 2px 2px 0 #311616;
    box-shadow: 0 4px 0 #311616;
  }
  .sub {
    display: inline-block;
    background: #9C5A3C;
    color: #FFF8E7;
    border: 2px solid #311616;
    border-radius: 6px;
    padding: 3px 10px;
    font-size: 11px;
    font-weight: bold;
    letter-spacing: 1px;
    box-shadow: 0 2px 0 #311616;
  }
  .panel {
    background: rgba(156, 90, 60, 0.94);
    border: 3px solid #311616;
    border-radius: 10px;
    padding: 6px;
    box-shadow: 0 4px 0 #311616;
    margin-bottom: 14px;
  }
  .card {
    background: rgba(244, 228, 188, 0.95);
    border: 2px solid #311616;
    border-radius: 6px;
    padding: 14px 12px;
    box-shadow: inset 0 2px 0 #FFF8E7, inset 0 -2px 0 #D9BE8A;
  }
  h2 {
    font-size: 15px;
    color: #7A5238;
    margin-bottom: 10px;
    text-transform: uppercase;
    letter-spacing: 1px;
    border-bottom: 2px dashed #D9BE8A;
    padding-bottom: 6px;
  }
  .row { display: flex; gap: 8px; margin-bottom: 10px; }
  .field { flex: 1; display: flex; flex-direction: column; gap: 4px; }
  .field.small { flex: 0 0 108px; }
  label { font-size: 11px; font-weight: bold; color: #7A5238; }
  input {
    width: 100%;
    padding: 10px 8px;
    font-family: inherit;
    font-size: 15px;
    font-weight: bold;
    color: #311616;
    background: #FFF8E7;
    border: 2px solid #311616;
    border-radius: 6px;
    outline: none;
    text-transform: uppercase;
  }
  input:focus { border-color: #C47418; background: #FFFFFF; }
  button {
    width: 100%;
    padding: 11px;
    font-family: inherit;
    font-size: 15px;
    font-weight: bold;
    color: #311616;
    background: #F5B82E;
    border: 2px solid #311616;
    border-radius: 6px;
    box-shadow: 0 3px 0 #311616, inset 0 2px 0 #FFF08A, inset 0 -2px 0 #C47418;
    cursor: pointer;
    text-transform: uppercase;
  }
  button:active { transform: translateY(2px); box-shadow: 0 1px 0 #311616; }
  .msg {
    margin-top: 10px;
    padding: 8px 10px;
    border-radius: 6px;
    font-size: 12px;
    font-weight: bold;
    display: none;
    border: 2px solid #311616;
  }
  .msg.ok { display: block; background: #C8F7C5; color: #1E5631; }
  .msg.err { display: block; background: #FFD1D6; color: #9E1F2E; }
  table { width: 100%; border-collapse: collapse; font-size: 14px; }
  th {
    text-align: left;
    font-size: 11px;
    color: #7A5238;
    padding: 4px 6px 8px;
    border-bottom: 2px solid #D9BE8A;
  }
  td {
    padding: 8px 6px;
    border-bottom: 1px solid #D9BE8A;
    font-weight: bold;
  }
  tr:last-child td { border-bottom: none; }
  .pos { width: 34px; text-align: center; }
  .pts { text-align: right; color: #9E1F2E; font-size: 16px; }
  .badge {
    display: inline-block;
    font-size: 10px;
    padding: 2px 5px;
    border-radius: 4px;
    border: 1px solid #311616;
    background: #FFF8E7;
    color: #7A5238;
    margin-left: 4px;
    vertical-align: middle;
  }
  .b-cyber { background: #A6FCFF; color: #005B8F; }
  .b-phantom { background: #E4C9FF; color: #4A1E78; }
  .p1 { color: #C47418; }
  .empty { text-align: center; color: #7A5238; padding: 14px 0; font-size: 13px; }
 @media (min-width: 760px) {
    body { justify-content: center; padding: 24px 16px 64px; }
    .wrap { max-width: 440px; }
    #logoCv { width: 280px; height: auto; }
  }
</style>
</head>
<body>
<canvas id="bg" title="Clique no ceu para trocar a skin"></canvas>

<div class="wrap">
  <div class="header">
    <canvas id="logoCv"></canvas>
    <h1 id="logoFallback">FLAPPY ESP32</h1>
    <div class="sub">PLACAR OFICIAL DO CONSOLE</div>
  </div>

  <div class="panel">
    <div class="card">
      <h2>Registrar Partida</h2>
      <form id="claimForm">
        <div class="row">
          <div class="field small">
            <label for="code">CODIGO</label>
            <input id="code" maxlength="4" placeholder="K7P2" autocomplete="off" required>
          </div>
          <div class="field">
            <label for="nick">NICKNAME</label>
            <input id="nick" maxlength="12" placeholder="SEU NOME" autocomplete="off" required>
          </div>
        </div>
        <button type="submit">SALVAR NO RANKING</button>
      </form>
      <div id="msg" class="msg"></div>
    </div>
  </div>

  <div class="panel">
    <div class="card">
      <h2>Top 10 Jogadores</h2>
      <table>
        <thead>
          <tr><th class="pos">#</th><th>JOGADOR</th><th class="pts">PTS</th></tr>
        </thead>
        <tbody id="rankBody">
          <tr><td colspan="3" class="empty">Carregando...</td></tr>
        </tbody>
      </table>
    </div>
  </div>
</div>

<script>
const skins = [
  { label: "CLASSICO", cls: "" },
  { label: "CYBER", cls: "b-cyber" },
  { label: "PHANTOM", cls: "b-phantom" }
];

let activeBgSkin = 0;
let userPickedSkin = false;

function esc(s) {
  return s.replace(/[&<>"']/g, c => ({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c]));
}

async function loadRanking() {
  try {
    const r = await fetch("/api/ranking");
    const data = await r.json();
    const tb = document.getElementById("rankBody");
    if (!data.length) {
      tb.innerHTML = '<tr><td colspan="3" class="empty">Nenhuma pontuacao registrada ainda.</td></tr>';
      return;
    }
    if (!userPickedSkin && typeof data[0].skin === "number") {
      activeBgSkin = data[0].skin % 3;
    }
    tb.innerHTML = data.map((item, i) => {
      const sk = skins[item.skin] || skins[0];
      const cls = i === 0 ? "p1" : "";
      return `<tr>
        <td class="pos ${cls}">${i + 1}o</td>
        <td>${esc(item.name)} <span class="badge ${sk.cls}">${sk.label}</span></td>
        <td class="pts">${item.score}</td>
      </tr>`;
    }).join("");
  } catch (e) {
    console.error(e);
  }
}

document.getElementById("claimForm").addEventListener("submit", async (e) => {
  e.preventDefault();
  const code = document.getElementById("code").value.trim().toUpperCase();
  const nick = document.getElementById("nick").value.trim().toUpperCase();
  const msg = document.getElementById("msg");
  msg.className = "msg";

  try {
    const body = new URLSearchParams({ code, nick });
    const r = await fetch("/api/claim", { method: "POST", body });
    const res = await r.json();
    msg.textContent = res.message;
    msg.className = "msg " + (res.ok ? "ok" : "err");
    if (res.ok) {
      document.getElementById("code").value = "";
      loadRanking();
    }
  } catch (err) {
    msg.textContent = "Erro de conexao com o ESP32.";
    msg.className = "msg err";
  }
});

(function() {
  const cv = document.getElementById("bg");
  const ctx = cv.getContext("2d");

  const S = {}; 
  const flapCycle = [0, 1, 2, 1];

  let W = 160, H = 200, groundH = 16;
  let scrollX = 0, cloudX = 0;
  let bird = { x: 24, y: 60, vy: 0 };
  let pipes = [];
  let clouds = [];

  cv.addEventListener("click", () => {
    userPickedSkin = true;
    activeBgSkin = (activeBgSkin + 1) % 3;
  });

  async function fetchSprite(id) {
    const r = await fetch("/api/sprite?id=" + id);
    if (!r.ok) return null;
    const ab = await r.arrayBuffer();
    const dv = new DataView(ab);
    const w = dv.getUint16(0, true);
    const h = dv.getUint16(2, true);
    const trans = dv.getUint16(4, true);
    const distBottom = dv.getUint16(6, true);

    const off = document.createElement("canvas");
    off.width = w;
    off.height = h;
    const octx = off.getContext("2d");
    const img = octx.createImageData(w, h);
    const d = img.data;

    let offset = 8;
    const total = w * h;
    for (let i = 0; i < total; i++) {
      const c = dv.getUint16(offset, true);
      offset += 2;
      const p = i * 4;
      if (c === trans) {
        d[p + 3] = 0;
      } else {
        const r5 = (c >> 11) & 31;
        const g6 = (c >> 5) & 63;
        const b5 = c & 31;
        d[p]     = (r5 << 3) | (r5 >> 2);
        d[p + 1] = (g6 << 2) | (g6 >> 4);
        d[p + 2] = (b5 << 3) | (b5 >> 2);
        d[p + 3] = 255;
      }
    }
    octx.putImageData(img, 0, 0);
    return { cv: off, w, h, distBottom };
  }

  async function loadAllSprites() {
    const ids = [
      "logo",
      "bg0", "bg1", "bg2", "bg3",
      "pb0", "pc0", "pb1", "pc1",
      "b0_0", "b0_1", "b0_2",
      "b1_0", "b1_1", "b1_2",
      "b2_0", "b2_1", "b2_2"
    ];
    for (const id of ids) {
      try {
        const sp = await fetchSprite(id);
        if (sp) {
          S[id] = sp;
          if (id === "logo") {
            const octx = sp.cv.getContext("2d");
            const px = octx.getImageData(0, 0, sp.w, sp.h).data;
            let minX = sp.w, minY = sp.h, maxX = -1, maxY = -1;
            for (let y = 0; y < sp.h; y++) {
              for (let x = 0; x < sp.w; x++) {
                if (px[(y * sp.w + x) * 4 + 3] > 0) {
                  if (x < minX) minX = x;
                  if (y < minY) minY = y;
                  if (x > maxX) maxX = x;
                  if (y > maxY) maxY = y;
                }
              }
            }
            const cw = maxX >= minX ? (maxX - minX + 1) : sp.w;
            const ch = maxY >= minY ? (maxY - minY + 1) : sp.h;
            const sx = maxX >= minX ? minX : 0;
            const sy = maxY >= minY ? minY : 0;

            const lc = document.getElementById("logoCv");
            lc.width = cw;
            lc.height = ch;
            const lctx = lc.getContext("2d");
            lctx.imageSmoothingEnabled = false;
            lctx.drawImage(sp.cv, sx, sy, cw, ch, 0, 0, cw, ch);
            lc.style.display = "block";
            document.getElementById("logoFallback").style.display = "none";
          }
          if (id === "bg3") {
            groundH = sp.distBottom || sp.h;
          }
        }
      } catch (e) {
        console.error("Erro sprite", id, e);
      }
    }
  }

  function makePipe(x) {
    const playH = H - groundH;
    const gap = Math.max(46, Math.min(64, Math.floor(playH * 0.28)));
    const minTop = 20;
    const maxTop = Math.max(minTop + 8, playH - gap - 22);
    const topH = minTop + Math.floor(Math.random() * (maxTop - minTop));
    const isSurprise = Math.random() < 0.22;
    return { x, topH, gap, isSurprise };
  }

  function initScene() {
    const px = Math.max(2, Math.min(4, Math.floor(Math.min(window.innerWidth / 110, window.innerHeight / 140))));
    W = Math.max(110, Math.ceil(window.innerWidth / px));
    H = Math.max(140, Math.ceil(window.innerHeight / px));
    cv.width = W;
    cv.height = H;
    ctx.imageSmoothingEnabled = false;

    bird.x = window.innerWidth >= 760 ? Math.max(18, Math.floor(W * 0.14)) : Math.max(14, Math.floor(W * 0.16));
    bird.y = Math.floor((H - groundH) * 0.42);
    bird.vy = 0;

    clouds = [];
    const nClouds = Math.max(3, Math.ceil(W / 68));
    for (let i = 0; i < nClouds; i++) {
      clouds.push({ x: i * 68 + (i % 2) * 14, y: 12 + (i % 3) * 16 });
    }

    pipes = [];
    const spacing = 94;
    const count = Math.ceil((W + spacing) / spacing) + 1;
    for (let i = 0; i < count; i++) {
      pipes.push(makePipe(W + 30 + i * spacing));
    }
  }

  function drawTiledLayer(sp, speed) {
    if (!sp) return;
    const y = H - sp.distBottom;
    let off = Math.floor(scrollX * speed) % sp.w;
    if (off < 0) off += sp.w;
    for (let x = -off; x < W; x += sp.w) {
      ctx.drawImage(sp.cv, x, y);
    }
  }

  function drawPipeSprite(p) {
    const boca = p.isSurprise ? S.pb1 : S.pb0;
    const corpo = p.isSurprise ? S.pc1 : S.pc0;
    if (!boca || !corpo) return;

    const px = Math.floor(p.x);
    const playH = H - groundH;

    const topBodyEnd = p.topH - boca.h;
    for (let y = 0; y < topBodyEnd; y += corpo.h) {
      const sh = Math.min(corpo.h, topBodyEnd - y);
      ctx.drawImage(corpo.cv, 0, 0, corpo.w, sh, px, y, corpo.w, sh);
    }
    ctx.save();
    ctx.translate(px - 1, p.topH);
    ctx.scale(1, -1);
    ctx.drawImage(boca.cv, 0, 0);
    ctx.restore();

    const botY = p.topH + p.gap;
    if (botY < playH) {
      ctx.drawImage(boca.cv, px - 1, botY);
      for (let y = botY + boca.h; y < playH; y += corpo.h) {
        const sh = Math.min(corpo.h, playH - y);
        ctx.drawImage(corpo.cv, 0, 0, corpo.w, sh, px, y, corpo.w, sh);
      }
    }
  }

  let lastT = performance.now();
  function frame(now) {
    const dt = Math.min(40, now - lastT) / 16.666;
    lastT = now;

    const playH = H - groundH;
    const speed = 0.78 * dt;
    scrollX += speed;
    cloudX += speed * 0.25;
    let targetY = playH * 0.42;
    let nextPipe = null;
    for (const p of pipes) {
      if (p.x + 26 > bird.x) {
        if (!nextPipe || p.x < nextPipe.x) nextPipe = p;
      }
    }
    if (nextPipe) {
      targetY = nextPipe.topH + nextPipe.gap * 0.5 - 6;
    }

    bird.vy += 0.09 * dt;
    if (bird.y > targetY + 4 && bird.vy > 0) {
      bird.vy = -1.7;
    }
    if (bird.vy > 2.3) bird.vy = 2.3;
    bird.y += bird.vy * dt;
    if (bird.y < 6) { bird.y = 6; bird.vy = 0; }
    if (bird.y > playH - 14) { bird.y = playH - 14; bird.vy = -1.5; }
    ctx.fillStyle = "#63CFFF";
    ctx.fillRect(0, 0, W, H);

    for (const cl of clouds) {
      let cx = (cl.x - cloudX) % (W + 50);
      if (cx < -34) cx += W + 50;
      const ix = Math.floor(cx);
      ctx.fillStyle = "#FFFFFF";
      ctx.fillRect(ix, cl.y, 24, 7);
      ctx.fillRect(ix + 5, cl.y - 3, 14, 4);
    }

    drawTiledLayer(S.bg0, 0.15); // montanhas
    drawTiledLayer(S.bg1, 0.35); // cidade fundo
    drawTiledLayer(S.bg2, 0.60); // cidade frente
    let maxPipeX = 0;

    for (const p of pipes) {
      p.x -= speed;
      if (p.x > maxPipeX) maxPipeX = p.x;
    }

    for (let i = 0; i < pipes.length; i++) {
      if (pipes[i].x < -30) {
        pipes[i] = makePipe(Math.max(W + 20, maxPipeX + 94));
        maxPipeX = pipes[i].x;
      }
      drawPipeSprite(pipes[i]);
    }
    const fIdx = flapCycle[Math.floor(now / 110) % 4];
    const birdSp = S["b" + activeBgSkin + "_" + fIdx] || S.b0_0;
    if (birdSp) {
      ctx.drawImage(birdSp.cv, Math.floor(bird.x), Math.floor(bird.y));
    }
    drawTiledLayer(S.bg3, 1.00);
    requestAnimationFrame(frame);
  }

  window.addEventListener("resize", initScene);
  initScene();
  loadRanking().then(() => {
    loadAllSprites();
    setInterval(loadRanking, 5000);
  });
  requestAnimationFrame(frame);
})();
</script>
</body>
</html>
)rawliteral";

static void rankingPersistLocked() {
    rankPrefs.putInt("count", rankCount);
    if (rankCount > 0) {
        rankPrefs.putBytes("board", rankBoard, sizeof(RankEntry) * rankCount);
    }
}

static void sanitizeNickname(const String &raw, char *out, size_t maxLen) {
    size_t j = 0;
    for (size_t i = 0; i < raw.length() && j < maxLen - 1; i++) {
        char c = raw[i];
        if (c >= 'a' && c <= 'z') c -= 32;
        bool valid = (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == ' ' || c == '_' || c == '-';
        if (valid) out[j++] = c;
    }
    while (j > 0 && out[j - 1] == ' ') j--;
    out[j] = '\0';
}

static void sendRawSprite(const uint16_t *data, uint16_t w, uint16_t h, uint16_t trans, uint16_t distBottom) {
    size_t totalPixels = (size_t)w * h;
    size_t totalBytes = 8 + totalPixels * 2;

    rankServer.setContentLength(totalBytes);
    rankServer.sendHeader("Cache-Control", "public, max-age=86400");
    rankServer.send(200, "application/octet-stream", "");

    WiFiClient client = rankServer.client();
    uint16_t hdr[4] = { w, h, trans, distBottom };
    client.write((const uint8_t*)hdr, 8);

    uint16_t buf[256];
    size_t sent = 0;
    while (sent < totalPixels && client.connected()) {
        size_t n = totalPixels - sent;
        if (n > 256) n = 256;
        for (size_t i = 0; i < n; i++) {
            buf[i] = pgm_read_word(&data[sent + i]);
        }
        client.write((const uint8_t*)buf, n * 2);
        sent += n;
    }
}

static void handleSprite() {
    String id = rankServer.arg("id");

    if (id == "logo") {
        sendRawSprite(logo_sprite, LOGO_W, LOGO_H, GAME_TRANSPARENT_COLOR, 0);
        return;
    }
    if (id == "bg0") {
        sendRawSprite(montanhas_frames[0], MONTANHAS_W, MONTANHAS_H, TRANSPARENT_COLOR, SCREEN_H - MONTANHAS_Y);
        return;
    }
    if (id == "bg1") {
        sendRawSprite(cidade_fundo_frames[0], CIDADE_FUNDO_W, CIDADE_FUNDO_H, TRANSPARENT_COLOR, SCREEN_H - CIDADE_FUNDO_Y);
        return;
    }
    if (id == "bg2") {
        sendRawSprite(cidade_dia_frames[0], CIDADE_DIA_W, CIDADE_DIA_H, TRANSPARENT_COLOR, SCREEN_H - CIDADE_DIA_Y);
        return;
    }
    if (id == "bg3") {
        sendRawSprite(chao_frames[0], CHAO_W, CHAO_H, TRANSPARENT_COLOR, SCREEN_H - CHAO_Y);
        return;
    }
    if (id == "pb0") {
        sendRawSprite(cano_boca_sprites[0], CANO_BOCA_W, CANO_BOCA_H, GAME_TRANSPARENT_COLOR, 0);
        return;
    }
    if (id == "pb1") {
        sendRawSprite(cano_boca_sprites[1], CANO_BOCA_W, CANO_BOCA_H, GAME_TRANSPARENT_COLOR, 0);
        return;
    }
    if (id == "pc0") {
        sendRawSprite(cano_corpo_sprites[0], CANO_CORPO_W, CANO_CORPO_H, GAME_TRANSPARENT_COLOR, 0);
        return;
    }
    if (id == "pc1") {
        sendRawSprite(cano_corpo_sprites[1], CANO_CORPO_W, CANO_CORPO_H, GAME_TRANSPARENT_COLOR, 0);
        return;
    }

    if (id.length() == 4 && id[0] == 'b' && id[2] == '_') {
        int s = id[1] - '0';
        int f = id[3] - '0';
        if (s >= 0 && s < SKIN_COUNT && f >= 0 && f < 3) {
            sendRawSprite(bird_sprites[s][f], BIRD_W, BIRD_H, GAME_TRANSPARENT_COLOR, 0);
            return;
        }
    }

    rankServer.send(404, "text/plain", "Not found");
}

static void handleRoot() {
    rankServer.send_P(200, "text/html", RANKING_HTML);
}

static void handleGetRanking() {
    String json = "[";
    xSemaphoreTake(rankMutex, portMAX_DELAY);
    for (int i = 0; i < rankCount; i++) {
        if (i > 0) json += ",";
        json += "{\"name\":\"";
        json += rankBoard[i].name;
        json += "\",\"score\":";
        json += String(rankBoard[i].score);
        json += ",\"skin\":";
        json += String(rankBoard[i].skin);
        json += "}";
    }
    xSemaphoreGive(rankMutex);
    json += "]";
    rankServer.send(200, "application/json", json);
}

static void handleClaimCode() {
    String codeArg = rankServer.arg("code");
    String nickArg = rankServer.arg("nick");
    codeArg.trim();
    codeArg.toUpperCase();

    char cleanNick[13];
    sanitizeNickname(nickArg, cleanNick, sizeof(cleanNick));

    if (codeArg.length() != 4 || strlen(cleanNick) == 0) {
        rankServer.send(400, "application/json", "{\"ok\":false,\"message\":\"Preencha um codigo de 4 digitos e um nickname valido.\"}");
        return;
    }

    bool found = false;
    int runScore = 0;
    uint8_t runSkin = 0;
    int placedPos = -1;

    xSemaphoreTake(rankMutex, portMAX_DELAY);
    for (int i = 0; i < RANK_MAX_PENDING; i++) {
        if (!pendingRuns[i].used && pendingRuns[i].code[0] != '\0' && codeArg.equals(pendingRuns[i].code)) {
            pendingRuns[i].used = true;
            runScore = pendingRuns[i].score;
            runSkin = pendingRuns[i].skin;
            found = true;
            break;
        }
    }

    if (found) {
        RankEntry novo;
        strncpy(novo.name, cleanNick, sizeof(novo.name));
        novo.name[sizeof(novo.name) - 1] = '\0';
        novo.score = runScore;
        novo.skin = runSkin;

        int insertAt = rankCount;
        for (int i = 0; i < rankCount; i++) {
            if (novo.score > rankBoard[i].score) {
                insertAt = i;
                break;
            }
        }

        if (insertAt < RANK_MAX_ENTRIES) {
            int limit = (rankCount < RANK_MAX_ENTRIES) ? rankCount : (RANK_MAX_ENTRIES - 1);
            for (int i = limit; i > insertAt; i--) {
                rankBoard[i] = rankBoard[i - 1];
            }
            rankBoard[insertAt] = novo;
            if (rankCount < RANK_MAX_ENTRIES) rankCount++;
            placedPos = insertAt + 1;
            rankingPersistLocked();
        }
    }
    xSemaphoreGive(rankMutex);

    if (!found) {
        rankServer.send(404, "application/json", "{\"ok\":false,\"message\":\"Codigo invalido ou ja resgatado!\"}");
        return;
    }

    String msg = (placedPos > 0)
        ? ("Boa, " + String(cleanNick) + "! " + String(runScore) + " pts salvos em #" + String(placedPos) + "!")
        : ("Codigo valido (" + String(runScore) + " pts), mas nao entrou no Top 10.");

    rankServer.send(200, "application/json", "{\"ok\":true,\"message\":\"" + msg + "\"}");
}

static void handleCaptiveRedirect() {
    rankServer.sendHeader("Location", String("http://") + WiFi.softAPIP().toString() + "/", true);
    rankServer.send(302, "text/plain", "");
}

static void rankingServerTask(void *param) {
    for (;;) {
        rankDns.processNextRequest();
        rankServer.handleClient();
        vTaskDelay(pdMS_TO_TICKS(5));
    }
}

inline void rankingInit(int &outHighScore) {
    rankMutex = xSemaphoreCreateMutex();
    memset(pendingRuns, 0, sizeof(pendingRuns));
    memset(rankBoard, 0, sizeof(rankBoard));

    rankPrefs.begin("flappy_rk", false);
    rankCount = rankPrefs.getInt("count", 0);
    if (rankCount < 0 || rankCount > RANK_MAX_ENTRIES) rankCount = 0;
    if (rankCount > 0) {
        rankPrefs.getBytes("board", rankBoard, sizeof(RankEntry) * rankCount);
    }

    int savedBest = rankPrefs.getInt("best", 0);
    if (rankCount > 0 && rankBoard[0].score > savedBest) {
        savedBest = rankBoard[0].score;
    }
    outHighScore = savedBest;

    WiFi.mode(WIFI_AP);
    WiFi.softAP(RANK_AP_SSID, RANK_AP_PASS, RANK_AP_CHANNEL, 0, RANK_AP_MAX_CONN);
    WiFi.setTxPower(WIFI_POWER_5dBm);

    rankDns.start(53, "*", WiFi.softAPIP());

    rankServer.on("/", HTTP_GET, handleRoot);
    rankServer.on("/api/sprite", HTTP_GET, handleSprite);
    rankServer.on("/api/ranking", HTTP_GET, handleGetRanking);
    rankServer.on("/api/claim", HTTP_POST, handleClaimCode);
    rankServer.onNotFound(handleCaptiveRedirect);
    rankServer.begin();

    xTaskCreatePinnedToCore(rankingServerTask, "RankWeb", 8192, nullptr, 1, nullptr, 0);
}

inline void rankingSaveHighScore(int newBest) {
    if (!rankMutex) return;
    xSemaphoreTake(rankMutex, portMAX_DELAY);
    rankPrefs.putInt("best", newBest);
    xSemaphoreGive(rankMutex);
}

inline void rankingRegisterRun(int score, BirdSkin skin, char *outCode) {
    if (score <= 0) {
        outCode[0] = '\0';
        return;
    }

    static const char ALPHABET[] = "ABCDEFGHJKLMNPQRSTUVWXYZ23456789";
    const int alphaLen = sizeof(ALPHABET) - 1;

    xSemaphoreTake(rankMutex, portMAX_DELAY);
    char candidate[5];
    for (int tries = 0; tries < 10; tries++) {
        for (int i = 0; i < 4; i++) {
            candidate[i] = ALPHABET[esp_random() % alphaLen];
        }
        candidate[4] = '\0';

        bool duplicate = false;
        for (int i = 0; i < RANK_MAX_PENDING; i++) {
            if (!pendingRuns[i].used && strcmp(pendingRuns[i].code, candidate) == 0) {
                duplicate = true;
                break;
            }
        }
        if (!duplicate) break;
    }

    PendingRun &slot = pendingRuns[pendingWriteIdx];
    strcpy(slot.code, candidate);
    slot.score = score;
    slot.skin = (uint8_t)skin;
    slot.used = false;
    pendingWriteIdx = (pendingWriteIdx + 1) % RANK_MAX_PENDING;
    xSemaphoreGive(rankMutex);

    strcpy(outCode, candidate);
}