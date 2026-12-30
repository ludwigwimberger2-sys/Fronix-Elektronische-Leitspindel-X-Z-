/*************************************************************************************
   FXBB UMP1 - Elektronische Leitspindel (Reiner 2-Achs-Betrieb Z + X)
   - Handrad Z: ENC1 (26/25) | Handrad X: HOM01/02 (35/34)
   - Spindel-Encoder: ENC2 (33/32)
   - 3x4 Tastenfeld (12 Tasten) über MCP23017 (Adresse 0x24)
   - Serielle Live-Ausgabe (TX=1, RX=3) für 4,0" CYD Farb-Dashboard
 *************************************************************************************/
int verA = 2;
int verB = 1;
int verC = 0;
int RUNAS = 1;

#define STP01 15  // STEP 1 (Z-Achse)
#define DIR01 4   // DIR 1  (Z-Achse)
#define ALM01 13  // STEP 1 ALARM
#define HOM01 34  // Handrad X Kanal A (über Pegelwandler)

#define STP02 14  // STEP 2 (X-Achse)
#define DIR02 27  // DIR 2  (X-Achse)
#define ALM02 2   // STEP 2 ALARM
#define HOM02 35  // Handrad X Kanal B (über Pegelwandler)

#define ENC1A 26  // Handrad Z Kanal A
#define ENC1B 25  // Handrad Z Kanal B
#define ENC2A 33  // Spindel-Encoder Kanal A
#define ENC2B 32  // Spindel-Encoder Kanal B

#define INT01 39  // MCP INT A
#define INT02 36  // MCP INT B

#define CS01 5    // SPI CS A (OLED)
#define CS02 12   // SPI CS B
#define CS03 0    // SPI CS 3

#include <Arduino.h>
#include <U8g2lib.h>
#include <SPI.h>
#include <Wire.h>
#include <Preferences.h>
#include <Adafruit_MCP23X17.h>
#include <ESP32Encoder.h>

#include "ESP_FlexyStepper.h"
#include "display.h"
#include "handrad.h"
#include "button.h"
#include "upmEncoder.h"
#include "Setup.h"
#include "StepperMover.h"
#include "buttonsELS.h"

Preferences preferences;

// =====================================================================
// DISPLAY & ENCODER INSTANZEN
// =====================================================================
U8G2_SSD1309_128X64_NONAME0_F_4W_HW_SPI u8g2(U8G2_R0, /* cs=*/ CS01, /* dc=*/ 16, /* reset=*/ 17);
Display screenA;

ESP32Encoder encoder1; // Spindel-Encoder (ENC2A=33 / ENC2B=32)
ESP32Encoder encoder2; // Handrad Z (ENC1A=26 / ENC1B=25)
ESP32Encoder encoder3; // Handrad X (HOM01=35 / HOM02=34)

UpmEncoder upmEncoder;
Handrad handradA; // Z-Handrad
Handrad handradX; // X-Handrad

Adafruit_MCP23X17 mcp;
Button buttons;

Setup setupA;
ESP_FlexyStepper motor1; // Z-Achse
ESP_FlexyStepper motor2; // X-Achse
StepperMover mover;
ButtonsELS buttonsELS;

TaskHandle_t Task0;

bool flasher = false;
unsigned long previousMillis50  = 0;
unsigned long previousMillis400 = 0;

// =====================================================================
// CORE 0 TASK: ECHTZEIT-SCHRITTMOTOREN (Z + X)
// =====================================================================
// =====================================================================
// CORE 0 TASK: SCHNELLE SCHRITTMOTOREN (BIS 16 kHz) OHNE WATCHDOG-RESET
// =====================================================================
void core0Task(void *pvParameters) {
  static bool wasGearActive = false;

  for (;;) {
    if (!buttonsELS.isSetupActive()) {
      int curGear = mover.getGearMove();

      if (curGear == 0) {
        if (wasGearActive) {
          wasGearActive = false;
          handradA.setMillimeterValue(motor1.getTargetPositionInMillimeters());
          handradX.setMillimeterValue(motor2.getTargetPositionInMillimeters());
          screenA.showGearMove(0);
        }

        if (!buttonsELS.isZHandradBusy()) {
          motor1.setTargetPositionInMillimeters(handradA.getMillimeterValue());
        }
        if (!buttonsELS.isXHandradBusy()) {
          motor2.setTargetPositionInMillimeters(handradX.getMillimeterValue());
        }
      } else {
        wasGearActive = true;
        mover.loop((long)encoder1.getCount(), setupA.GETupmEncoderSteps());
      }

      // 16 Prüfungen mit kurzem Mikrosekunden-Abstand pro 1ms-Tick = bis zu 16.000 Hz!
      for (int s = 0; s < 16; s++) {
        motor1.processMovement();
        motor2.processMovement();
        delayMicroseconds(50);
      }
    }
    vTaskDelay(1); // Gibt IDLE0 sauber Zeit -> garantiert kein 2-Sekunden-Reset!
  }
}


