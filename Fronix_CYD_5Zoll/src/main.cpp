#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#define LGFX_USE_V1
#include <LovyanGFX.hpp>
#include <lgfx/v1/platforms/esp32s3/Panel_RGB.hpp>
#include <lgfx/v1/platforms/esp32s3/Bus_RGB.hpp>
#include "secrets.h"
#include "webpage.h"

WebServer server(80);

// =========================================================================
// 1. DISPLAY & TOUCH KONFIGURATION FÜR 5,0" ES3C50P (800x480 RGB + GT911)
// =========================================================================
class LGFX : public lgfx::LGFX_Device {
  lgfx::Bus_RGB      _bus_instance;
  lgfx::Panel_RGB    _panel_instance;
  lgfx::Light_PWM    _light_instance;
  lgfx::Touch_GT911  _touch_instance;

public:
  LGFX(void) {
    {
      auto cfg = _panel_instance.config();
      cfg.memory_width  = 800;
      cfg.memory_height = 480;
      cfg.panel_width   = 800;
      cfg.panel_height  = 480;
      cfg.offset_x      = 0;
      cfg.offset_y      = 0;
      _panel_instance.config(cfg);
    }
    {
      auto cfg = _panel_instance.config_detail();
      cfg.use_psram = 1;
      _panel_instance.config_detail(cfg);
    }
    {
      auto cfg = _bus_instance.config();
      cfg.panel = &_panel_instance;

      cfg.pin_d0  = GPIO_NUM_8;
      cfg.pin_d1  = GPIO_NUM_3;
      cfg.pin_d2  = GPIO_NUM_46;
      cfg.pin_d3  = GPIO_NUM_9;
      cfg.pin_d4  = GPIO_NUM_1;

      cfg.pin_d5  = GPIO_NUM_5;
      cfg.pin_d6  = GPIO_NUM_6;
      cfg.pin_d7  = GPIO_NUM_7;
      cfg.pin_d8  = GPIO_NUM_15;
      cfg.pin_d9  = GPIO_NUM_16;
      cfg.pin_d10 = GPIO_NUM_4;

      cfg.pin_d11 = GPIO_NUM_14;
      cfg.pin_d12 = GPIO_NUM_21;
      cfg.pin_d13 = GPIO_NUM_47;
      cfg.pin_d14 = GPIO_NUM_48;
      cfg.pin_d15 = GPIO_NUM_45;

      cfg.pin_henable = GPIO_NUM_40;
      cfg.pin_vsync   = GPIO_NUM_41;
      cfg.pin_hsync   = GPIO_NUM_39;
      cfg.pin_pclk    = GPIO_NUM_42;
      cfg.freq_write  = 13000000;

      cfg.hsync_polarity    = 0;
      cfg.hsync_front_porch = 8;
      cfg.hsync_pulse_width = 4;
      cfg.hsync_back_porch  = 43;

      cfg.vsync_polarity    = 0;
      cfg.vsync_front_porch = 8;
      cfg.vsync_pulse_width = 4;
      cfg.vsync_back_porch  = 12;

      cfg.pclk_active_neg = 0;
      cfg.de_idle_high    = 0;
      cfg.pclk_idle_high  = 0;

      _bus_instance.config(cfg);
      _panel_instance.setBus(&_bus_instance);
    }
    {
      auto cfg = _light_instance.config();
      cfg.pin_bl      = GPIO_NUM_2;
      cfg.invert      = false;
      cfg.freq        = 44100;
      cfg.pwm_channel = 7;
      _light_instance.config(cfg);
      _panel_instance.setLight(&_light_instance);
    }
    {
      auto cfg = _touch_instance.config();
      cfg.x_min      = 0;
      cfg.x_max      = 800;
      cfg.y_min      = 0;
      cfg.y_max      = 480;
      cfg.pin_int    = -1;          // IO18 bleibt frei für UART2 RX
      cfg.pin_rst    = GPIO_NUM_38;
      cfg.bus_shared = false;
      cfg.offset_rotation = 0;
      cfg.i2c_port   = I2C_NUM_1;
      cfg.pin_sda    = GPIO_NUM_19;
      cfg.pin_scl    = GPIO_NUM_20;
      cfg.freq       = 400000;
      cfg.i2c_addr   = 0x14;
      _touch_instance.config(cfg);
      _panel_instance.setTouch(&_touch_instance);
    }
    setPanel(&_panel_instance);
  }
};

LGFX tft;
LGFX_Sprite boxSprite(&tft);

