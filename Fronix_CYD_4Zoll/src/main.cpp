#include <Arduino.h>
#include <LovyanGFX.hpp>

// =========================================================================
// 1. DISPLAY KONFIGURATION FÜR 4,0" CYD (ST7796, 480x320 Querformat)
// =========================================================================
class LGFX : public lgfx::LGFX_Device {
  lgfx::Panel_ST7796  _panel_instance;
  lgfx::Bus_SPI       _bus_instance;
  lgfx::Light_PWM     _light_instance;

public:
  LGFX(void) {
    {
      auto cfg = _bus_instance.config();
      cfg.spi_host    = HSPI_HOST;
      cfg.spi_mode    = 0;
      cfg.freq_write  = 40000000;
      cfg.freq_read   = 16000000;
      cfg.spi_3wire   = true;
      cfg.use_lock    = true;
      cfg.dma_channel = SPI_DMA_CH_AUTO;
      cfg.pin_sclk    = 14;
      cfg.pin_mosi    = 13;
      cfg.pin_miso    = 12;
      cfg.pin_dc      = 2;
      _bus_instance.config(cfg);
      _panel_instance.setBus(&_bus_instance);
    }
    {
      auto cfg = _panel_instance.config();
      cfg.pin_cs           = 15;
      cfg.pin_rst          = -1;
      cfg.pin_busy         = -1;
      cfg.panel_width      = 320;
      cfg.panel_height     = 480;
      cfg.offset_x         = 0;
      cfg.offset_y         = 0;
      cfg.offset_rotation  = 0;
      cfg.dummy_read_pixel = 8;
      cfg.dummy_read_bits  = 1;
      cfg.readable         = true;
      cfg.invert           = false;
      cfg.rgb_order        = false;
      cfg.dlen_16bit       = false;
      cfg.bus_shared       = true;
      _panel_instance.config(cfg);
    }
    {
      auto cfg = _light_instance.config();
      cfg.pin_bl      = 27;
      cfg.invert      = false;
      cfg.freq        = 44100;
      cfg.pwm_channel = 7;
      _light_instance.config(cfg);
      _panel_instance.setLight(&_light_instance);
    }
    setPanel(&_panel_instance);
  }
};

LGFX tft;
LGFX_Sprite boxSprite(&tft);

// =========================================================================
// 2. FARBPALETTE & DATENSTRUKTUR
// =========================================================================
#define COL_BG         0x0841 // Tiefes Anthrazit
#define COL_CARD       0x18E3 // Kachel-Dunkelgrau
#define COL_CARD_EDIT  0x2945 // Aufgehellte Kachel im Edit-Modus
#define COL_BORDER     0x39E7 // Dezenter Rahmen
#define COL_TEXT       0xFFFF // Weiß
#define COL_MUTED      0x9CD3 // Hellgrau
#define COL_CYAN       0x07FF // Z-Achse
#define COL_ORANGE     0xFD20 // X-Achse
#define COL_GREEN      0x07E0 // Vorschub / Aktiv
#define COL_YELLOW     0xFFE0 // Edit-Markierung & Werkzeugspitze
#define COL_RED        0xF800 // Stopp / Warnung
#define COL_PART       0x4A69 // Werkstück-Füllung (Stahlblau/Grau)

struct ElsData {
  bool   setupMode   = false;
  String setupTitle  = "";
  String setupValStr = "";
  float  setupStep   = 0.10;

  float posZ         = 0.0;
  float targetZ      = 0.0;
  float posX         = 0.0;
  float targetX      = 0.0;
  float feed         = 0.10;
  float rpm          = 0.0;
  float deg          = 0.0;
  int   xMode        = 0;
  int   gearMove     = 0;
  float hrStep       = 0.10;
  bool  pingPong     = false;
  bool  digits3      = false;
  int   editFlag     = 0; // 0=Aus, 1=Ziel Z, 2=Ziel X, 3=Vorschub

