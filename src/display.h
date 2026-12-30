/* *****************************************************************************

    Display


    PROFONT ZEICHENSATZ:

  ProFont
  MIT License

  Copyright (c) 2014 Carl Osterwald, Stephen C. Gilardi, Andrew Welch

  Permission is hereby granted, free of charge, to any person obtaining a copy
  of this software and associated documentation files (the "Software"), to deal
  in the Software without restriction, including without limitation the rights
  to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
  copies of the Software, and to permit persons to whom the Software is
  furnished to do so, subject to the following conditions:

  The above copyright notice and this permission notice shall be included in
  all copies or substantial portions of the Software.

  THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
  IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
  FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
  AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
  LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
  OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
  THE SOFTWARE.


 * *****************************************************************************/
#pragma once

class Display {
  private:
    U8G2_SSD1309_128X64_NONAME0_F_4W_HW_SPI *screen;
    float motorPosIW;
    float motorPosSW;
    float motorTarget;
    float motorPark;
    float motorFeed;

    // X-Achse Anzeigevariablen (Neu)
    float motorXPosSW;
    float motorXTarget;
    bool  motorXPosSWblink;
    bool  motorXTargetBlink;
    int   xAxisMode;       // 0=Handrad Z, 1=Handrad X, 2=Planzug X, 3=Kegel Z+X, 4=Zyklus Z+X

    float handradFactor;
    float encoderPosDeg;
    long encoderUpm;
    bool showFootVar;
    bool footDown;
    bool showPosLimitsVar;
    bool posLimitsOutside;
    bool showWlsVar;
    bool showMaxVar;
    bool maxOn;
    bool showMinVar;
    bool minOn;
    bool toolChange;

    bool motorPosIWblink;
    bool motorPosSWblink;
    bool motorTargetBlink;
    bool motorParkBlink;
    bool motorFeedBlink;
    int motorError;

    bool flashOn; // für blinken in displayNumber
    bool updateScreen;
    bool handradLock;

    bool showGearMoveLeftVar ;
    bool showGearMoveRightVar ;
    bool showGearStopAt;
    bool pingPongZ;
    int animate = 0;
    bool animateBack = false;
    bool digits3;


  public:
    void begin(U8G2_SSD1309_128X64_NONAME0_F_4W_HW_SPI *screenClass) {
      screen = screenClass;
      motorPosIW = 0;
      motorPosSW = 0;
      motorTarget = 0;
      motorPark = 0;
      motorFeed = 0;
      motorXPosSW = 0;
      motorXTarget = 0;
      motorXPosSWblink = false;
      motorXTargetBlink = false;
      xAxisMode = 0;
      handradFactor = 0.01;
      encoderPosDeg = 0;
      encoderUpm = 0;
      showFootVar = false;
      showPosLimitsVar = false;
      showWlsVar = false;
      showMaxVar = false;
      showMinVar = false;
      pingPongZ = false;

      motorPosIWblink = false;
      motorPosSWblink = false;
      motorTargetBlink = false;
      motorParkBlink = false;
      motorFeedBlink = false;
      updateScreen = false;
      toolChange = false;
      digits3 = false;
    }

    void setUpdateScreen(bool value) {
      updateScreen = value;
    }
    bool getUpdateScreen() {
      return updateScreen;
    }
    void setFlasher(bool value) { // Blinkinterval wird extern vom Timer gesetzt
      flashOn = value;
    }

    // ***********************************************************************************************************************************************************
    // *
    // *                                                                              Variablen setter/getter
    // *
    // ***********************************************************************************************************************************************************
    void setMotorPosIWblink(bool value) {
      motorPosIWblink = value;
    }
    void setMotorPosSWblink(bool value) {
      motorPosSWblink = value;
    }
    void setMotorTargetBlink(bool value) {
      motorTargetBlink = value;
    }
    bool GETmotorTargetBlink() {
      return motorTargetBlink;
    }
    void setMotorFeedBlink(bool value) {
      motorFeedBlink = value;
    }
    bool GETmotorFeedBlink() {
      return motorFeedBlink;
    }
    void setMotorParkBlink(bool value) {
      motorParkBlink = value;
    }