// =========================================================================
// 2. FARBPALETTE & DATENSTRUKTUREN
// =========================================================================
#define COL_BG         TFT_BLACK
#define COL_CARD       tft.color565(5, 20, 61)
#define COL_CARD_EDIT  tft.color565(18, 40, 6)
#define COL_BORDER     tft.color565(27, 57, 19)
#define COL_TEXT       TFT_WHITE
#define COL_MUTED      tft.color565(50, 30, 20)
#define COL_CYAN       TFT_CYAN
#define COL_ORANGE     TFT_ORANGE
#define COL_GREEN      TFT_GREEN
#define COL_YELLOW     TFT_YELLOW
#define COL_RED        TFT_RED
#define COL_PART       tft.color565(5, 50, 150)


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
  int   editFlag     = 0;

  float taperStartD  = 20.0;
  float taperEndD    = 10.0;
  float taperLen     = 25.0;
  float sphereDia    = 20.0;

  unsigned long lastRx = 0;
} els;

struct ContourStep {
  int   type;
  float dRight;
  float dLeft;
  float length;
};

#define MAX_STEPS 16
ContourStep jobSteps[MAX_STEPS];
int   jobStepCount   = 0;
float jobStockDia    = 25.0;
float jobFeed        = 0.10;
bool  jobRunning     = false;
int   jobCurrentIdx  = 0;
float jobAccumZ      = 0.0;
float jobStepStartZ  = 0.0;
unsigned long jobStepStartMs = 0;
bool  jobWaitStarted = false;

String rxBuffer = "";

struct ThreadItem {
  const char* norm;
  const char* name;
  float od;
  float pitch;
  float core;
  float depth;
};

const ThreadItem THREAD_LIST[] = {
  {"ISO", "M3",   3.00,  0.50, 2.50, 0.61},
  {"ISO", "M4",   4.00,  0.70, 3.30, 0.86},
  {"ISO", "M5",   5.00,  0.80, 4.20, 0.98},
  {"ISO", "M6",   6.00,  1.00, 5.00, 1.23},
  {"ISO", "M8",   8.00,  1.25, 6.80, 1.53},
  {"ISO", "M10",  10.00, 1.50, 8.50, 1.84},
  {"ISO", "M12",  12.00, 1.75, 10.20,2.15},
  {"ISO", "M14",  14.00, 2.00, 12.00,2.45},
  {"ISO", "M16",  16.00, 2.00, 14.00,2.45},
  {"ISO", "M20",  20.00, 2.50, 17.50,3.07},
  {"BSW", "1/8-40 BSW",  3.18,  0.64, 2.55, 0.81},
  {"BSW", "3/16-24 BSW", 4.76,  1.06, 3.70, 1.35},
  {"BSW", "1/4-20 BSW",  6.35,  1.27, 5.10, 1.63},
  {"BSW", "5/16-18 BSW", 7.94,  1.41, 6.50, 1.80},
  {"BSW", "3/8-16 BSW",  9.53,  1.59, 7.90, 2.03},
  {"BSW", "1/2-12 BSW",  12.70, 2.12, 10.50,2.71},
  {"BSW", "5/8-11 BSW",  15.88, 2.31, 13.50,2.96},
  {"BSW", "3/4-10 BSW",  19.05, 2.54, 16.50,3.25},
  {"UNC", "#6-32 UNC",     3.51,  0.79, 2.85, 0.97},
  {"UNC", "#8-32 UNC",     4.17,  0.79, 3.50, 0.97},
  {"UNC", "#10-24 UNC",    4.83,  1.06, 3.90, 1.30},
  {"UNC", "1/4-20 UNC",  6.35,  1.27, 5.10, 1.56},
  {"UNC", "5/16-18 UNC", 7.94,  1.41, 6.60, 1.73},
  {"UNC", "3/8-16 UNC",  9.53,  1.59, 8.00, 1.95},
  {"UNC", "1/2-13 UNC",  12.70, 1.95, 10.80,2.39},
  {"UNC", "5/8-11 UNC",  15.88, 2.31, 13.50,2.83},
  {"UNF", "#10-32 UNF",    4.83,  0.79, 4.10, 0.97},
  {"UNF", "1/4-28 UNF",  6.35,  0.91, 5.50, 1.11},
  {"UNF", "5/16-24 UNF", 7.94,  1.06, 6.90, 1.30},
  {"UNF", "3/8-24 UNF",  9.53,  1.06, 8.50, 1.30},
  {"UNF", "1/2-20 UNF",  12.70, 1.27, 11.50,1.56}
};

// =========================================================================
// 3. SEQUENZER & WEBSERVER-HANDLER
// =========================================================================
void sendToEls(String cmd) {
  Serial2.println(cmd);
  Serial.println(cmd);
}