// =====================================================================
// SETUP
// =====================================================================
void setup() {
  Serial.begin(115200);
  preferences.begin("FXBB_UMP1", false);

  pinMode(HOM01, INPUT);
  pinMode(HOM02, INPUT);
  pinMode(ALM01, INPUT_PULLUP);
  pinMode(ALM02, INPUT_PULLUP);

  // I2C (Original-Pins 21, 22) & MCP23017 auf Adresse 0x24 starten
  Wire.begin(21, 22);
  mcp.begin_I2C(0x24);
  buttons.begin(&mcp, INT01, INT02, 1000);

  // OLED Display starten
  u8g2.begin();
  screenA.begin(&u8g2);

  // Setup laden
  setupA.begin(&screenA, &handradA, &preferences);
  setupA.loadAll();
  if (setupA.GET_RUNAS() != 1) {
    setupA.SET_RUNAS(1);
  }

  // Hardware-Encoder starten
  ESP32Encoder::useInternalWeakPullResistors = puType::up;
  encoder1.attachFullQuad(ENC2A, ENC2B); // Spindel-Encoder
  encoder1.clearCount();
  encoder2.attachHalfQuad(ENC1A, ENC1B); // Handrad Z

  // Handrad X (GPIO 35/34 sind Input-Only -> ohne interne Pullups)
  ESP32Encoder::useInternalWeakPullResistors = puType::none;
  encoder3.attachHalfQuad(HOM01, HOM02); // Handrad X

  upmEncoder.begin(&encoder1, ENC2A, ENC2B, setupA.GETupmEncoderInvertDirection());
  upmEncoder.setResolution(setupA.GETupmEncoderSteps());

  handradA.begin(&encoder2, ENC1A, ENC1B, setupA.GEThandradInvertDirection());
  handradA.setDigits3(setupA.GETdigits3());
  handradA.setMillimeterRange(-9999.0, 9999.0);
  handradA.setMillimeterStep(0.1);
  handradA.setMillimeterValue(0.0);

  handradX.begin(&encoder3, HOM01, HOM02, setupA.GEThandradInvertDirection());
  handradX.setDigits3(setupA.GETdigits3());
  handradX.setMillimeterRange(-9999.0, 9999.0);
  handradX.setMillimeterStep(0.1);
  handradX.setMillimeterValue(0.0);

  screenA.setDigits3(setupA.GETdigits3());
  screenA.setFactor(0.1);

  // Schrittmotoren Z & X an Original-Pins binden
  motor1.connectToPins(STP01, DIR01);
  motor2.connectToPins(STP02, DIR02);

  mover.begin(&motor1, &motor2, &screenA, &handradA, &handradX, &setupA);
  buttonsELS.begin(&mover, &screenA, &handradA, &handradX, &setupA);

  // Echtzeit-Task für beide Achsen auf Core 0 starten
  xTaskCreatePinnedToCore(
    core0Task,
    "Task0",
    10000,
    NULL,
    1,
    &Task0,
    0
  );
}
String elsRxCmd = "";

