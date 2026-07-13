# OLED Animation Display (ESP32)

Projeto que exibe uma animação (sequência de frames em bitmap) em um display OLED SSD1306, controlado por um ESP32. O ESP32 cria sua própria rede WiFi e disponibiliza uma página web onde é possível colar um novo bitmap (gerado a partir de um GIF) para trocar a animação exibida — tudo pelo celular, sem precisar recompilar/regravar o firmware.

## Visão geral do fluxo

```
GIF/imagem  →  Photopea (separar frames)  →  image2cpp (gerar bitmap em hexadecimal)
     ↓
Usuário cola o texto do bitmap na página web (index.html)
     ↓
JavaScript converte o texto em bytes e desenha o preview no <canvas>
     ↓
JavaScript envia os bytes como arquivo binário (frames.bin) via POST /upload
     ↓
ESP32 (SPIFFS) salva /anim/frames.bin
     ↓
loop() do ESP32 detecta o novo arquivo, recarrega e passa a exibir os novos frames no OLED
```

Ou seja: o "cérebro" da animação não fica fixo no código C++ (compilado), fica em um arquivo binário salvo no sistema de arquivos interno do ESP32 (SPIFFS), que pode ser substituído a qualquer momento pela página web.

## Estrutura dos arquivos

| Arquivo | Responsabilidade |
|---|---|
| `main.cpp` | Ponto de entrada. `setup()` inicializa tudo; `loop()` toca a animação frame a frame e recarrega quando chega upload novo. |
| `display.h` / `display.cpp` | Tudo relacionado ao OLED: inicialização, desenhar um frame (bitmap) e desenhar a tela de logo/abertura. |
| `functions.h` / `functions.cpp` | Rede: cria o Access Point WiFi, inicializa o SPIFFS e configura o servidor HTTP (rota `/` e rota `/upload`). |
| `variables.h` / `variables.cpp` | Uma única flag global (`newAnimationUploaded`) usada para avisar o `loop()` de que chegou um arquivo novo. |
| `defines.h` | Constantes do projeto: tamanho da tela (128x64), endereço I2C do display, tamanho de cada frame (1024 bytes). |
| `index.html` | Interface web: campo para colar o bitmap, preview animado em `<canvas>`, e envio do arquivo para o ESP32. |
| `Bitmap.h` | Arquivo de exemplo gerado pelo image2cpp (todo comentado). Não é usado pelo firmware atual — serviu como referência/teste do formato de bitmap. |

## Como funciona cada parte

### 1. `defines.h` — constantes

- `SCREEN_WIDTH` / `SCREEN_HEIGHT`: resolução do OLED (128x64).
- `SCREEN_ADDRESS`: endereço I2C do display (0x3C).
- `FRAME_SIZE`: **1024 bytes**. Isso não é escolhido à toa: um display de 128x64 monocromático guarda 1 bit por pixel, e a lib Adafruit organiza esses bits em "páginas" de 8 linhas. A conta é `128 * 64 / 8 = 1024`. Ou seja, cada frame da animação ocupa exatamente 1024 bytes no arquivo `frames.bin`.

> Observação: `main.cpp` também define `FRAME_SIZE` de novo (linha `#define FRAME_SIZE 1024`), duplicando o que já existe em `defines.h`. Como o valor é o mesmo, não quebra nada, mas é uma redundância que dá pra remover.

### 2. `display.cpp` — controle do OLED

- `displayInit()`: inicia o barramento I2C (`Wire.begin()`) e a lib do display. Se o display não responder no endereço configurado, trava o programa em um loop infinito (`while(1)`) — é uma forma simples de sinalizar erro de hardware.
- `displayDrawFrame(buffer)`: limpa a tela, desenha o `buffer` de 1024 bytes como um bitmap 128x64 e manda atualizar (`display.display()`). É essa função que é chamada repetidamente no `loop()` para "tocar" a animação.
- `displayDrawLogo()`: tela de abertura fixa ("Henryy Apresenta") mostrada uma única vez ao ligar, com um `delay(5000)` travando a execução por 5 segundos.

### 3. `functions.cpp` — WiFi e servidor web

- `startAP()`: coloca o ESP32 em modo **Access Point** (`WIFI_AP`) com SSID `DisplayOnline` e senha `12345678`. Ou seja, o próprio ESP32 vira um roteador wifi — o celular se conecta diretamente nele, sem precisar de internet ou de rede doméstica.
- `initSPIFFS()`: inicializa o sistema de arquivos interno da flash do ESP32 (SPIFFS), onde ficam salvos o `index.html` e o `frames.bin`.
- `setupServer()`: configura duas rotas HTTP usando `ESPAsyncWebServer`:
  - `GET /` → serve o arquivo `index.html` (a página de controle).
  - `POST /upload` → recebe o arquivo binário enviado pelo navegador em pedaços (`index`, `data`, `len`, `final`), grava em `/anim/frames.bin` no SPIFFS e, ao final do upload, marca `newAnimationUploaded = true`.

Essa flag é declarada como `extern volatile bool` em `variables.h` e definida em `variables.cpp` — é a ponte entre o mundo assíncrono do servidor web (que roda em callback) e o `loop()` principal, que só vai checar essa flag ocasionalmente.

