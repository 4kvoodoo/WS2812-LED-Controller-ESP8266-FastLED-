#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <FastLED.h>

// ==================== НАСТРОЙКИ ====================
#define LED_PIN      14
#define NUM_LEDS     58
#define LED_TYPE     WS2812B
#define COLOR_ORDER  GRB
#define BRIGHTNESS   128

const char* ssid     = "Your_WiFi";
const char* password = "Your_Password";

// ==================== ГЛОБАЛЬНЫЕ ====================
CRGB leds[NUM_LEDS];
ESP8266WebServer server(80);

uint8_t currentEffect = 0;
uint8_t currentBrightness = BRIGHTNESS;
uint8_t currentR = 255, currentG = 0, currentB = 0;
uint32_t lastFrame = 0;

uint8_t speed = 100;
uint8_t direction = 0;
uint8_t scale = 10;
uint8_t saturation = 255;
uint8_t fadeAmount = 40;
uint8_t paletteIndex = 0;
uint8_t colorMode = 0;      // 0=статик, 1=радуга, 2=палитра

CRGBPalette16 currentPalette;
CRGBPalette16 palettes[7];

// Аккумуляторы дробной скорости (по одному на эффект)
uint32_t accPendulum = 0;
uint32_t accTwinkle = 0;
uint32_t accBreath = 0;
uint32_t accConfetti = 0;
uint32_t accWave = 0;
uint32_t accPulse = 0;
uint32_t accGradient = 0;
uint32_t accSolidShift = 0;   // сдвиг палитры/радуги в эффекте «Цвет»
uint32_t accGradientShift = 0; // сдвиг палитры в «Случайном градиенте»

// ==================== ПАЛИТРЫ ====================
CRGBPalette16 fireplacePalette(
  CRGB(20, 0, 0), CRGB(80, 0, 0), CRGB(150, 10, 0), CRGB(220, 40, 0),
  CRGB(255, 90, 0), CRGB(255, 140, 10), CRGB(255, 190, 40), CRGB(200, 60, 0),
  CRGB(120, 10, 0), CRGB(60, 0, 0), CRGB(30, 0, 0), CRGB(90, 5, 0),
  CRGB(170, 30, 0), CRGB(240, 100, 10), CRGB(255, 160, 30), CRGB(180, 40, 0)
);

void initPalettes() {
  palettes[0] = RainbowColors_p;
  palettes[1] = RainbowStripeColors_p;
  palettes[2] = CloudColors_p;
  palettes[3] = PartyColors_p;
  palettes[4] = LavaColors_p;
  palettes[5] = OceanColors_p;
  palettes[6] = fireplacePalette;
  currentPalette = palettes[paletteIndex];
}

// ==================== ХЕЛПЕРЫ ====================
uint32_t stepAcc(uint32_t &acc, uint32_t base) {
  acc += (uint32_t)base * speed;
  uint32_t out = acc / 100;
  acc %= 100;
  return out;
}

int dirIdx(int i) {
  return direction ? (NUM_LEDS - 1 - i) : i;
}

int reflectPos(uint32_t step, int n) {
  int m = step % (2 * n - 2);
  return (m < n) ? m : (2 * n - 2 - m);
}

// ==================== ЦВЕТОВЫЕ СЛОИ ====================

CRGB staticColor(uint8_t val = 255) {
  CRGB c = CRGB(currentR, currentG, currentB);
  CHSV cur = rgb2hsv_approximate(c);
  cur.s = saturation;
  cur.v = val;
  CRGB out;
  hsv2rgb_rainbow(cur, out);
  return out;
}

// Радуга: шаг 1 на диод, shift — сдвиг оттенка (0..65535)
CRGB rainbowColor(uint16_t pos, uint16_t shift, uint8_t val = 255) {
  uint8_t hue = (uint8_t)((shift + pos) & 0xFF);
  uint8_t sat = saturation == 0 ? 1 : saturation;
  return CHSV(hue, sat, val);
}

// Палитра: шаг 1 на диод, shift — сдвиг палитры
CRGB paletteColor(uint16_t pos, uint16_t shift, uint8_t val = 255) {
  uint8_t idx = (uint8_t)((shift + pos) & 0xFF);
  return ColorFromPalette(currentPalette, idx, val, LINEARBLEND);
}