void startNextContourStep() {
  if (jobCurrentIdx >= jobStepCount) {
    jobRunning = false;
    return;
  }

  if (jobCurrentIdx > 0) {
    char zBuf[40];
    snprintf(zBuf, sizeof(zBuf), "CMD;MOVE_Z;%.3f", jobAccumZ);
    sendToEls(String(zBuf));
    delay(1200);
  }

  jobStepStartZ = jobAccumZ;
  ContourStep &st = jobSteps[jobCurrentIdx];
  float zEnd = jobAccumZ - st.length;

  if (st.type == 0) {
    float tgtX = (jobStockDia - st.dRight);
    char buf[64];
    snprintf(buf, sizeof(buf), "CMD;CYL;%.3f;%.3f;%.2f", zEnd, tgtX, jobFeed);
    sendToEls(String(buf));
  } else {
    char buf[80];
    snprintf(buf, sizeof(buf), "CMD;TAPER;%.3f;%.3f;%.3f;%.3f;%.2f", st.dRight, st.dLeft, st.length, zEnd, jobFeed);
    sendToEls(String(buf));
  }

  jobAccumZ = zEnd;
  jobStepStartMs = millis();
  jobWaitStarted = false;
}

void processJobSequencer() {
  if (!jobRunning) return;

  if (!jobWaitStarted) {
    if (els.gearMove != 0) {
      jobWaitStarted = true;
    } else if (millis() - jobStepStartMs > 4000) {
      jobCurrentIdx++;
      startNextContourStep();
    }
    return;
  }

  if (els.gearMove == 0) {
    jobCurrentIdx++;
    if (jobCurrentIdx < jobStepCount) {
      delay(250);
      startNextContourStep();
    } else {
      jobRunning = false;
    }
  }
}

void handleRoot() {
  server.send_P(200, "text/html", INDEX_HTML);
}

void handleStatus() {
  char json[180];
  snprintf(json, sizeof(json), "{\"z\":%.3f,\"x\":%.3f,\"rpm\":%.1f,\"job\":%s,\"step\":%d,\"total\":%d,\"gear\":%d}",
           els.posZ, els.posX, els.rpm, jobRunning ? "true" : "false", jobCurrentIdx + 1, jobStepCount, els.gearMove);
  server.send(200, "application/json", json);
}

void handleStart() {
  jobStockDia = server.arg("stock").toFloat();
  jobFeed     = server.arg("feed").toFloat();
  float stepX = server.arg("stepx").toFloat();
  String raw  = server.arg("steps");

  if (stepX >= 0.01) {
    char sBuf[32];
    snprintf(sBuf, sizeof(sBuf), "CMD;STEP_X;%.2f", stepX);
    sendToEls(String(sBuf));
    delay(40);
  }

  jobStepCount = 0;
  int start = 0;
  while (jobStepCount < MAX_STEPS && start < (int)raw.length()) {
    int sep = raw.indexOf('|', start);
    String item = (sep == -1) ? raw.substring(start) : raw.substring(start, sep);
    int c1 = item.indexOf(',');
    int c2 = item.indexOf(',', c1 + 1);
    int c3 = item.indexOf(',', c2 + 1);
    if (c1 > 0 && c2 > c1 && c3 > c2) {
      jobSteps[jobStepCount].type   = item.substring(0, c1).toInt();
      jobSteps[jobStepCount].dRight = item.substring(c1 + 1, c2).toFloat();
      jobSteps[jobStepCount].dLeft  = item.substring(c2 + 1, c3).toFloat();
      jobSteps[jobStepCount].length = item.substring(c3 + 1).toFloat();
      jobStepCount++;
    }
    if (sep == -1) break;
    start = sep + 1;
  }

  if (jobStepCount > 0) {
    jobCurrentIdx = 0;
    jobAccumZ     = els.posZ;
    jobStepStartZ = els.posZ;
    jobRunning    = true;
    startNextContourStep();
  }
  server.send(200, "text/plain", "OK");
}