Há também um bloco de código comentado (`handleUpload`) que era uma versão antiga/alternativa de tratamento de upload usando a API síncrona do `WebServer` — foi deixado como histórico, mas não é mais usado (o projeto usa `ESPAsyncWebServer`).

### 4. `main.cpp` — orquestração

No `setup()`:
1. Inicia serial (debug).
2. Inicializa SPIFFS.
3. Sobe o Access Point.
4. Sobe o servidor web.
5. Inicializa o display.
6. Abre `/anim/frames.bin` e calcula `totalFrames = tamanho_do_arquivo / FRAME_SIZE`.

No `loop()`, a cada iteração:
1. **Detecção de upload novo**: se `newAnimationUploaded` virou `true`, guarda o timestamp. Depois de 200ms sem novo upload (um pequeno "debounce" para garantir que o arquivo terminou de ser escrito), chama `reloadAnimation()`, que fecha e reabre `frames.bin`, recalculando `totalFrames` e reiniciando `currentFrame` do zero.
2. **Tela de abertura**: na primeira passada do loop (`start == true`), desenha o logo uma única vez.
3. **Reprodução da animação**: a cada 100ms (`FRAME_DELAY`), busca a posição do frame atual no arquivo (`seek`), lê 1024 bytes para o `frameBuffer` e manda desenhar no display. Depois avança `currentFrame`, voltando para 0 quando chega ao fim (loop infinito da animação).

Esse padrão — ler direto do arquivo por `seek`/`read` em vez de carregar tudo na RAM — é importante porque o ESP32 tem pouca memória RAM disponível; a animação pode ter dezenas de frames sem estourar memória, já que só um frame (1024 bytes) fica na RAM por vez.

### 5. `index.html` — interface web

Página servida pelo próprio ESP32, sem depender de internet. Duas partes:

**Parte funcional (topo da página):**
- Um `<textarea>` onde o usuário cola o texto de bitmap gerado pelo image2cpp (algo como `0x00, 0x00, 0xFF, ...`).
- Um `<canvas>` que mostra o preview da animação já rodando, para o usuário conferir antes/depois de enviar.
- Um contador de frames detectados.

**Parte de tutorial (rodapé):** explica passo a passo como qualquer pessoa (sem programar) pode:
1. Usar o **Photopea** para separar os frames de um GIF em imagens individuais.
2. Usar o **image2cpp** para converter essas imagens em texto de bitmap (128x64, dithering binário).

**JavaScript da página, em ordem de execução:**
1. `parseBitmapText()`: usa regex para extrair todos os valores `0xNN` do texto colado e converte em números.
2. `splitFrames()`: divide o array de bytes em blocos de 1024 (`BYTES_PER_FRAME`), um bloco por frame — mesmo tamanho usado no firmware.
3. `drawFrame()`: pega um frame e desenha pixel a pixel no `<canvas>`, decodificando o formato "página" do SSD1306 (8 linhas de pixel por byte, bit a bit).
4. `startAnimation()` / `stopAnimation()`: usa `setInterval` para animar o preview a 8 FPS.
5. `renderFromTextarea()`: função disparada pelo botão "Enviar" — faz o parse, valida se tem bytes suficientes para pelo menos 1 frame completo, desenha o preview, inicia a animação e chama `sendToESP32()`.
6. `sendToESP32()`: monta um `Blob` binário com todos os frames concatenados e envia via `fetch('/upload', { method: 'POST', body: formData })` — é esse POST que cai na rota `/upload` do `functions.cpp` no ESP32.

### 6. `Bitmap.h`

Arquivo totalmente comentado, gerado pelo image2cpp durante testes. Contém arrays estáticos (`const unsigned char ... PROGMEM`) com frames de um bitmap de exemplo ("hornet"). **Não é incluído em nenhum `.cpp` atual** — o projeto migrou de "bitmap fixo no código" para "bitmap dinâmico vindo do SPIFFS/upload web", então esse arquivo ficou como referência de como era o formato antes.

## Resumo do fluxo ponta a ponta

1. ESP32 liga → cria WiFi `DisplayOnline` → sobe servidor web → mostra logo → começa a tocar `frames.bin` já salvo.
2. Celular conecta na rede `DisplayOnline` e acessa `http://<ip do ESP32>/`.
3. Usuário gera um bitmap novo (Photopea + image2cpp) e cola na página.
4. Página faz preview local e envia os bytes por `POST /upload`.
5. ESP32 salva em `/anim/frames.bin` e sinaliza a flag `newAnimationUploaded`.
6. `loop()` percebe a flag, espera 200ms, recarrega o arquivo e passa a exibir a nova animação — sem reiniciar o ESP32.

## Pontos de atenção (não bugs bloqueantes, mas vale saber)

- `FRAME_SIZE` está definido duas vezes (`defines.h` e `main.cpp`) com o mesmo valor — redundante, mas inofensivo.
- `Bitmap.h` não é usado; pode ser removido do projeto sem efeito no firmware.
- O SSID/senha do AP (`DisplayOnline` / `12345678`) estão fixos no código — funcionam bem para uso pessoal, mas não são configuráveis sem recompilar.
