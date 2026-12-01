# Flappy ESP32

Console portátil baseado no microcontrolador ESP32 executando uma releitura retrô de *Flappy Bird* em display TFT colorido, integrado a um portal web local de ranqueamento em tempo real.

Projeto desenvolvido no âmbito da disciplina de **Software em Tempo Real (STR)** do curso de **Engenharia de Computação** da **Universidade Federal do Ceará (UFC) — Campus Sobral**, para apresentação na **ExpoIoT**.

---

## Sumário

1. [Visão Geral](#visão-geral)
2. [Conceitos de Software em Tempo Real (STR) Aplicados](#conceitos-de-software-em-tempo-real-str-aplicados)
3. [Arquitetura de Software](#arquitetura-de-software)
4. [Especificações de Hardware e Ligações](#especificações-de-hardware-e-ligações)
5. [Pipeline de Sprites em Pixel Art](#pipeline-de-sprites-em-pixel-art)
6. [Como Compilar e Executar](#como-compilar-e-executar)
7. [Manual do Usuário](#manual-do-usuário)
8. [Sistema de Ranking Web e Segurança](#sistema-de-ranking-web-e-segurança)
9. [Autoria e Créditos](#autoria-e-créditos)

---

## Visão Geral

O **Flappy ESP32** combina renderização gráfica embarcada, física determinística, áudio por PWM e conectividade Wi-Fi simultânea em um único microcontrolador. Todo o sistema opera de forma autônoma, sem depender de acesso externo à internet: o próprio ESP32 hospeda uma rede Wi-Fi protegida com WPA2 e serve uma aplicação web responsiva (compatível com celulares e computadores) contendo os sprites originais do jogo lidos diretamente da memória Flash.

### Principais Recursos

* **Renderização em 60 FPS com Double Buffering:** utilização de `TFT_eSprite` (canvas em RAM de 160x128 pixels, 16 bits RGB565) para eliminar *flickering* e *tearing*.
* **Cenário Parallax com Ciclo Dia/Tarde/Noite:** quatro camadas independentes (montanhas, cidade ao fundo, cidade em primeiro plano e chão) com interpolação suave de cores em RGB565 (`lerp565`).
* **Interface Retrô (Paleta Creme/Madeira):** menus, painéis, botões 3D e HUD desenhados em estilo pixel art coeso com os sprites do jogo.
* **Mecânicas Adicionais:** sistema de skins selecionáveis (`CLASSICO`, `CYBER` e `PHANTOM`), moedas colecionáveis, habilidade especial de câmera lenta (*Slow-Mo*) e canos surpresa com alerta visual prévio.
* **Ranking Anti-Trapaça via Código de Partida:** ao final de cada partida com pontuação mínima de 1 ponto, o console gera um código alfanumérico único de 4 caracteres vinculado à pontuação e à skin utilizada.
* **Persistência em Memória Não Volátil:** o Top 10 e o recorde local são armazenados na partição NVS (*Non-Volatile Storage*) da Flash via biblioteca `Preferences`.

---

## Conceitos de Software em Tempo Real (STR) Aplicados

O projeto foi estruturado para demonstrar, na prática, técnicas clássicas de sistemas embarcados e tempo real utilizando o **FreeRTOS** embarcado no ESP32:

* **Particionamento Dual-Core (Afinidade de Núcleo):**
  * **Core 1 (Aplicação / Tempo Real Brando):** executa exclusivamente o laço principal do jogo (`loop()`), responsável pela leitura dos botões, atualização da física, detecção de colisão, síntese sonora e envio do framebuffer via SPI para o display.
  * **Core 0 (Rede / Serviços):** executa a tarefa dedicada `RankWeb` (`xTaskCreatePinnedToCore`), responsável pelo servidor HTTP, Captive Portal (DNS) e atendimento das requisições da API REST sem introduzir *jitter* na taxa de quadros do jogo.
* **Exclusão Mútua (Mutex):** o acesso concorrente às estruturas compartilhadas entre os dois núcleos (lista de códigos pendentes, tabela do ranking e gravação na Flash) é protegido por um semáforo mutex do FreeRTOS (`xSemaphoreCreateMutex`), prevenindo condições de corrida (*race conditions*).
* **Física Independente de Frame Rate (Delta Time):** o deslocamento das entidades e a gravidade são escalados pelo tempo decorrido entre quadros (`dtMs`), com saturação superior (*clamping* em 50 ms) para evitar saltos bruscos de posição.
* **Debounce Não Bloqueante:** a leitura dos 6 botões físicos utiliza filtragem temporal por `millis()` (`DEBOUNCE_MS = 22 ms`), evitando o uso de `delay()` bloqueante no laço de controle.
* **Gerenciamento Térmico e de CPU:** inclusão de `delay(1)` no intervalo ocioso entre quadros para ceder tempo ao *scheduler* (evitando *busy-waiting* em 100% no Core 1), redução do clock da CPU para 160 MHz (`setCpuFrequencyMhz(160)`) e limitação da potência de transmissão Wi-Fi (`WIFI_POWER_5dBm`).

---

## Arquitetura de Software

A estrutura de arquivos do projeto no PlatformIO é organizada da seguinte forma:

```text
flappy-esp32/
├── platformio.ini          # Configuração da placa, framework Arduino e dependências
├── gerar_game_sprites.py   # Script Python (Pillow) para conversão de PNGs em arrays RGB565
├── sprites_png/            # Sprites originais em pixel art (PNG)
└── src/ (ou include/)
    ├── main.cpp            # Máquina de estados, física, leitura de botões e loop principal (Core 1)
    ├── config.h            # Mapeamento de pinos, constantes físicas, paleta UI e structs de estado
    ├── renderer.h          # Motor gráfico 2D, parallax, HUD e modais no estilo Creme/Madeira
    ├── ranking_server.h    # SoftAP WPA2, Captive Portal, API REST, persistência NVS e HTML/JS (Core 0)
    ├── game_sprites.h      # Sprites de personagens, canos e logo em PROGMEM (gerado via script)
    └── cenario_sprites.h   # Camadas de cenário (manhã, tarde e noite) em PROGMEM
```

### Máquina de Estados (`GameState`)

1. `STATE_MENU`: tela inicial com logo, animação do personagem, navegação entre Jogar/Skins e exibição do recorde.
2. `STATE_SKINS`: seletor visual em escala 2x para alternar entre as skins `CLASSICO`, `CYBER` e `PHANTOM`.
3. `STATE_COUNTDOWN`: contagem regressiva (`3`, `2`, `1`, `VAI!`) com feedback sonoro antes do início da física.
4. `STATE_PLAYING`: execução completa da partida, ciclo do dia, coleta de moedas e ativação do *Slow-Mo*.
5. `STATE_PAUSED`: congelamento do estado de jogo com modal de continuação ou retorno ao menu.
6. `STATE_DYING`: animação de impacto (*flash* de tela) e queda do personagem com sprite dedicado de derrota.
7. `STATE_GAME_OVER`: exibição da pontuação, recorde, geração do código de 4 caracteres e atalhos de reinício.

---

## Especificações de Hardware e Ligações

### Lista de Componentes

* 1x Microcontrolador ESP32 DevKit (30 ou 38 pinos)
* 1x Display TFT SPI 1.8" (resolução 128x160, controlador ST7735, com regulador 3,3 V integrado na placa)
* 6x Botões táteis (*push-buttons*)
* 1x Buzzer passivo
* 2x Resistores de 390 Ω (ligados em paralelo, totalizando ~195 Ω, para limitação de corrente do backlight)
* Protoboard e jumpers (ou carcaça 3D personalizada)

### Mapeamento de Pinos (Controles e Áudio)

| Componente / Função | Pino no ESP32 | Configuração |
| :--- | :--- | :--- |
| Botão Cima / Pular (`BTN_UP`) | GPIO 14 | `INPUT_PULLUP` (ativo em `LOW`) |
| Botão Baixo (`BTN_DOWN`) | GPIO 27 | `INPUT_PULLUP` (ativo em `LOW`) |
| Botão Esquerda (`BTN_LEFT`) | GPIO 26 | `INPUT_PULLUP` (ativo em `LOW`) |
| Botão Direita (`BTN_RIGHT`) | GPIO 33 | `INPUT_PULLUP` (ativo em `LOW`) |
| Botão Opções / Pausa / Voltar (`BTN_OPT`) | GPIO 32 | `INPUT_PULLUP` (ativo em `LOW`) |
| Botão Especial / Confirmar (`BTN_SPECIAL`) | GPIO 13 | `INPUT_PULLUP` (ativo em `LOW`) |
| Buzzer Passivo (`BUZZER_PIN`) | GPIO 25 | `OUTPUT` (saída `tone()`) |

### Alimentação do Display TFT e Alívio Térmico do Regulador (`U1`)

Para evitar sobrecarga térmica no regulador linear de 3,3 V do ESP32 (`U1` / AMS1117) durante o uso simultâneo de Wi-Fi e display, a alimentação da tela é retirada diretamente do barramento de 5 V (`VIN`):

* **`VCC` do display:** conectado diretamente ao pino **`VIN` (5 V)** do ESP32 (utilizando o regulador interno da placa do display, mantendo o jumper `J1` aberto).
* **`LED` (backlight) do display:** conectado ao **`VIN` (5 V)** através de **dois resistores de 390 Ω em paralelo** (~195 Ω equivalentes), limitando a corrente do backlight de forma segura sem drenar corrente do pino `3V3`.
* **`GND`:** aterramento comum entre ESP32, display, botões e buzzer.
* **Pinos SPI (`CS`, `RESET`, `A0/DC`, `SDA/MOSI`, `SCK`):** configurados conforme o arquivo `User_Setup.h` da biblioteca `TFT_eSPI` (ou flags `build_flags` no `platformio.ini`).

---

## Pipeline de Sprites em Pixel Art

Os elementos visuais do jogo são desenhados em pixel art e convertidos para matrizes `const uint16_t PROGMEM` no formato **RGB565** por meio do script `gerar_game_sprites.py`.

* **Cor de Transparência (Chroma Key):** os sprites de jogo utilizam o valor `0x07E0` (`GAME_TRANSPARENT_COLOR`) para pixels transparentes, separado da constante `TRANSPARENT_COLOR` utilizada nas camadas de cenário.
* **Reuso na Interface Web:** em vez de duplicar imagens em PNG ou Base64 na Flash, o endpoint `/api/sprite?id=<nome>` transmite os pixels binários diretamente da `PROGMEM` com um cabeçalho de 8 bytes (`largura`, `altura`, `cor_transparente`, `distancia_base`). O navegador decodifica o buffer em tempo real para `<canvas>` com `image-rendering: pixelated`, recortando automaticamente as margens transparentes da logo.

Para regerar o arquivo `game_sprites.h` após editar os PNGs na pasta `sprites_png/`:

```bash
pip install pillow
python gerar_game_sprites.py
```

---

## Como Compilar e Executar

### Pré-requisitos

* [Visual Studio Code](https://code.visualstudio.com/) com a extensão **PlatformIO IDE** instalada.
* Driver USB-Serial compatível com a placa ESP32 (CP2102 ou CH340).

### Passo a Passo

1. Clone este repositório:
   ```bash
   git clone [https://github.com/BeaUoU/flappy-esp32.git](https://github.com/BeaUoU/flappy-esp32.git)
   cd flappy-esp32
   ```
2. Abra a pasta do projeto no VS Code. O PlatformIO baixará automaticamente a biblioteca **`TFT_eSPI`** e o toolchain do ESP32 (as bibliotecas `WiFi`, `WebServer`, `DNSServer` e `Preferences` são nativas do core Arduino-ESP32).
3. Verifique no `platformio.ini` (ou em `User_Setup.h` da `TFT_eSPI`) se os pinos SPI do seu display ST7735 correspondem à montagem física.
4. Conecte o ESP32 via USB e execute o upload:
   * Pela interface do PlatformIO: clique em **Upload** (ícone de seta na barra inferior).
   * Ou pelo terminal:
     ```bash
     pio run --target upload
     ```
5. Após a gravação, o console iniciará automaticamente no menu principal e subirá a rede Wi-Fi `Flappy-ESP32`.

---

## Manual do Usuário

### Controles no Console

| Tela | Botão | Ação |
| :--- | :--- | :--- |
| **Menu Principal** | `UP` / `DOWN` | Alterna entre `JOGAR` e `SKINS` |
| **Menu Principal** | `SPECIAL` | Confirma a opção selecionada |
| **Seleção de Skins** | `LEFT` / `RIGHT` | Alterna entre Clássico, Cyber e Phantom |
| **Seleção de Skins** | `SPECIAL` ou `OPT` | Confirma a skin e retorna ao menu |
| **Durante a Partida** | `UP` | Faz o personagem bater as asas (pular) |
| **Durante a Partida** | `SPECIAL` | Ativa o modo *Slow-Mo* (requer 3 moedas) |
| **Durante a Partida** | `OPT` | Pausa o jogo |
| **Menu de Pausa** | `UP` / `DOWN` | Alterna entre `CONTINUAR` e `MENU` |
| **Menu de Pausa** | `SPECIAL` | Confirma a opção |
| **Game Over** | `UP` ou `SPECIAL` | Inicia uma nova partida |
| **Game Over** | `OPT` | Retorna ao menu principal |

### Mecânicas de Jogo

* **Pontuação e Dificuldade:** a cada cano ultrapassado, o jogador ganha 1 ponto. Conforme a pontuação aumenta, a velocidade horizontal cresce gradualmente e o vão entre os canos diminui.
* **Canos Surpresa:** a partir de 4 pontos, canos vermelhos mais rápidos podem surgir após um alerta visual (`!`) na borda direita da tela.
* **Barra de Especial (*Slow-Mo*):** colete **3 moedas** durante o voo para encher a barra no canto superior esquerdo. Ao pressionar `SPECIAL`, a velocidade do cenário e dos canos cai para 42% durante 5 segundos, facilitando passagens difíceis.

---

## Sistema de Ranking Web e Segurança

### Como Registrar sua Pontuação

1. Jogue uma partida no console e faça pelo menos **1 ponto**.
2. Na tela de **Game Over**, anote o código de 4 caracteres exibido na placa inferior (exemplo: `COD: K7P2`).
3. No celular ou computador, conecte-se à rede Wi-Fi gerada pelo console:
   * **Rede (SSID):** `Flappy-ESP32`
   * **Senha (WPA2):** `flappy123`
   * *(Caso o sistema operacional avise que a rede não possui acesso à internet, selecione a opção para manter a conexão.)*
4. O **Captive Portal** abrirá automaticamente a página do ranking. Caso não abra, acesse **`http://192.168.4.1`** no navegador.
5. Digite o código da partida, informe seu nickname (até 12 caracteres) e clique em **SALVAR NO RANKING**.
6. A tabela do Top 10 atualiza automaticamente e o personagem animado no fundo do site adota a skin do líder atual (clicar no céu também permite alternar a skin exibida).

### Medidas de Segurança e Integridade

* **Rede Protegida (WPA2-PSK):** acesso restrito por senha com suporte configurado para até 8 conexões simultâneas (`RANK_AP_MAX_CONN = 8`).
* **Códigos de Uso Único:** os códigos são gerados com entropia de hardware (`esp_random()`), excluindo caracteres ambíguos (`0`, `O`, `1`, `I`), e são invalidados imediatamente após o resgate.
* **Sanitização de Entrada:** os nicknames passam por filtragem no servidor e escape de HTML no cliente para impedir injeção de código (XSS).

### Endpoints da API Local

| Método | Rota | Descrição |
| :--- | :--- | :--- |
| `GET` | `/` | Serve a página principal do ranking (HTML/CSS/JS embutido em `PROGMEM`) |
| `GET` | `/api/ranking` | Retorna o Top 10 atual em formato JSON (`name`, `score`, `skin`) |
| `POST` | `/api/claim` | Valida `code` e `nick`, registra a pontuação na Flash e retorna o status em JSON |
| `GET` | `/api/sprite?id=...` | Transmite os dados binários RGB565 de cada sprite diretamente da memória Flash |

---

## Autoria e Créditos

* **Instituição:** Universidade Federal do Ceará (UFC) — Campus Sobral
* **Curso:** Engenharia de Computação
* **Disciplina:** Software em Tempo Real (STR)
* **Evento:** ExpoIoT
* **Desenvolvimento:** Maria Beatriz Vitorino Almeida ([@BeaUoU](https://github.com/BeaUoU))