void handleStop() {
jobRunning = false;
sendToEls("CMD;STOP");
server.send(200, "text/plain", "STOPED");
}
void handleThread() {
float len   = server.arg("len").toFloat();
float depth = server.arg("depth").toFloat();
float pitch = server.arg("pitch").toFloat();
if (len > 0.1 && pitch > 0.01) {
jobRunning = false;
float tgtZ = els.posZ - len;
float tgtX = els.posX - abs(depth);
char buf[64];
snprintf(buf, sizeof(buf), "CMD;THREAD;%.3f;%.3f;%.2f", tgtZ, tgtX, pitch);
sendToEls(String(buf));
}
server.send(200, "text/plain", "OK");
}
void handleThreads() {
String norm = server.arg("norm");
String out = "";
int count = sizeof(THREAD_LIST) / sizeof(THREAD_LIST[0]);
for (int i = 0; i < count; i++) {
if (norm == THREAD_LIST[i].norm) {
if (out.length() > 0) out += "\n";
char line[96];
snprintf(line, sizeof(line), "%s;%.2f;%.2f;%.2f;%.2f",
THREAD_LIST[i].name, THREAD_LIST[i].od, THREAD_LIST[i].pitch, THREAD_LIST[i].core, THREAD_LIST[i].depth);
out += line;
}
}
server.send(200, "text/plain", out);
}
void handleRadius() {
float rad  = server.arg("r").toFloat();
int   conc = server.arg("c").toInt();
float fd   = server.arg("feed").toFloat();
if (rad >= 0.2) {
jobRunning = false;
char buf[64];
snprintf(buf, sizeof(buf), "CMD;RADIUS;%.2f;%d;%.2f", rad, conc, fd);
sendToEls(String(buf));
}
server.send(200, "text/plain", "OK");
}
void handleParting() {
float depth = server.arg("depth").toFloat();
float peck  = server.arg("peck").toFloat();
float fd    = server.arg("feed").toFloat();
if (depth >= 0.2) {
jobRunning = false;
char buf[64];
snprintf(buf, sizeof(buf), "CMD;PART;%.2f;%.2f;%.2f", depth, peck, fd);
sendToEls(String(buf));
}
server.send(200, "text/plain", "OK");
}
void handleJog() {
String axis = server.arg("axis");
float step  = server.arg("step").toFloat();
if ((axis == "Z" || axis == "X") && abs(step) > 0.0001) {
char buf[40];
snprintf(buf, sizeof(buf), "CMD;JOG;%s;%.3f", axis.c_str(), step);
sendToEls(String(buf));
}
server.send(200, "text/plain", "OK");
}
void handleZero() {
String axis = server.arg("axis");
if (axis == "Z") sendToEls("CMD;ZERO_Z");
else if (axis == "X") sendToEls("CMD;ZERO_X");
else if (axis == "GOTO_Z") sendToEls("CMD;GOTO_Z0");
else if (axis == "GOTO_X") sendToEls("CMD;GOTO_X0");
else if (axis == "GOTO") sendToEls("CMD;GOTO_ZERO");
else if (axis == "G28") sendToEls("CMD;G28");
else sendToEls("CMD;ZERO_ALL");
server.send(200, "text/plain", "OK");
}
void handleGcode() {
int   isG1  = server.arg("g1").toInt();
int   hasZ  = server.arg("hz").toInt();
float tgtZ  = server.arg("z").toFloat();
int   hasX  = server.arg("hx").toInt();
float tgtX  = server.arg("x").toFloat();
float fd    = server.arg("f").toFloat();
char buf[80];
snprintf(buf, sizeof(buf), "CMD;GCODE;%d;%d;%.3f;%d;%.3f;%.2f", isG1, hasZ, tgtZ, hasX, tgtX, fd);
sendToEls(String(buf));
server.send(200, "text/plain", "OK");
}
void setupWebServer() {
server.on("/", handleRoot);
server.on("/status", handleStatus);
server.on("/start", handleStart);
server.on("/stop", handleStop);
server.on("/thread", handleThread);
server.on("/threads", handleThreads);
server.on("/radius", handleRadius);
server.on("/parting", handleParting);
server.on("/jog", handleJog);
server.on("/zero", handleZero);
server.on("/gcode", handleGcode);
server.begin();
}
// =========================================================================
// 4. FLIMMERFREIE 800x480 ZEICHENROUTINEN (RAHMEN EINMALIG, ZAHLEN LIVE)
// =========================================================================
String getModeName(int m) {
  if (jobRunning) return "KONTUR-AUTO";
  switch (m) {
    case 0: return "MANUELL Z+X";
    case 1: return "PLANZUG X";
    case 2: return "KEGEL Z+X";
    case 3: return "AUTO-ZYKLUS";
    case 4: return "SPINNER / KUGEL";
    case 5: return "RADIUS / KEHLE";
    default: return "ELS 2-ACHS";
  }
}

uint16_t getModeColor(int m) {
  if (jobRunning) return COL_YELLOW;
  switch (m) {
    case 1: return COL_ORANGE;
    case 2: return tft.color565(0, 190, 255);
    case 3: return COL_GREEN;
    case 4: return tft.color565(255, 60, 200);
    case 5: return tft.color565(0, 230, 140);
    default: return COL_CYAN;
  }
}

bool uiFrameDrawn = false;