// Диспетчер: pos — позиция, shift — сдвиг (для палитры/радуги), val — яркость
CRGB modeColorAt(uint16_t pos, uint16_t shift, uint8_t val = 255) {
  if (colorMode == 1) return rainbowColor(pos, shift, val);
  if (colorMode == 2) return paletteColor(pos, shift, val);
  return staticColor(val);
}

// ==================== ЭФФЕКТЫ ====================

// 0: Цвет
void effectSolid() {
  uint16_t shift = (uint16_t)stepAcc(accSolidShift, 1);
  static uint16_t base = 0;
  base += shift;
  for (int i = 0; i < NUM_LEDS; i++) {
    leds[i] = modeColorAt(i, base, 255);
  }
}

// 1: Циклон
void effectPendulum() {
  fadeToBlackBy(leds, NUM_LEDS, fadeAmount);
  uint32_t s = stepAcc(accPendulum, 2);
  static uint32_t pos = 0;
  pos += s;
  int p = reflectPos(pos, NUM_LEDS);
  leds[dirIdx(p)] = modeColorAt(p, 0, 255);
}

// 2: Мерцание
void effectTwinkle() {
  fadeToBlackBy(leds, NUM_LEDS, fadeAmount);
  uint32_t s = stepAcc(accTwinkle, 80);
  if (random8() < s) {
    int idx = random16(NUM_LEDS);
    leds[idx] = modeColorAt(idx, 0, 255);
  }
}

// 3: Дыхание
void effectBreath() {
  static uint16_t phase = 0;
  uint32_t s = stepAcc(accBreath, 1);
  phase += s * 2;
  uint8_t val = sin8(phase);
  for (int i = 0; i < NUM_LEDS; i++) {
    leds[i] = modeColorAt(i, 0, val);
  }
}

// 4: Конфетти
void effectConfetti() {
  fadeToBlackBy(leds, NUM_LEDS, fadeAmount);
  uint32_t s = stepAcc(accConfetti, 80);
  if (random8() < s) {
    int idx = random16(NUM_LEDS);
    leds[idx] = modeColorAt(idx, random8(), 255);
  }
}

// 5: Волна
void effectWave() {
  uint32_t s = stepAcc(accWave, 4);
  static uint32_t t = 0;
  t += s;
  for (int i = 0; i < NUM_LEDS; i++) {
    uint8_t v = sin8(t + i * scale);
    leds[dirIdx(i)] = modeColorAt(i, 0, v);
  }
}

// 6: Пульс от центра
void effectCenterPulse() {
  uint32_t s = stepAcc(accPulse, 6);
  static uint32_t t = 0;
  t += s;
  int center = NUM_LEDS / 2;
  for (int i = 0; i < NUM_LEDS; i++) {
    int dist = abs(i - center);
    uint8_t v = sin8(t - dist * scale);
    leds[i] = modeColorAt(i, 0, v);
  }
}

// 7: Случайный градиент
void effectRandomGradient() {
  static CRGB c1, c2;
  static uint32_t timer = 0;
  static bool init = false;

  if (colorMode == 2) {
    // Палитровый градиент со сдвигом
    uint32_t s = stepAcc(accGradientShift, 1);
    static uint16_t shift = 0;
    shift += s;
    for (int i = 0; i < NUM_LEDS; i++) {
      leds[i] = paletteColor(i, shift, 255);
    }
    return;
  }

  if (!init) {
    c1 = staticColor(255);
    c2 = staticColor(255);
    init = true;
  }
  fill_gradient_RGB(leds, 0, c1, NUM_LEDS - 1, c2);
  timer += stepAcc(accGradient, 1);
  if (timer > 100) {
    timer = 0;
    c1 = c2;
    c2 = staticColor(255);
  }
}