  // Kegel- & Kugelmaße für Live-Vorschau
  float taperStartD  = 20.0;
  float taperEndD    = 10.0;
  float taperLen     = 25.0;
  float sphereDia    = 20.0;

  unsigned long lastRx = 0;
} els;

String rxBuffer = "";

// =========================================================================
// 3. HILFSFUNKTIONEN ZUM ZEICHNEN (FLACKERFREI ÜBER SPRITE)
// =========================================================================
String getModeName(int m) {
  switch (m) {
    case 0: return "MANUELL Z+X";
    case 1: return "PLANZUG X";
    case 2: return "KEGEL Z+X";
    case 3: return "AUTO-ZYKLUS";
    case 4: return "SPINNER / KUGEL";
    default: return "ELS 2-ACHS";
  }
}

uint16_t getModeColor(int m) {
  switch (m) {
    case 1: return COL_ORANGE;
    case 2: return 0x05FF;
    case 3: return COL_GREEN;
    case 4: return 0xF81F;
    default: return COL_CYAN;
  }
}

void drawHeader() {
  boxSprite.createSprite(480, 38);
  boxSprite.fillSprite(COL_BG);
  boxSprite.fillRoundRect(4, 2, 472, 34, 6, COL_CARD);

  uint16_t mCol = getModeColor(els.xMode);
  boxSprite.fillRoundRect(10, 6, 155, 26, 5, mCol);
  boxSprite.setTextColor(0x0000);
  boxSprite.setTextDatum(MC_DATUM);
  boxSprite.setFont(&fonts::Font2);
  boxSprite.drawString(getModeName(els.xMode), 87, 19);

  boxSprite.setTextColor(COL_TEXT);
  boxSprite.setTextDatum(ML_DATUM);
  char stepBuf[24];
  snprintf(stepBuf, sizeof(stepBuf), "HR: %.2f mm", els.hrStep);
  boxSprite.drawString(stepBuf, 178, 19);

  if (els.pingPong) {
    boxSprite.fillRoundRect(272, 8, 52, 22, 4, COL_YELLOW);
    boxSprite.setTextColor(0x0000);
    boxSprite.setTextDatum(MC_DATUM);
    boxSprite.drawString("P-PONG", 298, 19);
  }

  boxSprite.setTextColor(COL_CYAN);
  boxSprite.setTextDatum(MR_DATUM);
  char spBuf[32];
  snprintf(spBuf, sizeof(spBuf), "%4.0f UPM | %3.0f\xB0", els.rpm, els.deg);
  boxSprite.drawString(spBuf, 466, 19);

  boxSprite.pushSprite(0, 0);
  boxSprite.deleteSprite();
}