    void setMotorPosIW(float value) { // Istwert Position des Motors
      motorPosIW = value;
    }
    void setMotorPosSW(float value) { // Sollwert Position des Motors
      motorPosSW = value;
    }
    void setMotorTarget(float value) { // Ziel Position des Motors
      motorTarget = value;
    }

    // Setter X-Achse (Neu)
    void setMotorXPosSW(float value) {
      motorXPosSW = value;
    }
    void setMotorXTarget(float value) {
      motorXTarget = value;
    }
    void setMotorXPosSWblink(bool value) {
      motorXPosSWblink = value;
    }
    void setMotorXTargetBlink(bool value) {
      motorXTargetBlink = value;
    }
    bool GETmotorXTargetBlink() {
      return motorXTargetBlink;
    }
    void setXAxisMode(int value) {
      xAxisMode = value;
    }

    void setMotorPark(float value) { // Park Position des Motors
      motorPark = value;
    }
    void setMotorFeed(float value) { // Vorschub des Motors
      motorFeed = value;
    }
    void setFactor(float value) { // Handrad Faktor
      handradFactor = value;
    }
    void setEncoderPosDeg(float value) { // Gradzahl UPM-Encoder
      encoderPosDeg = value;
    }
    void setEncoderUpm(long value) {
      encoderUpm = value;
    }
    void showFoot(bool value) { // Fußpedal zeigen
      showFootVar = value;
    }
    void setFootDown(bool value) { // Fußpedal gedrückt
      footDown = value;
    }
    void showPosLimits(bool value) { // Pos-Limits anzeigen
      showPosLimitsVar = value;
    }
    void setPosLimitsOutside(bool value) { // Pos-Limits Outside anzeigen
      posLimitsOutside = value;
    }
    void showWls(bool value) { // WLS-Häusschen anzeigen
      showWlsVar = value;
    }
    void showMax(bool value) { // MAX-Icon zeigen
      showMaxVar = value;
    }
    void setMaxOn(bool value) { // MAX ist anstehend
      maxOn = value;
    }
    void setPingPongZ(bool value) {
      pingPongZ = value;
    }
    void showMin(bool value) { // MIN-Icon zeigen
      showMinVar = value;
    }
    void setMinOn(bool value) { // MIN ist anstehend
      minOn = value;
    }
    void showMotorError(int value) {
      motorError = value;
    }
    void showToolChange(bool value) {
      toolChange = value;
    }
    void showHandradLock(bool value) {
      handradLock = value;
    }
    void showGearMove(int dir) {
      if (dir != 0) {
        if (dir > 0) {
          showGearMoveRightVar = true;
          showGearMoveLeftVar = false;
        } else {
          showGearMoveRightVar = false;
          showGearMoveLeftVar = true;
        }
        if (dir == 2 || dir == -2) {
          showGearStopAt = true;
        } else {
          showGearStopAt = false;
        }
      } else {
        showGearMoveRightVar = false;
        showGearMoveLeftVar = false;
        showGearStopAt = false;
      }
    }

    void setDigits3(bool value) {
      digits3 = value;
    }