void drawStaticFrame() {
 tft.fillScreen(TFT_BLACK);

  // Header-Rahmen
  tft.fillRoundRect(6, 4, 788, 40, 8, COL_CARD);

  // Z-Karte Rahmen
  tft.fillRoundRect(6, 54, 264, 264, 10, COL_CARD);
  tft.drawRoundRect(6, 54, 264, 264, 10, COL_BORDER);
  tft.setTextDatum(TL_DATUM);
  tft.setFont(&fonts::Font4);
  tft.setTextColor(COL_TEXT);
  tft.drawString("Z - ACHSE", 20, 68);
  tft.setTextDatum(TR_DATUM);
  tft.setFont(&fonts::Font4);
  tft.setTextColor(COL_TEXT);
  tft.drawString("LAENGS", 256, 68);
  tft.drawFastHLine(20, 254, 236, COL_TEXT);

  // X-Karte Rahmen
  tft.fillRoundRect(276, 54, 264, 264, 10, COL_CARD);
  tft.drawRoundRect(276, 54, 264, 264, 10, COL_BORDER);
  tft.setTextDatum(TL_DATUM);
  tft.setFont(&fonts::Font4);
  tft.setTextColor(COL_TEXT);
  tft.drawString("X - ACHSE", 290, 68);
  tft.setTextDatum(TR_DATUM);
  tft.setFont(&fonts::Font4);
  tft.setTextColor(COL_TEXT);
  tft.drawString("PLAN", 526, 68);
  tft.drawFastHLine(290, 254, 236, COL_TEXT);

  // Vorschau-Karte Rahmen
  tft.fillRoundRect(546, 54, 244, 264, 10, COL_CARD);
  tft.drawRoundRect(546, 54, 244, 264, 10, COL_BORDER);
  tft.drawFastHLine(560, 254, 220, COL_BORDER);

  // Untere Status-Karten Rahmen
  tft.fillRoundRect(6, 326, 388, 64, 8, COL_CARD);
  tft.drawRoundRect(6, 326, 388, 64, 8, COL_BORDER);
  tft.fillRoundRect(406, 326, 388, 64, 8, COL_CARD);
  tft.drawRoundRect(406, 326, 388, 64, 8, COL_BORDER);

  // Touch-Buttons (einmalig zeichnen)
  uint16_t colZeroBtn = tft.color565(20, 100, 100);
  uint16_t colGotoBtn = tft.color565(20, 100, 100);
  uint16_t colStopBtn = tft.color565(150, 20, 20);

  struct TouchBtn { int x; int w; uint16_t bg; uint16_t fg; const char* lbl; };
  TouchBtn btns[5] = {
    {6,   148, colZeroBtn, COL_TEXT,   "Z == 0"},
    {162, 148, colZeroBtn, COL_TEXT,   "X == 0"},
    {318, 148, colGotoBtn, COL_TEXT,   "Z -> 0"},
    {474, 148, colGotoBtn, COL_TEXT,   "X -> 0"},
    {630, 164, colStopBtn, COL_TEXT,   "STOP"}
  };

  tft.setTextDatum(MC_DATUM);
  tft.setFont(&fonts::Font4);
  for (int i = 0; i < 5; i++) {
    tft.fillRoundRect(btns[i].x, 402, btns[i].w, 68, 10, btns[i].bg);
    //tft.drawRoundRect(btns[i].x, 402, btns[i].w, 68, 10, btns[i].fg);
    tft.setTextColor(btns[i].fg);
    tft.drawString(btns[i].lbl, btns[i].x + btns[i].w / 2, 437);
  }

  uiFrameDrawn = true;
}

void drawHeader() {
  if (!uiFrameDrawn) drawStaticFrame();

  static int lastMode = -99;
  static bool lastJob = false;
  if (els.xMode != lastMode || jobRunning != lastJob) {
    lastMode = els.xMode;
    lastJob = jobRunning;
    uint16_t mCol = getModeColor(els.xMode);
    tft.fillRoundRect(14, 9, 210, 30, 6, mCol);
    tft.setTextColor(TFT_BLACK, mCol);
    tft.setTextDatum(MC_DATUM);
    tft.setFont(&fonts::Font4);
    tft.drawString(getModeName(els.xMode), 119, 25);
  }

  tft.setTextDatum(ML_DATUM);
  tft.setFont(&fonts::Font4);
  tft.setTextPadding(230);
  if (WiFi.status() == WL_CONNECTED) {
    tft.setTextColor(COL_GREEN, COL_CARD);
    tft.drawString("WLAN: " + WiFi.localIP().toString(), 240, 24);
  } else if (WiFi.getMode() == WIFI_AP || WiFi.getMode() == WIFI_AP_STA) {
    tft.setTextColor(COL_YELLOW, COL_CARD);
    tft.drawString("AP: " + WiFi.softAPIP().toString(), 240, 24);
  } else {
    tft.setTextColor(COL_ORANGE, COL_CARD);
    tft.drawString("WLAN verbindet...", 240, 24);
  }

  tft.setTextColor(COL_CYAN, COL_CARD);
  tft.setTextDatum(MR_DATUM);
  tft.setFont(&fonts::Font4);
  tft.setTextPadding(240);
  char spBuf[36];
  snprintf(spBuf, sizeof(spBuf), "%4.0f UPM | %3.0f\xB0", els.rpm, els.deg);
  tft.drawString(spBuf, 772, 25);
  tft.setTextPadding(0);
}