void drawAxisCard(int x, int y, int w, const char* label, const char* unit, float pos, float target, uint16_t accentCol, bool isEditing, bool blinkPhase) {
  const int h = 196;
  boxSprite.createSprite(w, h);
  boxSprite.fillSprite(COL_BG);

  bool highlight  = isEditing && blinkPhase;
  uint16_t bg     = isEditing ? COL_CARD_EDIT : COL_CARD;
  uint16_t border = highlight ? COL_YELLOW : (isEditing ? accentCol : COL_BORDER);

  boxSprite.fillRoundRect(0, 0, w, h, 8, bg);
  boxSprite.drawRoundRect(0, 0, w, h, 8, border);
  if (isEditing) boxSprite.drawRoundRect(1, 1, w - 2, h - 2, 7, border);

  // Achsen-Titel
  boxSprite.setTextDatum(TL_DATUM);
  boxSprite.setFont(&fonts::Font4);
  boxSprite.setTextColor(accentCol);
  boxSprite.drawString(label, 10, 10);

  if (w >= 200) {
    boxSprite.setTextDatum(TR_DATUM);
    boxSprite.setFont(&fonts::Font2);
    boxSprite.setTextColor(COL_MUTED);
    boxSprite.drawString(unit, w - 10, 15);
  }

  // Haupt-Positionswert
  char posBuf[20];
  if (els.digits3) snprintf(posBuf, sizeof(posBuf), "%.3f", pos);
  else             snprintf(posBuf, sizeof(posBuf), "%.2f", pos);

  boxSprite.setTextDatum(MR_DATUM);
  if (w >= 200) {
    boxSprite.setFont(&fonts::Font7);
  } else {
    boxSprite.setFont(&fonts::Font4);
    boxSprite.setTextSize(1.5);
  }
  boxSprite.setTextColor(COL_TEXT);
  boxSprite.drawString(posBuf, w - 10, 95);
  boxSprite.setTextSize(1);

  // Trennlinie & Zielwert unten
  boxSprite.drawFastHLine(10, 146, w - 20, COL_BORDER);
  boxSprite.setTextDatum(ML_DATUM);
  boxSprite.setFont(&fonts::Font2);
  boxSprite.setTextColor(isEditing ? COL_YELLOW : COL_MUTED);
  boxSprite.drawString(w >= 200 ? (isEditing ? "ZIEL EDIT:" : "ZIEL:") : "Z:", 10, 171);

  char tgtBuf[20];
  if (w >= 200) {
    if (els.digits3) snprintf(tgtBuf, sizeof(tgtBuf), "%.3f mm", target);
    else             snprintf(tgtBuf, sizeof(tgtBuf), "%.2f mm", target);
    boxSprite.setFont(&fonts::Font4);
  } else {
    if (els.digits3) snprintf(tgtBuf, sizeof(tgtBuf), "%.3f", target);
    else             snprintf(tgtBuf, sizeof(tgtBuf), "%.2f", target);
    boxSprite.setFont(&fonts::Font2);
  }

  boxSprite.setTextDatum(MR_DATUM);
  boxSprite.setTextColor(isEditing ? (blinkPhase ? COL_YELLOW : COL_TEXT) : accentCol);
  boxSprite.drawString(tgtBuf, w - 10, 171);

  boxSprite.pushSprite(x, y);
  boxSprite.deleteSprite();
}