// ==================== ВЕБ-СТРАНИЦА ====================
String getHTML() {
  String html = "<!DOCTYPE html><html><head><meta charset='UTF-8'>";
  html += "<meta name='viewport' content='width=device-width,initial-scale=1'>";
  html += "<title>LED Control</title><style>";
  html += "body{font-family:Arial;background:#111;color:#eee;text-align:center;padding:20px;}";
  html += "select,input[type=range],input[type=color]{margin:6px;padding:6px;border-radius:6px;border:none;}";
  html += ".box{background:#222;padding:20px;border-radius:12px;max-width:460px;margin:auto;}";
  html += "hr{border:1px solid #333;margin:15px 0;}";
  html += "label{display:block;margin-top:8px;}";
  html += "</style></head><body><div class='box'>";
  html += "<h2>WS2812 Control</h2>";

  html += "<label>Эффект:</label><select id='effect' onchange='setEffect(this.value)'>";
  const char* names[] = {"Цвет","Циклон","Мерцание","Дыхание",
                         "Конфетти","Волна","Пульс от центра","Случайный градиент"};
  for (int i = 0; i < 8; i++) {
    html += "<option value='" + String(i) + "'" + String(currentEffect == i ? " selected" : "") + ">" + names[i] + "</option>";
  }
  html += "</select><hr>";

  html += "<label>Яркость: <span id='bval'>" + String(currentBrightness) + "</span></label>";
  html += "<input type='range' min='0' max='255' value='" + String(currentBrightness) + "' oninput='setBright(this.value)'><hr>";

  html += "<label>Цвет:</label><input type='color' id='color' value='#" + String(currentR, HEX) + String(currentG, HEX) + String(currentB, HEX) + "' onchange='setColor(this.value)'><hr>";

  html += "<label>Цветовой режим:</label><select id='colorMode' onchange='setColorMode(this.value)'>";
  html += "<option value='0'" + String(colorMode == 0 ? " selected" : "") + ">Статичный цвет</option>";
  html += "<option value='1'" + String(colorMode == 1 ? " selected" : "") + ">Радуга (авто-тон)</option>";
  html += "<option value='2'" + String(colorMode == 2 ? " selected" : "") + ">Палитра</option>";
  html += "</select><hr>";

  html += "<label>Палитра:</label><select id='palette' onchange='setPalette(this.value)'>";
  const char* pnames[] = {"Rainbow","RainbowStripe","Cloud","Party","Lava","Ocean","Fireplace (тёплая)"};
  for (int i = 0; i < 7; i++) {
    html += "<option value='" + String(i) + "'" + String(paletteIndex == i ? " selected" : "") + ">" + pnames[i] + "</option>";
  }
  html += "</select><hr>";

  html += "<label>Скорость: <span id='sval'>" + String(speed) + "</span>%</label>";
  html += "<input type='range' min='1' max='200' value='" + String(speed) + "' oninput='setSpeed(this.value)'><hr>";

  html += "<label>Масштаб: <span id='scval'>" + String(scale) + "</span></label>";
  html += "<input type='range' min='1' max='50' value='" + String(scale) + "' oninput='setScale(this.value)'><hr>";

  html += "<label>Насыщенность: <span id='satval'>" + String(saturation) + "</span></label>";
  html += "<input type='range' min='0' max='255' value='" + String(saturation) + "' oninput='setSat(this.value)'><hr>";

  html += "<label>Плавность (шлейф): <span id='fval'>" + String(fadeAmount) + "</span></label>";
  html += "<input type='range' min='0' max='255' value='" + String(fadeAmount) + "' oninput='setFade(this.value)'><hr>";

  html += "<label><input type='checkbox' id='dir' " + String(direction ? "checked" : "") + " onchange='setDir(this.checked)'> Реверс направления</label>";

  html += "</div><script>";
  html += "function q(u){fetch(u);}";
  html += "function setEffect(v){q('/effect?val='+v);}";
  html += "function setBright(v){document.getElementById('bval').innerText=v;q('/bright?val='+v);}";
  html += "function setColor(c){let r=parseInt(c.substr(1,2),16),g=parseInt(c.substr(3,2),16),b=parseInt(c.substr(5,2),16);q('/color?r='+r+'&g='+g+'&b='+b);}";
  html += "function setColorMode(v){q('/colorMode?val='+v);}";
  html += "function setPalette(v){q('/palette?val='+v);}";
  html += "function setSpeed(v){document.getElementById('sval').innerText=v;q('/speed?val='+v);}";
  html += "function setScale(v){document.getElementById('scval').innerText=v;q('/scale?val='+v);}";
  html += "function setSat(v){document.getElementById('satval').innerText=v;q('/sat?val='+v);}";
  html += "function setFade(v){document.getElementById('fval').innerText=v;q('/fade?val='+v);}";
  html += "function setDir(v){q('/dir?val='+(v?1:0));}";
  html += "</script></body></html>";
  return html;
}