void checkCydCommands() {
  while (Serial.available()) {
    char c = (char)Serial.read();
    if (c == '\n') {
      elsRxCmd.trim();
      long encCount = (long)encoder1.getCount();

      if (elsRxCmd == "CMD;STOP") {
        mover.stopAll();
        
      } else if (elsRxCmd == "CMD;ZERO_ALL") {
        mover.setZeroZ();
        mover.setZeroX();
        handradA.setMillimeterValue(0.0);
        handradX.setMillimeterValue(0.0);
      } else if (elsRxCmd == "CMD;ZERO_Z") {
        mover.setZeroZ();
      } else if (elsRxCmd == "CMD;ZERO_X") {
        mover.setZeroX();
      } else if (elsRxCmd == "CMD;GOTO_Z0") {
        if (mover.getGearMove() == 0) mover.rapidMoveZ(0.0);
      } else if (elsRxCmd == "CMD;GOTO_X0") {
        if (mover.getGearMove() == 0) mover.rapidMoveX(0.0);
      } else if (elsRxCmd.startsWith("CMD;JOG;")) {
        // Format: CMD;JOG;Z;delta  oder  CMD;JOG;X;delta
        if (mover.getGearMove() == 0) {
          char axis = elsRxCmd.charAt(8);
          float delta = elsRxCmd.substring(10).toFloat();
          if (axis == 'Z') {
            float tgt = mover.getPositionZ() + delta;
            mover.rapidMoveZ(tgt);
          } else if (axis == 'X') {
            float tgt = mover.getPositionX() + delta;
            mover.rapidMoveX(tgt);
          }
        }

     } else if (elsRxCmd.startsWith("CMD;GCODE;")) {
        // Format: CMD;GCODE;isG1;hasZ;tgtZ;hasX;tgtX;feed
        String rest = elsRxCmd.substring(10);
        float p[6] = {0};
        int idx = 0, start = 0;
        while (idx < 6) {
          int sep = rest.indexOf(';', start);
          if (sep == -1) { p[idx++] = rest.substring(start).toFloat(); break; }
          p[idx++] = rest.substring(start, sep).toFloat();
          start = sep + 1;
        }
        bool isG1   = ((int)p[0] == 1);
        bool hasZ   = ((int)p[1] == 1);
        float destZ = hasZ ? p[2] : mover.getPositionZ();
        bool hasX   = ((int)p[3] == 1);
        float destX = hasX ? p[4] : mover.getPositionX();
        float fd    = p[5];

        if (!isG1) {
          // G00 Eilgang
          if (hasX) mover.rapidMoveX(destX);
          if (hasZ) mover.rapidMoveZ(destZ);
        } else {
          // G01 Vorschub (Längs, Plan oder Schräg/Kegel)
          if (fd > 0.005) {
            mover.setFeed(fd);
            screenA.setMotorFeed(fd);
          }
          float curZ = mover.getPositionZ();
          float curX = mover.getPositionX();
          float dZ = destZ - curZ;
          float dX = destX - curX;

          if (abs(dZ) >= 0.005 && abs(dX) < 0.005) {
            // Reiner Längszug Z
            mover.setXAxisMode(0);
            screenA.setXAxisMode(0);
            mover.setTargetZ(destZ);
            screenA.setMotorTarget(destZ);
            mover.startGearToPositionZ(destZ, encCount);
          } else if (abs(dX) >= 0.005 && abs(dZ) < 0.005) {
            // Reiner Planzug X
            mover.setTargetX(destX);
            screenA.setMotorXTarget(destX);
            mover.startGearToPositionX(destX, encCount);
          } else if (abs(dZ) >= 0.005 && abs(dX) >= 0.005) {
            // Kombinierte Schräg-/Kegelfahrt Z + X (passend zu dZ < 0 -> +X = Innen)
            float ratioSign = (dZ < 0.0) ? -1.0 : 1.0;
            setupA.SETtaperStartDia(20.0);
            setupA.SETtaperEndDia(20.0 + (dX * ratioSign));
            setupA.SETtaperLength(abs(dZ));
            mover.updateSetupValues();
            mover.setXAxisMode(2);
            screenA.setXAxisMode(2);
            mover.setTargetZ(destZ);
            screenA.setMotorTarget(destZ);
            mover.startGearToPositionZ(destZ, encCount);
          }
        }

      } else if (elsRxCmd.startsWith("CMD;CYL;")) {
        // Format: CMD;CYL;targetZ;targetX;feed
        String rest = elsRxCmd.substring(8);
        int p1 = rest.indexOf(';');
        int p2 = rest.indexOf(';', p1 + 1);
        if (p1 > 0 && p2 > p1) {
          float tgtZ = rest.substring(0, p1).toFloat();
          float tgtX = rest.substring(p1 + 1, p2).toFloat();
          float fd   = rest.substring(p2 + 1).toFloat();
          if (fd > 0.005) {
            mover.setFeed(fd);
            screenA.setMotorFeed(fd);
          }
          mover.setTargetZ(tgtZ);
          mover.setTargetX(tgtX);
          screenA.setMotorTarget(tgtZ);
          screenA.setMotorXTarget(tgtX);
          mover.setXAxisMode(3); // Auto-Zyklus Z+X
          screenA.setXAxisMode(4);
          mover.startGearToPositionZ(tgtZ, encCount);
        }
      } else if (elsRxCmd.startsWith("CMD;MOVE_Z;")) {
        if (mover.getGearMove() == 0) {
          float zPos = elsRxCmd.substring(11).toFloat();
          mover.rapidMoveZ(zPos);
        }


      } else if (elsRxCmd.startsWith("CMD;TAPER;")) {
        // Format: CMD;TAPER;dRight;dLeft;len;targetZ;feed
        String rest = elsRxCmd.substring(10);
        float v[5] = {0};
        int idx = 0, st = 0;
        while (idx < 5) {
          int sep = rest.indexOf(';', st);
          if (sep == -1) { v[idx++] = rest.substring(st).toFloat(); break; }
          v[idx++] = rest.substring(st, sep).toFloat();
          st = sep + 1;
        }
        if (idx == 5) {
          setupA.SETtaperStartDia(v[0]); // Spitze rechts
          setupA.SETtaperEndDia(v[1]);   // Dicke Seite links
          setupA.SETtaperLength(v[2]);
          mover.updateSetupValues();
          if (v[4] > 0.005) {
            mover.setFeed(v[4]);
            screenA.setMotorFeed(v[4]);
          }
          mover.setTargetZ(v[3]);
          screenA.setMotorTarget(v[3]);
          mover.setXAxisMode(2);
          screenA.setXAxisMode(3);
          mover.startTaperCycle(encCount);
        }
      }
      elsRxCmd = "";
    } else if (c != '\r') {
      elsRxCmd += c;
    }
  }
}