// =========================================================================
// LIVE-VORSCHAUGRAFIK (DRAUFSICHT: FUTTER LINKS, MEISSEL UNTEN / VORNE)
// =========================================================================
void drawPreviewCard(int x, int y, int w) {
  const int h = 196;
  boxSprite.createSprite(w, h);
  boxSprite.fillSprite(COL_BG);

  uint16_t accent = getModeColor(els.xMode);
  boxSprite.fillRoundRect(0, 0, w, h, 8, COL_CARD);
  boxSprite.drawRoundRect(0, 0, w, h, 8, accent);

  // Titel oben
  boxSprite.setTextDatum(TC_DATUM);
  boxSprite.setFont(&fonts::Font2);
  boxSprite.setTextColor(accent);
  boxSprite.drawString(els.xMode == 2 ? "KEGEL-VORSCHAU" : "KUGEL-VORSCHAU", w / 2, 8);

  int cy = 80; // Drehachse (Mittellinie)



//******************************************************************************** */

  if (els.xMode == 2) {
    // --- KEGEL-GEOMETRIE ---
    // Setup-Werte: Start-D = 5 mm (rechts an der Spitze), End-D = 20 mm (links am Futter)
    float dRight = max(1.0f, els.taperStartD); // Spitze rechts (Z = 0)
    float dLeft  = max(1.0f, els.taperEndD);   // Dicke Seite links am Futter (Z = -L)
    float len    = max(1.0f, els.taperLen);
    float maxD   = max(dLeft, dRight);

    int xLeft  = 28;     // Z = -len (Futterseite links)
    int xRight = w - 26; // Z = 0 (Spitze rechts)
    int rLeft  = max(5, (int)round((dLeft  / maxD) * 34.0f));
    int rRight = max(5, (int)round((dRight / maxD) * 34.0f));

    // Futter-Andeutung links
    boxSprite.fillRect(8, cy - 38, 18, 76, 0x2945);
    boxSprite.drawRect(8, cy - 38, 18, 76, COL_MUTED);

    // Kegelstumpf als gefülltes Trapez (dick links am Futter, dünn rechts an der Spitze)
    boxSprite.fillTriangle(xLeft, cy - rLeft, xRight, cy - rRight, xRight, cy + rRight, COL_PART);
    boxSprite.fillTriangle(xLeft, cy - rLeft, xLeft, cy + rLeft, xRight, cy + rRight, COL_PART);
    boxSprite.drawLine(xLeft, cy - rLeft, xRight, cy - rRight, COL_TEXT);
    boxSprite.drawLine(xLeft, cy + rLeft, xRight, cy + rRight, COL_TEXT);
    boxSprite.drawLine(xLeft, cy - rLeft, xLeft, cy + rLeft, COL_TEXT);
    boxSprite.drawLine(xRight, cy - rRight, xRight, cy + rRight, COL_TEXT);

    // Mittellinie
    for (int lx = 10; lx < w - 10; lx += 8) {
      boxSprite.drawFastHLine(lx, cy, 4, COL_MUTED);
    }

    // Live-Werkzeugposition 1:1 aus Z und X:
    // X = 0 liegt außen auf dem großen Durchmesser (cy + rLeft).
    // Negatives X (-15) ist die dünne Spitze (cy + rRight).
    // Positives X (+1) hebt außen nach unten/vorne ab!
    float prog = constrain((-els.posZ) / len, -0.15f, 1.05f);
    int toolX  = xRight - (int)round(prog * (xRight - xLeft));
    int xPx    = (int)round((els.posX / maxD) * 34.0f);
    int toolY  = constrain(cy + rLeft - xPx, cy + 2, cy + 48);

    // Drehmeißel von unten (vorne) an die Position zeichnen
    boxSprite.fillTriangle(toolX, toolY, toolX - 6, toolY + 16, toolX + 6, toolY + 16, COL_YELLOW);
    boxSprite.fillCircle(toolX, toolY, 3, COL_RED);

    // Maße unten einblenden
    boxSprite.drawFastHLine(10, 146, w - 20, COL_BORDER);
    boxSprite.setTextDatum(TL_DATUM);
    boxSprite.setTextColor(COL_TEXT);
    char b1[28];
    char b2[28];
    snprintf(b1, sizeof(b1), "\xD8 %.1f -> %.1f mm", dRight, dLeft);
    snprintf(b2, sizeof(b2), "Laenge L: %.1f mm", len);
    boxSprite.drawString(b1, 10, 154);
    boxSprite.setTextColor(COL_CYAN);
    boxSprite.drawString(b2, 10, 173);


//*******************************************************************







} else {
// --- KUGEL / PROPELLERSPINNER-GEOMETRIE ---
float dia = max(2.0f, els.sphereDia);
float rad = dia / 2.0f;
int Rpx   = 36;         // Radius in Pixeln
int cx    = w / 2 - 14; // Kugelmittelpunkt (Z = -R)
int xTip  = cx + Rpx;   // Spitze rechts (Z = 0, X = 0)
// Futter-Andeutung links
boxSprite.fillRect(8, cy - 38, 18, 76, 0x2945);
boxSprite.drawRect(8, cy - 38, 18, 76, COL_MUTED);
boxSprite.fillRect(26, cy - Rpx, cx - 26, Rpx * 2, COL_PART);
// Halbkugel / Spinner gefüllt zeichnen
for (int dx = 0; dx <= Rpx; dx++) {
int hSlice = (int)round(sqrt((double)(Rpx * Rpx - dx * dx)));
boxSprite.drawFastVLine(cx + dx, cy - hSlice, hSlice * 2, COL_PART);
}
boxSprite.drawCircle(cx, cy, Rpx, COL_TEXT);
boxSprite.fillRect(26, cy - Rpx - 1, cx - 26, Rpx * 2 + 3, COL_PART);
boxSprite.drawFastHLine(26, cy - Rpx, cx - 26, COL_TEXT);
boxSprite.drawFastHLine(26, cy + Rpx, cx - 26, COL_TEXT);
boxSprite.drawFastVLine(cx, cy - Rpx, Rpx * 2, COL_BORDER);
// Mittellinie
for (int lx = 10; lx < w - 10; lx += 8) {
boxSprite.drawFastHLine(lx, cy, 4, COL_MUTED);
}
// Live-Werkzeugposition unten (vorne bei Ihnen) auf dem unteren Viertelkreis:
int toolX, toolY;
if (els.posZ > 0.0f) {
float zPre = constrain(els.posZ / rad, 0.0f, 0.4f);
toolX = xTip + (int)round(zPre * Rpx);
toolY = cy + (int)round(constrain(abs(els.posX) / dia, 0.0f, 1.2f) * Rpx);
} else {
float zNorm = constrain(abs(els.posZ) / rad, 0.0f, 1.0f);
float xNorm = constrain(abs(els.posX) / dia, 0.0f, 1.2f);
toolX = xTip - (int)round(zNorm * Rpx);
toolY = cy + (int)round(xNorm * Rpx);
}
// Drehmeißel von unten (vorne) an die Kugelkontur zeichnen
boxSprite.fillTriangle(toolX, toolY, toolX + 6, toolY + 16, toolX + 14, toolY + 10, COL_YELLOW);
boxSprite.fillCircle(toolX, toolY, 3, COL_RED);
// Maße unten einblenden
boxSprite.drawFastHLine(10, 146, w - 20, COL_BORDER);
boxSprite.setTextDatum(TL_DATUM);
boxSprite.setTextColor(COL_TEXT);
char b1[28];
char b2[28];
snprintf(b1, sizeof(b1), "Kugel \xD8: %.2f mm", dia);
snprintf(b2, sizeof(b2), "Radius R: %.2f mm", rad);
boxSprite.drawString(b1, 10, 154);
boxSprite.setTextColor(accent);
boxSprite.drawString(b2, 10, 173);
}
boxSprite.pushSprite(x, y);
boxSprite.deleteSprite();
}
void drawBottomBar(bool blinkPhase) {
boxSprite.createSprite(480, 74);
boxSprite.fillSprite(COL_BG);
// Linke Kachel: Steigung / Vorschub
bool editFeed = (els.editFlag == 3);
uint16_t feedBorder = (editFeed && blinkPhase) ? COL_YELLOW : (editFeed ? COL_GREEN : COL_BORDER);
boxSprite.fillRoundRect(4, 2, 232, 68, 8, editFeed ? COL_CARD_EDIT : COL_CARD);
boxSprite.drawRoundRect(4, 2, 232, 68, 8, feedBorder);
boxSprite.setTextDatum(TL_DATUM);
boxSprite.setFont(&fonts::Font2);
boxSprite.setTextColor(editFeed ? COL_YELLOW : COL_MUTED);
boxSprite.drawString(editFeed ? "STEIGUNG EDIT:" : "VORSCHUB / STEIGUNG", 16, 10);
char feedBuf[24];
snprintf(feedBuf, sizeof(feedBuf), "%.2f mm/U", els.feed);
boxSprite.setTextDatum(BL_DATUM);
boxSprite.setFont(&fonts::Font4);
boxSprite.setTextColor(editFeed ? (blinkPhase ? COL_YELLOW : COL_TEXT) : COL_GREEN);
boxSprite.drawString(feedBuf, 16, 62);
// Rechte Kachel: Status-Anzeige
bool connected = (millis() - els.lastRx < 1500);
uint16_t stBg = COL_CARD;
uint16_t stCol = COL_GREEN;
const char* stText = "BEREIT";
if (!connected) {
stCol = COL_RED;
stText = "OFFLINE";
} else if (els.gearMove != 0) {
stBg = 0x0320;
stCol = COL_GREEN;
stText = "VORSCHUB AKTIV";
}
boxSprite.fillRoundRect(244, 2, 232, 68, 8, stBg);
boxSprite.drawRoundRect(244, 2, 232, 68, 8, stCol);
boxSprite.setTextDatum(TL_DATUM);
boxSprite.setFont(&fonts::Font2);
boxSprite.setTextColor(COL_MUTED);
boxSprite.drawString("SYSTEMSTATUS", 256, 10);
boxSprite.setClipRect(250, 28, 220, 38);
boxSprite.setTextDatum(MC_DATUM);
boxSprite.setFont(&fonts::Font4);
if (boxSprite.textWidth(stText) > 212) {
boxSprite.setFont(&fonts::Font2);
}
boxSprite.setTextColor(stCol);
boxSprite.drawString(stText, 360, 48);
boxSprite.clearClipRect();
boxSprite.pushSprite(0, 244);
boxSprite.deleteSprite();
}
void drawSetupScreen() {
// 1. Kopfzeile Setup
boxSprite.createSprite(480, 56);
boxSprite.fillSprite(COL_BG);
boxSprite.fillRoundRect(10, 8, 460, 42, 8, COL_ORANGE);
boxSprite.setTextDatum(MC_DATUM);
boxSprite.setFont(&fonts::Font4);
boxSprite.setTextColor(0x0000);
boxSprite.drawString("MASCHINEN-SETUP", 240, 29);
boxSprite.pushSprite(0, 0);
boxSprite.deleteSprite();
// 2a. Hauptkarte obere Hälfte: Parameter-Titel
boxSprite.createSprite(480, 102);
boxSprite.fillSprite(COL_BG);
boxSprite.fillRoundRect(10, 4, 460, 194, 10, COL_CARD);
boxSprite.drawRoundRect(10, 4, 460, 194, 10, COL_ORANGE);
boxSprite.setTextDatum(MC_DATUM);
boxSprite.setFont(&fonts::Font4);
boxSprite.setTextColor(COL_CYAN);
boxSprite.drawString(els.setupTitle, 240, 48);
boxSprite.pushSprite(0, 56);
boxSprite.deleteSprite();
// 2b. Hauptkarte untere Hälfte: Großer Einstellwert
boxSprite.createSprite(480, 102);
boxSprite.fillSprite(COL_BG);
boxSprite.fillRoundRect(10, -98, 460, 194, 10, COL_CARD);
boxSprite.drawRoundRect(10, -98, 460, 194, 10, COL_ORANGE);
boxSprite.setTextDatum(MC_DATUM);
boxSprite.setFont(&fonts::Font4);
boxSprite.setTextSize(2);
boxSprite.setTextColor(COL_TEXT);
boxSprite.drawString(els.setupValStr, 240, 32);
boxSprite.setTextSize(1);
boxSprite.pushSprite(0, 158);
boxSprite.deleteSprite();
// 3. Fußzeile Bedienungshinweis
boxSprite.createSprite(480, 60);
boxSprite.fillSprite(COL_BG);
boxSprite.fillRoundRect(10, 4, 460, 44, 8, COL_CARD);
boxSprite.setTextDatum(MC_DATUM);
boxSprite.setFont(&fonts::Font2);
boxSprite.setTextColor(COL_MUTED);
char footBuf[64];
snprintf(footBuf, sizeof(footBuf), "Schritt: %.2f   |   Taste 4 lang = Speichern & Beenden", els.setupStep);
boxSprite.drawString(footBuf, 240, 26);
boxSprite.pushSprite(0, 260);
boxSprite.deleteSprite();
}
// =========================================================================
// 4. PARSER FÜR SERIELLE TELEGRAMME VON DER ELS
// =========================================================================
void parseLine(String line) {
line.trim();
if (!line.startsWith("ELS;")) return;
els.lastRx = millis();
if (line.startsWith("ELS;SETUP;")) {
els.setupMode = true;
int p1 = line.indexOf(';', 10);
int p2 = line.indexOf(';', p1 + 1);
if (p1 > 0 && p2 > p1) {
els.setupTitle  = line.substring(10, p1);
els.setupValStr = line.substring(p1 + 1, p2);
els.setupStep   = line.substring(p2 + 1).toFloat();
}
return;
}
if (line.startsWith("ELS;RUN;")) {
els.setupMode = false;
String rest = line.substring(8);
float vals[17] = {0};
int idx = 0;
int start = 0;
while (idx < 17) {
int sep = rest.indexOf(';', start);
if (sep == -1) {
vals[idx++] = rest.substring(start).toFloat();
break;
}
vals[idx++] = rest.substring(start, sep).toFloat();
start = sep + 1;
}
els.posZ        = vals[0];
els.targetZ     = vals[1];
els.posX        = vals[2];
els.targetX     = vals[3];
els.feed        = vals[4];
els.rpm         = vals[5];
els.deg         = vals[6];
els.xMode       = (int)vals[7];
els.gearMove    = (int)vals[8];
els.hrStep      = vals[9];
els.pingPong    = ((int)vals[10] == 1);
els.digits3     = ((int)vals[11] == 1);
els.editFlag    = (int)vals[12];
if (idx >= 17) {
els.taperStartD = vals[13];
els.taperEndD   = vals[14];
els.taperLen    = vals[15];
els.sphereDia   = vals[16];
}
}
}
// =========================================================================
// 5. SETUP & HAUPTSCHLEIFE
// =========================================================================
void setup() {
Serial.begin(115200);
Serial2.begin(115200, SERIAL_8N1, 22, 21);
tft.init();
tft.setRotation(1);
tft.setBrightness(255);
tft.fillScreen(COL_BG);
}
void loop() {
while (Serial2.available()) {
char c = (char)Serial2.read();
if (c == '\n') {
parseLine(rxBuffer);
rxBuffer = "";
} else if (c != '\r') {
rxBuffer += c;
}
}
while (Serial.available()) {
char c = (char)Serial.read();
if (c == '\n') {
parseLine(rxBuffer);
rxBuffer = "";
} else if (c != '\r') {
rxBuffer += c;
}
}
static unsigned long lastDraw = 0;
static bool lastSetupMode  = false;
static bool lastHasPreview = false;
if (millis() - lastDraw >= 60) {
lastDraw = millis();
bool blinkPhase = ((millis() / 500) % 2) == 0;
if (els.setupMode) {
if (!lastSetupMode) {
tft.fillScreen(COL_BG);
lastSetupMode = true;
}
drawSetupScreen();
} else {
bool hasPreview = (els.xMode == 2 || els.xMode == 4);
if (lastSetupMode) {
tft.fillScreen(COL_BG);
lastSetupMode = false;
lastHasPreview = hasPreview;
} else if (hasPreview != lastHasPreview) {
tft.fillRect(0, 38, 480, 206, COL_BG);
lastHasPreview = hasPreview;
}
drawHeader();
if (hasPreview) {
drawAxisCard(4,   42, 148, "Z-ACHSE", "mm", els.posZ, els.targetZ, COL_CYAN,   els.editFlag == 1, blinkPhase);
drawAxisCard(156, 42, 148, "X-ACHSE", "mm", els.posX, els.targetX, COL_ORANGE, els.editFlag == 2, blinkPhase);
drawPreviewCard(308, 42, 168);
} else {
drawAxisCard(4,   42, 232, "Z - ACHSE", "LAENGS (mm)", els.posZ, els.targetZ, COL_CYAN,   els.editFlag == 1, blinkPhase);
drawAxisCard(244, 42, 232, "X - ACHSE", "PLAN \xD8 (mm)", els.posX, els.targetX, COL_ORANGE, els.editFlag == 2, blinkPhase);
}
drawBottomBar(blinkPhase);
}
}
}