// ==================== ОБРАБОТЧИКИ ====================
void handleRoot() { server.send(200, "text/html", getHTML()); }
void handleEffect() { if (server.hasArg("val")) currentEffect = server.arg("val").toInt(); server.send(200, "text/plain", "OK"); }
void handleBright() { if (server.hasArg("val")) { currentBrightness = server.arg("val").toInt(); FastLED.setBrightness(currentBrightness); } server.send(200, "text/plain", "OK"); }
void handleColor() { if (server.hasArg("r") && server.hasArg("g") && server.hasArg("b")) { currentR = server.arg("r").toInt(); currentG = server.arg("g").toInt(); currentB = server.arg("b").toInt(); } server.send(200, "text/plain", "OK"); }
void handleColorMode() { if (server.hasArg("val")) colorMode = server.arg("val").toInt(); server.send(200, "text/plain", "OK"); }
void handlePalette() { if (server.hasArg("val")) { paletteIndex = server.arg("val").toInt(); currentPalette = palettes[paletteIndex]; } server.send(200, "text/plain", "OK"); }
void handleSpeed() { if (server.hasArg("val")) speed = constrain(server.arg("val").toInt(), 1, 200); server.send(200, "text/plain", "OK"); }
void handleScale() { if (server.hasArg("val")) scale = constrain(server.arg("val").toInt(), 1, 50); server.send(200, "text/plain", "OK"); }
void handleSat() { if (server.hasArg("val")) saturation = constrain(server.arg("val").toInt(), 0, 255); server.send(200, "text/plain", "OK"); }
void handleFade() { if (server.hasArg("val")) fadeAmount = constrain(server.arg("val").toInt(), 0, 255); server.send(200, "text/plain", "OK"); }
void handleDir() { if (server.hasArg("val")) direction = server.arg("val").toInt() ? 1 : 0; server.send(200, "text/plain", "OK"); }

// ==================== SETUP ====================
void setup() {
  Serial.begin(115200);
  delay(1000);

  FastLED.addLeds<LED_TYPE, LED_PIN, COLOR_ORDER>(leds, NUM_LEDS);
  FastLED.setBrightness(currentBrightness);
  FastLED.setMaxPowerInVoltsAndMilliamps(5, 3000);

  initPalettes();

  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);
  Serial.print("Connecting to WiFi");
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 20) { delay(500); Serial.print("."); attempts++; }
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\nConnected! IP: " + WiFi.localIP().toString());
  } else {
    Serial.println("\nWiFi failed. Starting AP...");
    WiFi.mode(WIFI_AP);
    WiFi.softAP("LED-Control", "12345678");
    Serial.println("AP IP: " + WiFi.softAPIP().toString());
  }

  server.on("/", handleRoot);
  server.on("/effect", handleEffect);
  server.on("/bright", handleBright);
  server.on("/color", handleColor);
  server.on("/colorMode", handleColorMode);
  server.on("/palette", handlePalette);
  server.on("/speed", handleSpeed);
  server.on("/scale", handleScale);
  server.on("/sat", handleSat);
  server.on("/fade", handleFade);
  server.on("/dir", handleDir);
  server.begin();
  Serial.println("HTTP server started");
}

// ==================== LOOP ====================
void loop() {
  server.handleClient();

  if (millis() - lastFrame > 20) {
    lastFrame = millis();

    switch (currentEffect) {
      case 0: effectSolid(); break;
      case 1: effectPendulum(); break;
      case 2: effectTwinkle(); break;
      case 3: effectBreath(); break;
      case 4: effectConfetti(); break;
      case 5: effectWave(); break;
      case 6: effectCenterPulse(); break;
      case 7: effectRandomGradient(); break;
      default: effectSolid(); break;
    }

    FastLED.show();
  }
}