    // ***********************************************************************************************************************************************************
    // *
    // *                                                                              Zeichenroutine für Endschalter
    // *
    // ***********************************************************************************************************************************************************
    void drawHome() {
      if (digitalRead(HOM01) == true) { // ****** Generelle Endschalterabfrage. Dient nur zur Anzeige
        displayIcon(111, 13, 100); // ******* Achtung
      }
    }

   
// ***********************************************************************************************************************************************************
// *
// *                                                                             ELS Hauptschirm (2-Achs Z + X)
// *
// ***********************************************************************************************************************************************************
void elsMainScreen() {
int digits;
if (digits3) {
digits = 3;
} else {
digits = 2;
}
screen->clearBuffer();
makeFrame(4);
// Drehzahl
displayNumber(110, 14, encoderUpm, 0, -22, true, motorPosIWblink, 1);
displayText(111, 12, "UPM", -11, true, 0, -1);
// Z-Achse Position Sollwert
displayText(0, 26, "Z", -10, true, (xAxisMode == 0) ? 2 : 0, -1);
displayNumber(62, 26, motorPosSW, digits, -11, false, motorPosSWblink, 1);
// Z-Achse Zielposition
displayNumber(128, 26, motorTarget, digits, -11, false, motorTargetBlink, 1);
// X-Achse Position Sollwert (in der bisher freien Zeile Y=30..40)
displayText(0, 39, "X", -10, true, (xAxisMode == 1) ? 0 : 0, -1);
displayNumber(62, 39, motorXPosSW, digits, -11, false, motorXPosSWblink, 1);
// X-Achse Zielposition
displayNumber(128, 39, motorXTarget, digits, -11, false, motorXTargetBlink, 1);

      // Aktiver X-Betriebsmodus (Zeile Y=41..51)
      if (xAxisMode == 0) {
        displayText(1, 50, "HR:Z | Manuell", -10, false, 0, -1);
      } else if (xAxisMode == 1) {
        displayText(1, 50, "HR:X | Manuell", -10, false, 0, -1);
      } else if (xAxisMode == 2) {
        displayText(1, 50, "X: Planzug", -10, false, 0, -1);
      } else if (xAxisMode == 3) {
        displayText(1, 50, "Z+X: Kegeldrehen", -10, false, 0, -1);
      } else if (xAxisMode == 4) {
        displayText(1, 50, "Z+X: Auto-Zyklus", -10, false, 0, -1);
      } else if (xAxisMode == 5) {
displayText(1, 50, "Z+X: Kugeldrehen", -10, false, 0, -1);
}
// Vorschubgeschwindigkeit
displayNumber(12, 63, motorFeed, 2, -11, false, motorFeedBlink, -1);
// Winkel UPM-Encoder
displayNumber(37, 11, encoderPosDeg, 2, -11, false, false, 1);
displayText(37, 11, "",-11, true, 0, -1);
displayIcon(7, 18, 0, true);    // ******* Pos Symbol Z
displayIcon(66, 18, 1, true);   // ******* Target Symbol Z
displayIcon(7, 31, 0, true);    // ******* Pos Symbol X
displayIcon(66, 31, 1, true);   // ******* Target Symbol X
displayIcon(0, 56, 12, true);   // ******* Vorschub Symbol
if (showGearMoveLeftVar) {
int x = 40;
int y = 55;
screen->setClipWindow(x, y, x + 20, y + 15);
for (int i = 0; i < 8; i++) {
screen->drawTriangle(x + 4 + (i * 5) - animate, y + 0, x + 4 + (i * 5) - animate, y + 8, x + 0 + (i * 5) - animate, y + 4);
}
if (showGearStopAt) {
screen->drawBox(x, y + 1, 3, 7);
}
screen->setMaxClipWindow();
}
if (showGearMoveRightVar) {
int x = 40;
int y = 55;
screen->setClipWindow(x, y, x + 20, y + 15);
for (int i = 0; i < 8; i++) {
screen->drawTriangle(x - 4 + (i * 5) + animate, y + 0, x - 4 + (i * 5) + animate, y + 8, x + 0 + (i * 5) + animate, y + 4);
}
if (showGearStopAt) {
screen->drawBox(x + 17, y + 1, 3, 7);
}
screen->setMaxClipWindow();
}
if (pingPongZ == true) {
int x = 65;
int y = 56;
if (animateBack == true) {
screen->drawDisc(x + 3 + animate, y + 3, 2);
} else {
screen->drawDisc(x + 3 + 5 - animate, y + 3, 2);
}
screen->drawVLine(x, y, 7);
screen->drawVLine(x + 11, y, 7);
}
displayFactor(110, 55, handradFactor); // ******* Handradfaktor
drawError(motorError);
animate++;
if (animate > 4) {
animate = 0;
if (animateBack == true) {
animateBack = false;
} else {
animateBack = true;
}
}
screen->sendBuffer();
}
// ***********************************************************************************************************************************************************
// *
// *                                                                              Zeichen-Unterroutinen
// *
// ***********************************************************************************************************************************************************
void drawToolChange(bool value) {
if (value) {
screen->setColorIndex(0);
screen->drawBox(0, 27, 128, 24);
displayText(64, 45, "WZ-Wechsel", -17, 0, 0, 0);
}
}
void drawError(int value) {
if (value != 0) {
screen->setColorIndex(0);
screen->drawBox(0, 0, 128, 64);
screen->setColorIndex(1);
screen->drawFrame(1, 11, 126, 42);
if (value == 1) {
displayText(64, 9, "FEHLER 01", -12, 0, 2, 0);
displayText(64, 30, "Der WLS hat unerwartet", 1, 0, 0, 0);
displayText(64, 45, "ausgelöst.", 1, 0, 0, 0);
}
displayText(64, 60, "SETUP (kurz): OK", -10, 0, 2, 0);
}
}
void makeFrame(int value) {
if (value == 0) { // Routerlift
screen->drawLine(0, 26, 128, 26);
screen->drawLine(42, 26, 42, 51);
screen->drawLine(86, 26, 86, 51);
screen->drawLine(0, 51, 128, 51);
}
if (value == 1) {
screen->drawLine(0, 26, 128, 26);
}
if (value == 2) { // Dickenhobel
screen->drawLine(55, 51, 128, 51);
screen->drawLine(55, 51, 42, 64);
screen->drawLine(0, 60, 30, 30);
screen->drawLine(30, 30, 128, 30);
}
if (value == 3) { // Gattersäge
screen->drawLine(0, 51, 128, 51);
screen->drawLine(0, 30, 128, 30);
}
if (value == 4) { // ELS 2-Achs
screen->drawLine(44, 0, 44, 15);
screen->drawLine(0, 15, 128, 15);
screen->drawLine(63, 15, 63, 41);
screen->drawLine(0, 28, 128, 28);
screen->drawLine(0, 41, 128, 41);
screen->drawLine(0, 52, 128, 52);
}
}
void displayInputNumber(String title, float value, int decimals, float factor) {
screen->clearBuffer();
makeFrame(1);
displayText(64, 20, title, 1, 0, 0, 0);
displayNumber(64, 48, value, decimals, -17, 0, 0, 0);
displayFactor(108, 54, factor);
screen->sendBuffer();
}
void displayInput2choice(String title, String choiseA, String choiseB, int style, int selItem) {
screen->clearBuffer();
int styleA;
int styleB;
if (selItem == 0) {
styleA = style;
styleB = 0;
}
if (selItem == 1) {
styleA = 0;
styleB = style;
}
makeFrame(1);
displayText(64, 20, title, 1, 0, 0, 0);
displayText(32, 48, choiseA, -15, 0, styleA, 0);
displayText(96, 48, choiseB, -15, 0, styleB, 0);
screen->sendBuffer();
}
void setupEndScreen() {
screen->clearBuffer();
displayText(64, 32, "SETUP ENDE", -17, 0, 0, 0);
screen->sendBuffer();
}
void setupRUNASscreen(String program, String ver) {
screen->clearBuffer();
makeFrame(1);
displayText(64, 20, "SETUP", -22, 0, 0, 0);
displayText(64, 42, program, -15, 0, 0, 0);
displayText(125, 57, ver, -11, 0, 0, 1);
screen->sendBuffer();
}
void displayIcon(int x, int y, int number, bool small = false) {
if (number == 0) { //************************** Pos
if (!small) {
screen->drawTriangle(x + 0, y + 0, x + 0, y + 12, x + 6, y + 6);
screen->drawTriangle(x + 13, y + 0, x + 13, y + 12, x + 7, y + 6);
screen->drawVLine(x + 6, y + 1, 11);
} else {
screen->drawTriangle(x + 0, y + 0, x + 0, y + 8, x + 4, y + 4);
screen->drawTriangle(x + 9, y + 0, x + 9, y + 8, x + 5, y + 4);
screen->drawVLine(x + 4, y + 1, 7);
}
}
if (number == 1) { //************************** Target
if (!small) {
screen->drawTriangle(x + 0, y + 0, x + 0, y + 12, x + 6, y + 6);
screen->drawVLine(x + 6, y + 1, 11);
} else {
screen->drawTriangle(x + 0, y + 0, x + 0, y + 8, x + 4, y + 4);
screen->drawVLine(x + 4, y + 1, 7);
}
}
if (number == 2) { //************************** Park
if (!small) {
screen->drawTriangle(x + 7, y + 0, x + 7, y + 12, x + 1, y + 6);
screen->drawVLine(x , y + 1, 11);
} else {
screen->drawTriangle(x + 5, y + 0, x + 5, y + 8, x + 1, y + 4);
screen->drawVLine(x , y + 1, 7);
}
}
if (number == 3) { //************************** Pos Limits inside
screen->drawBox(x , y , 37, 5);
screen->drawBox(x + 48, y , 34, 5);
}
if (number == 4) { //************************** Fuß hoch
screen->drawHLine(x, y, 12);
screen->drawLine(x, y - 1, x + 10, y - 5);
screen->drawTriangle(x + 2, y - 9, x + 9, y - 9, x + 5, y - 5);
}
if (number == 5) { //************************** Fuß runter
screen->drawHLine(x, y, 12);
screen->drawLine(x, y - 1, x + 10, y - 2);
screen->drawTriangle(x + 2, y - 6, x + 9, y - 6, x + 5, y - 2);
}
if (number == 6) { //************************** Autozero Häusschen
screen->setColorIndex(0);
screen->drawBox(x,  y, 9, 10 );
screen->setColorIndex(1);
screen->drawFrame(2 + x, 5 + y, 5, 4);
screen->drawTriangle( x, 6 + y, 8 + x, 6 + y, 4 + x, 1 + y);
}
if (number == 7) { //************************** MAX Off
screen->setFont(u8g2_font_tinytim_tr);
screen->drawFrame(x , y , 21, 9);
screen->setCursor(x + 2, y + 7);
screen->print("MAX");
}
if (number == 8) { //************************** MAX On
screen->setFont(u8g2_font_tinytim_tr);
screen->drawBox(x , y , 21, 9);
screen->setCursor(x + 2, y + 7);
screen->setColorIndex(0);
screen->print("MAX");
screen->setColorIndex(1);
}
if (number == 9) { //************************** MIN Off
screen->setFont(u8g2_font_tinytim_tr);
screen->drawFrame(x , y , 21, 9);
screen->setCursor(x + 4, y + 7);
screen->print("MIN");
}
if (number == 10) { //************************** MIN On
screen->setFont(u8g2_font_tinytim_tr);
screen->drawBox(x , y , 21, 9);
screen->setCursor(x + 4, y + 7);
screen->setColorIndex(0);
screen->print("MIN");
screen->setColorIndex(1);
}
if (number == 11) { //************************** Pos Limits outside
screen->drawBox(x , y , 37, 5);
screen->drawBox(x + 48, y , 34, 5);
screen->setColorIndex(0);
screen->drawBox(x + 1 , y + 1 , 35, 3);
screen->drawBox(x + 49, y + 1 , 32, 3);
screen->setColorIndex(1);
}
if (number == 12) { //************************** Vorschub Symbol
if (!small) {
screen->drawTriangle(x + 0, y + 10, x + 10, y + 10, x + 10, y + 0);
} else {
screen->drawTriangle(x + 0, y + 7, x + 7, y + 7, x + 7, y + 0);
}
}
if (number == 13) { //************************** Treppe Symbol
screen->drawBox(x + 0, y - 3, 5, 3);
screen->drawBox(x + 5, y - 6, 5, 6);
screen->drawBox(x + 10, y - 9, 5, 9);
}
if (number == 14) { //************************** Brett Symbol
screen->setClipWindow(x - 20, y - 4, x + 20, y);
screen->drawDisc(x + 5, y, 7);
screen->setClipWindow(x - 20, y - 3, x + 20, y - 1);
screen->setColorIndex(0);
screen->drawDisc(x + 5, y, 6);
screen->setColorIndex(1);
screen->setClipWindow(x - 20, y - 9, x + 20, y - 5);
screen->drawDisc(x, y, 7);
screen->setClipWindow(x - 20, y + 1, x + 20, y + 4);
screen->drawDisc(x, y, 7);
screen->setMaxClipWindow();
}
if (number == 100) { //************************** Achtung
screen->setFont(u8g2_font_unifont_t_77);
screen->drawGlyph(x, y, 9888);
}
if (number == 101) { //************************** Schloss
screen->setFont(u8g2_font_open_iconic_all_2x_t);
screen->drawGlyph(x, y, 202);
}
}
void displayFactor(int x, int y, float factor) {
int decimals = 0;
int dispXdiff=0;
if (digits3 == false) {
int tmpFac = round(factor * 100);
if (tmpFac >= 100) {
decimals = 0;
} else {
decimals = 1;
if (tmpFac < 10) {
decimals = 2;
}
}
dispXdiff=0;
}else{
int tmpFac = round(factor * 1000);
if (tmpFac >= 1000) {
decimals = 0;
} else {
decimals = 1;
if (tmpFac < 100 && tmpFac>=10) {
decimals = 2;
}
if(tmpFac<10){
decimals=3;
}
}
dispXdiff=6;
}
screen->drawBox(x-dispXdiff, y, 18+dispXdiff, 9);
screen->setColorIndex(0);
displayNumber(x + 9-(dispXdiff/2), y + 7, factor, decimals, 5, true, 0, 0, true);
screen->setColorIndex(1);
}
void displayNumber(int posX, int posY, float number, int decimals, int fontSize, bool bold, bool flashing, int align /* -1=left, 0= enter, 1=right*/, bool invert = false, bool noRound = false, bool onlyDecimals = false) {
float charWidth = 0;
int negWidth = 0;
int pointWidth = 0;
int width = 0;
int height = 0;
int numbers = 1;
long internNumber;
int xCorr = 0;
int yCorr = 0;
int widthCorr = 0;
internNumber = abs(number);
if (internNumber > 9) {
numbers = 2;
}
if (internNumber > 99) {
numbers = 3;
}
if (internNumber > 999) {
numbers = 4;
}
if (internNumber > 9999) {
numbers = 5;
}
if (decimals == 0) {
if (noRound) {
number = floor(number);
} else {
number = round(number);
}
}
if (decimals == 1) {
number = round(number * 10) / 10;
}
if (decimals == 2) {
number = round(number * 100) / 100;
}
if (decimals == 3) {
number = round(number * 1000) / 1000;
}
numbers = numbers + decimals;
if (fontSize == -10) {
screen->setFont(u8g2_font_profont10_tf);
widthCorr = 1;
xCorr = -1;
yCorr = 0;
charWidth = 5;
negWidth = 5;
pointWidth = 5;
height = 6;
}
if (fontSize == -11) {
screen->setFont(u8g2_font_profont11_tf);
widthCorr = 1;
xCorr = -1;
yCorr = 0;
charWidth = 6;
negWidth = 6;
pointWidth = 6;
height = 7;
}
if (fontSize == -12) {
screen->setFont(u8g2_font_profont12_tf);
widthCorr = 1;
xCorr = -1;
yCorr = 0;
charWidth = 6;
negWidth = 6;
pointWidth = 6;
height = 8;
}
if (fontSize == -15) {
screen->setFont(u8g2_font_profont15_tf);
widthCorr = 1;
xCorr = -1;
yCorr = 0;
charWidth = 7;
negWidth = 7;
pointWidth = 7;
height = 9;
}
if (fontSize == -17) {
screen->setFont(u8g2_font_profont17_tf);
widthCorr = 1;
xCorr = -1;
yCorr = 0;
charWidth = 9;
negWidth = 9;
pointWidth = 9;
height = 11;
}
if (fontSize == -22) {
screen->setFont(u8g2_font_profont22_tf);
widthCorr = 1;
xCorr = -1;
yCorr = 0;
charWidth = 12;
negWidth = 12;
pointWidth = 12;
height = 14;
}
if (fontSize == -29) {
screen->setFont(u8g2_font_profont29_tf);
widthCorr = 1;
xCorr = -1;
yCorr = 0;
charWidth = 16;
negWidth = 16;
pointWidth = 16;
height = 20;
}
if (fontSize == 7) {
screen->setFont(u8g2_font_haxrcorp4089_tr);
widthCorr = 1;
xCorr = -1;
yCorr = 0;
charWidth = 5;
negWidth = 5;
pointWidth = 4;
height = 7;
}
if (fontSize == 1) {
screen->setFont(u8g2_font_prospero_nbp_tf);
widthCorr = 1;
xCorr = -1;
yCorr = 0;
charWidth = 4;
negWidth = 5;
pointWidth = 4;
height = 9;
}
if (fontSize == 5) {
if (bold) {
screen->setFont(u8g2_font_tinytim_tr);
} else {
screen->setFont(u8g2_font_blipfest_07_tr);
}
charWidth = 4;
negWidth = 4;
pointWidth = 2;
height = 5;
}
if (fontSize == 6) {
screen->setFont(u8g2_font_profont10_tf);
charWidth = 5;
negWidth = 5;
pointWidth = 5;
height = 6;
}
if (fontSize == 8) {
if (bold) {
screen->setFont(u8g2_font_helvB08_tf);
negWidth = 5;
} else {
screen->setFont(u8g2_font_helvR08_tf);
negWidth = 4;
}
charWidth = 6;
pointWidth = 3;
height = 8;
}
if (fontSize == 10) {
if (bold) {
screen->setFont(u8g2_font_helvB10_tf);
} else {
screen->setFont(u8g2_font_helvR10_tf);
}
charWidth = 8;
negWidth = 4;
pointWidth = 4;
height = 11;
}
if (fontSize == 12) {
if (bold) {
screen->setFont(u8g2_font_helvB12_tf);
} else {
screen->setFont(u8g2_font_helvR12_tf);
}
charWidth = 9;
negWidth = 5;
pointWidth = 4;
height = 12;
}
if (fontSize == 18) {
if (bold) {
screen->setFont(u8g2_font_helvB18_tf);
} else {
screen->setFont(u8g2_font_helvR18_tf);
}
charWidth = 13;
negWidth = 9;
pointWidth = 7;
height = 18;
}
if (fontSize == 24) {
if (bold) {
screen->setFont(u8g2_font_helvB24_tf);
} else {
screen->setFont(u8g2_font_helvR24_tf);
}
charWidth = 18;
negWidth = 8;
pointWidth = 10;
height = 24;
}
width = round(numbers * charWidth);
if (decimals > 0) {
width = width + pointWidth;
}
if (number < 0) {
width = width + negWidth;
}
if (align == -1) {
screen->setCursor(posX, posY);
}
if (align == 0) {
screen->setCursor(posX - (width / 2), posY);
}
if (align == 1) {
screen->setCursor(posX - width, posY);
}
if (invert == false) {
screen->setColorIndex(1);
} else {
screen->setColorIndex(0);
}
if (flashing == true) {
if (flashOn == true) {
if (align == -1) {
screen->drawBox(posX + xCorr , posY - height - 1 + yCorr, width + 2 + widthCorr, height + 2);
}
if (align == 0) {
screen->drawBox(posX + xCorr  - (width / 2), posY - height - 1 + yCorr, width + 1 + widthCorr, height + 2);
}
if (align == 1) {
screen->drawBox(posX + xCorr  - width, posY - height - 1 + yCorr, width + 1 + widthCorr, height + 2);
}
if (invert == false) {
screen->setColorIndex(0);
} else {
screen->setColorIndex(1);
}
}
}
screen->print(number, decimals);
screen->setColorIndex(1);
}
void displayText(int posX, int posY, String text,  int fontSize, bool bold, int style /* 0=clean, 1=underline, 2=invert, 3=framed*/, int align /* -1=left, 0= enter, 1=right*/) {
char buf[100];
int len = 99;
text.toCharArray(buf, len);
int width = 0;
int height = 0;
int widthCorr = 0;
int xCorr = 0;
int yCorr = 0;
if (fontSize == -10) {
screen->setFont(u8g2_font_profont10_tf);
widthCorr = 1;
xCorr = -1;
yCorr = -1;
}
if (fontSize == -11) {
screen->setFont(u8g2_font_profont11_tf);
widthCorr = 1;
xCorr = -1;
yCorr = -1;
}
if (fontSize == -12) {
screen->setFont(u8g2_font_profont12_tf);
widthCorr = 1;
xCorr = -1;
yCorr = -1;
}
if (fontSize == -15) {
screen->setFont(u8g2_font_profont15_tf);
widthCorr = 1;
xCorr = -1;
yCorr = -1;
}
if (fontSize == -17) {
screen->setFont(u8g2_font_profont17_tf);
widthCorr = 1;
xCorr = -1;
yCorr = -1;
}
if (fontSize == -22) {
screen->setFont(u8g2_font_profont22_tf);
widthCorr = 1;
xCorr = -1;
yCorr = -1;
}
if (fontSize == -29) {
screen->setFont(u8g2_font_profont29_tf);
widthCorr = 1;
xCorr = -1;
yCorr = -1;
}
if (fontSize == 7) {
screen->setFont(u8g2_font_haxrcorp4089_tr);
widthCorr = 1;
xCorr = -1;
yCorr = -1;
}
if (fontSize == 1) {
screen->setFont(u8g2_font_prospero_nbp_tf);
widthCorr = 1;
xCorr = -1;
yCorr = -1;
}
if (fontSize == 5) {
if (bold) {
screen->setFont(u8g2_font_tinytim_tr);
} else {
screen->setFont(u8g2_font_blipfest_07_tr);
}
widthCorr = 1;
xCorr = -1;
}
if (fontSize == 6) {
screen->setFont(u8g2_font_profont10_tf);
widthCorr = 1;
xCorr = -1;
}
if (fontSize == 8) {
if (bold) {
screen->setFont(u8g2_font_helvB08_tf);
} else {
screen->setFont(u8g2_font_helvR08_tf);
}
}
if (fontSize == 10) {
if (bold) {
screen->setFont(u8g2_font_helvB10_tf);
} else {
screen->setFont(u8g2_font_helvR10_tf);
}
widthCorr = 2;
xCorr = -1;
yCorr = -1;
}
if (fontSize == 12) {
if (bold) {
screen->setFont(u8g2_font_helvB12_tf);
} else {
screen->setFont(u8g2_font_helvR12_tf);
}
widthCorr = 1;
xCorr = 0;
yCorr = -1;
}
if (fontSize == 18) {
if (bold) {
screen->setFont(u8g2_font_helvB18_tf);
} else {
screen->setFont(u8g2_font_helvR18_tf);
}
}
if (fontSize == 24) {
if (bold) {
screen->setFont(u8g2_font_helvB24_tf);
} else {
screen->setFont(u8g2_font_helvR24_tf);
}
widthCorr = -2;
xCorr = 2;
}
width = screen->getStrWidth(buf);
height = screen->getAscent() - screen->getDescent();
if (align == -1) {
screen->setCursor(posX, posY);
}
if (align == 0) {
screen->setCursor(posX - (width / 2), posY);
}
if (align == 1) {
screen->setCursor(posX - width, posY);
}
screen->setColorIndex(1);
if (style == 1) {
if (align == -1) {
screen->drawHLine(posX , posY + 1, width + 1);
}
if (align == 0) {
screen->drawHLine(posX  - (width / 2), posY + 1, width + 1);
}
if (align == 1) {
screen->drawHLine(posX  - width, posY + 1, width + 1);
}
}
if (style == 2) {
if (align == -1) {
screen->drawBox(posX + xCorr, posY - screen->getAscent() - 1 + yCorr, width + 1 + widthCorr, height + 3);
}
if (align == 0) {
screen->drawBox(posX  + xCorr - (width / 2), posY - screen->getAscent() - 1 + yCorr, width + 1 + widthCorr, height + 3);
}
if (align == 1) {
screen->drawBox(posX  + xCorr - width, posY - screen->getAscent() - 1 + yCorr, width + 1 + widthCorr, height + 3);
}
screen->setColorIndex(0);
}
if (style == 3) {
if (align == -1) {
screen->drawFrame(posX - 1 + xCorr , posY - screen->getAscent() - 2 + yCorr, width + 3 + widthCorr, height + 4);
}
if (align == 0) {
screen->drawFrame(posX - 1 - (width / 2) + xCorr, posY - screen->getAscent() - 2 + yCorr, width + 3 + widthCorr , height + 4);
}
if (align == 1) {
screen->drawFrame(posX - 1  - width + xCorr, posY - screen->getAscent() - 2 + yCorr, width + 3 + widthCorr , height + 4);
}
}
screen->print(text);
screen->setColorIndex(1);
}
};