void drawAxisCard(int x, int y, int w, const char* label, const char* unit, float pos, float target, uint16_t accentCol, bool isEditing, bool blinkPhase) {
  const int h = 264;
  uint16_t border = (isEditing && blinkPhase) ? COL_YELLOW : (isEditing ? accentCol : COL_BORDER);
  tft.drawRoundRect(x, y, w, h, 10, border);

  char posBuf[20];
  if (els.digits3) snprintf(posBuf, sizeof(posBuf), "%.3f", pos);
  else             snprintf(posBuf, sizeof(posBuf), "%.2f", pos);

  tft.setTextDatum(MR_DATUM);
  tft.setFont(&fonts::Font7);
  tft.setTextSize(1.25);
  tft.setTextColor(COL_TEXT, COL_CARD);
  tft.setTextPadding(w - 28);
  tft.drawString(posBuf, x + w - 14, y + 125);
  tft.setTextSize(1);

  tft.setTextDatum(ML_DATUM);
  tft.setFont(&fonts::Font4);
  tft.setTextColor(isEditing ? COL_CARD : COL_TEXT, COL_CARD);
  tft.setTextPadding(85);
  tft.drawString(isEditing ? "ZIEL EDIT:" : "ZIEL:", x + 14, y + 232);

  char tgtBuf[24];
  if (els.digits3) snprintf(tgtBuf, sizeof(tgtBuf), "%.3f mm", target);
  else             snprintf(tgtBuf, sizeof(tgtBuf), "%.2f mm", target);
  tft.setFont(&fonts::Font4);
  tft.setTextDatum(MR_DATUM);
  tft.setTextColor(isEditing ? (blinkPhase ? COL_CARD : COL_CARD) : accentCol, COL_CARD);
  tft.setTextPadding(150);
  tft.drawString(tgtBuf, x + w - 14, y + 232);
  tft.setTextPadding(0);
}