// =====================================================================
// HAUPTSCHLEIFE (CORE 1: TASTEN, DISPLAY & SERIELLE LIVE-DATEN)
// =====================================================================
void loop() {
  unsigned long currentMillis = millis();
checkCydCommands();
  buttons.read();
  buttonsELS.loop(&buttons, (long)encoder1.getCount(), &upmEncoder);
  buttonsELS.updateFeedFromHandrad();

  if (currentMillis - previousMillis400 >= 400) {
    previousMillis400 = currentMillis;
    flasher = !flasher;
    screenA.setFlasher(flasher);
  }

  if (currentMillis - previousMillis50 >= 50) {
    previousMillis50 = currentMillis;

    int editFlag = 0; // 0=Aus, 1=Ziel Z, 2=Ziel X, 3=Steigung/Vorschub
    if (screenA.GETmotorTargetBlink())       editFlag = 1;
    else if (screenA.GETmotorXTargetBlink()) editFlag = 2;
    else if (screenA.GETmotorFeedBlink())    editFlag = 3;

    if (buttonsELS.isSetupActive()) {
      setupA.doSetup();
      setupA.setupScreen();

      String valStr = (setupA.GETsetupEntryType() == 1)
                        ? ((int)setupA.GETsetupEntryValue() == 0 ? setupA.GETsetupEntryChoiceA() : setupA.GETsetupEntryChoiceB())
                        : String(setupA.GETsetupEntryValue(), setupA.GETsetupEntryDecimals());

      Serial.printf("ELS;SETUP;%s;%s;%.2f\n",
                    setupA.GETsetupEntryTitle().c_str(),
                    valStr.c_str(),
                    handradA.getMillimeterStep());
    } else {
      screenA.setEncoderUpm(upmEncoder.getUpm());
      screenA.setEncoderPosDeg(upmEncoder.getDeg());
      screenA.setMotorPosSW(mover.getPositionZ());
      screenA.setMotorXPosSW(mover.getPositionX());
      screenA.elsMainScreen();

      Serial.printf("ELS;RUN;%.3f;%.3f;%.3f;%.3f;%.2f;%.1f;%.1f;%d;%d;%.2f;%d;%d;%d;%.2f;%.2f;%.2f;%.2f\n",
                    mover.getPositionZ(),
                    mover.getTargetZ(),
                    mover.getPositionX(),
                    mover.getTargetX(),
                    mover.getFeed(),
                    (float)upmEncoder.getUpm(),
                    upmEncoder.getDeg(),
                    mover.getXAxisMode(),
                    mover.getGearMove(),
                    handradA.getMillimeterStep(),
                    mover.getPingPongZ() ? 1 : 0,
                    setupA.GETdigits3() ? 1 : 0,
                    editFlag,
                    setupA.GETtaperStartDia(),
                    setupA.GETtaperEndDia(),
                    setupA.GETtaperLength(),
                    setupA.GETsphereDia());

    }
  }
}