void drawPreviewCard(int x, int y, int w) {
  static float lastDrawZ = -9999.0f;
  static float lastDrawX = -9999.0f;
  static int   lastDrawM = -99;
  if (abs(els.posZ - lastDrawZ) < 0.01f && abs(els.posX - lastDrawX) < 0.01f && els.xMode == lastDrawM) {
    return; // Nur neu zeichnen, wenn sich Position oder Modus wirklich geändert haben!
  }
  lastDrawZ = els.posZ;
  lastDrawX = els.posX;
  lastDrawM = els.xMode;

  uint16_t accent = getModeColor(els.xMode);
  tft.fillRect(x + 6, y + 6, w - 12, 192, COL_CARD);
  //tft.drawRoundRect(x, y, w, 264, 10, accent);

  tft.setTextDatum(TC_DATUM);
  tft.setFont(&fonts::Font4);
  tft.setTextColor(accent, COL_CARD);
  tft.drawString(els.xMode == 2 ? "KEGEL-VORSCH." : (els.xMode == 4 ? "KUGEL-VORSCH." : "WERKZ.-MONI."), x + w / 2, y + 12);

  int cy = y + 112;
  if (els.xMode == 2) {
    float dRight = max(1.0f, els.taperStartD);
    float dLeft  = max(1.0f, els.taperEndD);
    float len    = max(1.0f, els.taperLen);
    float maxD   = max(dLeft, dRight);

    int xLeft  = x + 36;
    int xRight = x + w - 30;
    int rLeft  = max(8, (int)round((dLeft  / maxD) * 52.0f));
    int rRight = max(8, (int)round((dRight / maxD) * 52.0f));

    tft.fillRect(x + 10, cy - 58, 22, 116, COL_CARD_EDIT);
    tft.drawRect(x + 10, cy - 58, 22, 116, COL_MUTED);

    tft.fillTriangle(xLeft, cy - rLeft, xRight, cy - rRight, xRight, cy + rRight, COL_PART);
    tft.fillTriangle(xLeft, cy - rLeft, xLeft, cy + rLeft, xRight, cy + rRight, COL_PART);
    tft.drawLine(xLeft, cy - rLeft, xRight, cy - rRight, COL_TEXT);
    tft.drawLine(xLeft, cy + rLeft, xRight, cy + rRight, COL_TEXT);

    float zBase = jobRunning ? jobStepStartZ : 0.0f;
    float prog  = constrain((zBase - els.posZ) / len, -0.15f, 1.05f);
    int toolX   = xRight - (int)round(prog * (xRight - xLeft));
    int xPx     = (int)round((els.posX / maxD) * 52.0f);
    int toolY   = constrain(cy + rLeft - xPx, cy + 4, cy + 72);

    tft.fillTriangle(toolX, toolY, toolX - 8, toolY + 20, toolX + 8, toolY + 20, COL_YELLOW);
    tft.fillCircle(toolX, toolY, 4, COL_RED);

    tft.setTextDatum(TL_DATUM);
    tft.setTextColor(COL_TEXT, COL_CARD);
    tft.setTextPadding(w - 28);
    char b1[32], b2[32];
    snprintf(b1, sizeof(b1), "\xD8 %.1f -> %.1f mm", dRight, dLeft);
    snprintf(b2, sizeof(b2), "Laenge L: %.1f mm", len);
    tft.drawString(b1, x + 14, y + 212);
    tft.setTextColor(COL_CYAN, COL_CARD);
    tft.drawString(b2, x + 14, y + 234);
  } else {
    float dia = max(2.0f, els.sphereDia);
    float rad = dia / 2.0f;
    int Rpx   = 52;
    int cx    = x + w / 2 - 10;
    int xTip  = cx + Rpx;

    tft.fillRect(x + 10, cy - 58, 22, 116, COL_CARD_EDIT);
    tft.drawRect(x + 10, cy - 58, 22, 116, COL_MUTED);
    tft.fillRect(x + 32, cy - Rpx, cx - (x + 32), Rpx * 2, COL_PART);
    tft.fillCircle(cx, cy, Rpx, COL_PART);
    tft.drawCircle(cx, cy, Rpx, COL_TEXT);
    tft.fillRect(x + 32, cy - Rpx + 1, cx - (x + 32), Rpx * 2 - 1, COL_PART);
    tft.drawFastHLine(x + 32, cy - Rpx, cx - (x + 32), COL_TEXT);
    tft.drawFastHLine(x + 32, cy + Rpx, cx - (x + 32), COL_TEXT);

    int toolX = xTip - (int)round(constrain(abs(els.posZ) / rad, 0.0f, 1.0f) * Rpx);
    int toolY = cy + (int)round(constrain(abs(els.posX) / dia, 0.0f, 1.2f) * Rpx);
    tft.fillTriangle(toolX, toolY, toolX + 8, toolY + 20, toolX + 18, toolY + 12, COL_YELLOW);
    tft.fillCircle(toolX, toolY, 4, COL_RED);

    tft.setTextDatum(TL_DATUM);
    tft.setTextColor(COL_TEXT, COL_TEXT);
    tft.setFont(&fonts::Font2);
    tft.setTextPadding(w - 28);
    char b1[32], b2[32];
    //snprintf(b1, sizeof(b1), "Kugel \xD8: %.2f mm", dia);
    //snprintf(b2, sizeof(b2), "Handrad: %.2f mm", els.hrStep);
    tft.drawString(b1, x + 14, y + 212);
    tft.setTextColor(accent, COL_CARD);
    tft.drawString(b2, x + 14, y + 234);
  }
  tft.setTextPadding(0);
}

void drawBottomAndTouchBar(bool blinkPhase) {
  bool editFeed = (els.editFlag == 3);
  uint16_t feedBorder = (editFeed && blinkPhase) ? COL_YELLOW : (editFeed ? COL_GREEN : COL_BORDER);
  tft.drawRoundRect(6, 326, 388, 64, 8, feedBorder);

  tft.setTextDatum(ML_DATUM);
  tft.setFont(&fonts::Font4);
  tft.setTextColor(editFeed ? COL_TEXT : COL_TEXT, COL_TEXT);
  tft.setTextPadding(170);
  tft.drawString(editFeed ? "STEIGUNG EDIT:" : "VORS./STEIG:", 20, 358);

  char feedBuf[28];
  snprintf(feedBuf, sizeof(feedBuf), "%.2f mm/U", els.feed);
  tft.setTextDatum(MR_DATUM);
  tft.setFont(&fonts::Font4);
  tft.setTextColor(editFeed ? (blinkPhase ? COL_YELLOW : COL_TEXT) : COL_GREEN, COL_CARD);
  tft.setTextPadding(180);
  tft.drawString(feedBuf, 378, 359);

  bool connected = (millis() - els.lastRx < 1500);
  uint16_t stCol = COL_GREEN;
  char stBuf[32] = "BEREIT";

  if (!connected) {
    stCol = COL_RED;

strcpy(stBuf, "ELS OFFLINE");
} else if (jobRunning) {
stCol = COL_YELLOW;
snprintf(stBuf, sizeof(stBuf), "KONT.STUFE %d / %d", jobCurrentIdx + 1, jobStepCount);
} else if (els.gearMove != 0) {
stCol = COL_GREEN;
strcpy(stBuf, "VORSCHUB AKTIV");
}
tft.drawRoundRect(406, 326, 388, 64, 8, stCol);
tft.setTextDatum(MC_DATUM);
tft.setFont(&fonts::Font4);
tft.setTextColor(stCol, COL_CARD);
tft.setTextPadding(360);
tft.drawString(stBuf, 600, 359);
tft.setTextPadding(0);
}


void drawSetupScreen() {
tft.fillScreen(TFT_BLACK);
tft.fillRoundRect(20, 20, 760, 64, 10, COL_ORANGE);
tft.setTextDatum(MC_DATUM);
tft.setFont(&fonts::Font4);
tft.setTextColor(TFT_BLACK);
tft.drawString("MASCHINEN-SETUP", 400, 52);
tft.fillRoundRect(20, 104, 760, 280, 12, COL_CARD);
tft.drawRoundRect(20, 104, 760, 280, 12, COL_ORANGE);
tft.setTextColor(COL_CYAN);
tft.drawString(els.setupTitle, 400, 175);
tft.setTextSize(2);
tft.setTextColor(COL_TEXT);
tft.drawString(els.setupValStr, 400, 290);
tft.setTextSize(1);
tft.fillRoundRect(20, 404, 760, 56, 10, COL_CARD);
tft.setFont(&fonts::Font2);
tft.setTextColor(COL_MUTED);
char footBuf[80];
snprintf(footBuf, sizeof(footBuf), "Schrittweite: %.2f   |   Taste 4 lang = Speichern & Beenden", els.setupStep);
tft.drawString(footBuf, 400, 432);
}
// =========================================================================
// 5. TOUCH-ABFRAGE, PARSER & SETUP / LOOP
// =========================================================================
void checkDisplayTouch() {
static unsigned long lastTouchMs = 0;
uint16_t tx, ty;
if (!tft.getTouch(&tx, &ty)) return;
if (millis() - lastTouchMs < 350) return;
if (ty >= 400 && ty <= 474) {
lastTouchMs = millis();
if (tx >= 6 && tx <= 154) {
sendToEls("CMD;ZERO_Z");
} else if (tx >= 162 && tx <= 310) {
sendToEls("CMD;ZERO_X");
} else if (tx >= 318 && tx <= 466) {
sendToEls("CMD;GOTO_Z0");
} else if (tx >= 474 && tx <= 622) {
sendToEls("CMD;GOTO_X0");
} else if (tx >= 630 && tx <= 794) {
jobRunning = false;
sendToEls("CMD;STOP");
}
}
}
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





void setup() {
Serial.begin(115200);
Serial2.begin(115200, SERIAL_8N1, 18, 17); // RX=IO18, TX=IO17 am ES3C50P
tft.init();
tft.setRotation(0);
tft.setBrightness(255);
tft.fillScreen(TFT_BLACK);

WiFi.mode(WIFI_STA);
WiFi.setSleep(false);
//WiFi.mode(WIFI_OFF);
WiFi.begin(WIFI_SSID, WIFI_PASS);
unsigned long wifiStart = millis();
while (WiFi.status() != WL_CONNECTED && millis() - wifiStart < 10000) {
delay(250);
drawHeader();
}
if (WiFi.status() != WL_CONNECTED) {
WiFi.disconnect(true);
delay(200);
WiFi.mode(WIFI_AP);
WiFi.softAP("ELS-Drehbank", "12345678");
delay(200);
}
setupWebServer();
}
void loop() {
server.handleClient();
processJobSequencer();
checkDisplayTouch();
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
static bool lastSetupMode = false;
static String lastSetupVal = "";
if (millis() - lastDraw >= 90) {
lastDraw = millis();
bool blinkPhase = ((millis() / 500) % 2) == 0;
if (els.setupMode) {
if (!lastSetupMode || els.setupValStr != lastSetupVal) {
drawSetupScreen();
lastSetupMode = true;
lastSetupVal = els.setupValStr;
}
} else {
if (lastSetupMode) {
tft.fillScreen(TFT_BLACK);
lastSetupMode = false;
}
if (lastSetupMode) { uiFrameDrawn = false;
 lastSetupMode = false; } 
drawHeader();
drawAxisCard(6,   54, 264, "Z - ACHSE", "LAENGS (mm)", els.posZ, els.targetZ, COL_CYAN,   els.editFlag == 1, blinkPhase);
drawAxisCard(276, 54, 264, "X - ACHSE", "PLAN \xD8 (mm)", els.posX, els.targetX, COL_ORANGE, els.editFlag == 2, blinkPhase);
drawPreviewCard(546, 54, 248);
drawBottomAndTouchBar(blinkPhase);
}
}
}