#pragma once

class Setup {
  private:
    Display *screen;
    Handrad *setupHandrad;
    Preferences *preferences;
    int RUNAS = 1; // 1 = ELS (2-Achs Z + X)

    const char *progName[5] = {"", "ELS 2-Achs", "Dickenhobel", "ELS", "Gattersäge"};
    const char *progVers[5] = {"", "V2.1.0 2A",  "V1.0.0",      "V2.1.0 2A", "V0.0.1 DEV"};

    // ********************************************************************************* Preferences Variablen Z
    float threadZpitch;               // Steigung der Z-Spindel (mm)
    long  stepperZstepsPerRound;      // Motor Z Schritte / Umdrehung
    bool  stepperZinvertDir;          // Motor Z Drehrichtung invertieren
    long  stepperZmaxUpm;             // Motor Z Maximale Geschwindigkeit in UPM
    long  rapidZmaxUpm;               // Motor Z Eilgang Geschwindigkeit in UPM
    long  stepperZaccUps;             // Motor Z Beschleunigung in UPS
    long  stepperZdecUps;             // Motor Z Verzögerung in UPS
    float stepperZfeed;               // Vorschub / Gewindesteigung pro Umdrehung Z in mm
    float zMin;                       // Einstellbares Z Min-Target (Parkposition)
    float lastPosition;               // Der letzte eingestellte Sollwert

    // ********************************************************************************* Preferences Variablen X (2. Achse)
    float threadXpitch;               // Steigung der X-Spindel (mm)
    long  stepperXstepsPerRound;      // Motor X Schritte / Umdrehung
    bool  stepperXinvertDir;          // Motor X Drehrichtung invertieren
    long  stepperXmaxUpm;             // Motor X Maximale Geschwindigkeit in UPM
    long  stepperXaccUps;             // Motor X Beschleunigung in UPS
    long  stepperXdecUps;             // Motor X Verzögerung in UPS
    float stepperXfeed;               // Planzug-Vorschub pro Umdrehung X in mm
    long  backlashStepsX;             // Anzahl der Schritte für Backlash X
    float taperStartDia;              // Kegel Startdurchmesser (mm)
    float taperEndDia;                // Kegel Enddurchmesser (mm)
    float taperLength;                // Kegel Länge (mm)
    float taperRatio;                 // Berechnetes Kegelverhältnis X zu Z
    float cycleStepX;                 // Zustellung pro Durchgang im Automatik-Zyklus (mm)
    float cycleRetractX;              // Freifahrweg beim Rückzug im Zyklus (mm)

    // ********************************************************************************* Allgemeine Preferences Variablen
    bool  handradInvertDirection;     // Handrad invertierte Drehrichtung
    bool  upmEncoderInvertDirection;  // UPM-Encoder invertierte Drehrichtung
    long  upmEncoderSteps;            // Vollschritte des UPM-Encoders
    float WLSheight;                  // Differenz für Höhe des WLS
    bool  WZWbottom;                  // Werkzeugwechsel unten
    bool  handradSafeMode;            // Handrad Safe-Mode
    long  backlashSteps;              // Anzahl der Schritte für Backlash Z
    bool  digits3;                    // true=3 Nachkommastellen, false=2 Nachkommastellen
    float sphereDia;                  // Kugel / Spinner Durchmesser (mm)
    bool  sphereFull;                 // false = Spinner (Halbkugel vorn), true = Vollkugel
    float toolWidth;                  // Stechstahl-Breite (mm) für Vollkugel-Übergang am Äquator

    // ********************************************************************************* Setup-Menü Status
    String setupEntryTitle;
    String setupEntryChoiceA;
    String setupEntryChoiceB;
    float  setupEntryValue;
    int    setupEntryDecimals;
    int    setupEntryType;
    int    setupPage = 0;
    int    lastPage  = 26;
    bool   lastPositionSaved;
    bool   backlashMode;
    bool   backlashModeX;

    void updateTaperRatio() {
      if (taperLength > 0.01) {
        taperRatio = (taperEndDia - taperStartDia) / taperLength;
      } else {
        taperRatio = 0.0;
      }
    }

    float setupEntry(String title, int id, float value, int decimals, float minVal, float maxVal,
                     float startStep, float stepMin, float stepMax, int type,
                     String choiceA = "", String choiceB = "") {
      setupEntryTitle    = title;
      setupEntryDecimals = decimals;
      setupEntryType     = type;
      setupEntryChoiceA  = choiceA;
      setupEntryChoiceB  = choiceB;

      if (setupHandrad->getID() != id) {
        setupHandrad->setID(id);
        setupHandrad->setMillimeterRange(minVal, maxVal);
        setupHandrad->setMillimeterStepRange(stepMin, stepMax);
        setupHandrad->setMillimeterStep(startStep);
        setupHandrad->setMillimeterValue(value);
      }

      setupEntryValue = setupHandrad->getMillimeterValue();
      return setupEntryValue;
    }

  public:
    void begin(Display *displayClass, Handrad *encoder, Preferences *prevs) {
      screen       = displayClass;
      setupHandrad = encoder;
      preferences  = prevs;
    }

    void setupNextPage() {
      setupPage++;
      if (setupPage > lastPage) setupPage = 0;
    }

    void setupPrevPage() {
      setupPage--;
      if (setupPage < 0) setupPage = lastPage;
    }

    void saveAll() {
      updateTaperRatio();

      preferences->putInt   ("RUNAS"          , RUNAS);
      preferences->putFloat ("threadZpitch"   , threadZpitch);
      preferences->putLong64("stepZstPR"      , stepperZstepsPerRound);
      preferences->putBool  ("stZinvDir"      , stepperZinvertDir);
      preferences->putLong64("stZmaxUpm"      , stepperZmaxUpm);
      preferences->putLong64("rapZmaxUpm"     , rapidZmaxUpm);
      preferences->putLong64("stZaccUps"      , stepperZaccUps);
      preferences->putLong64("stZdecUps"      , stepperZdecUps);
      preferences->putBool  ("handEncInv"     , handradInvertDirection);
      preferences->putFloat ("WLSheight"      , WLSheight);
      preferences->putBool  ("wzwBottom"      , WZWbottom);
      preferences->putFloat ("stepperZfeed"   , stepperZfeed);
      preferences->putFloat ("zMin"           , zMin);
      preferences->putFloat ("lastPos"        , lastPosition);
      preferences->putBool  ("HWsafe"         , handradSafeMode);
      preferences->putBool  ("upmEncInv"      , upmEncoderInvertDirection);
      preferences->putLong  ("blSteps"        , backlashSteps);
      preferences->putBool  ("digits3"        , digits3);
      preferences->putLong  ("upmEncStp"      , upmEncoderSteps);

      // X-Achse speichern
      preferences->putFloat ("threadXpitch"   , threadXpitch);
      preferences->putLong64("stepXstPR"      , stepperXstepsPerRound);
      preferences->putBool  ("stXinvDir"      , stepperXinvertDir);
      preferences->putLong64("stXmaxUpm"      , stepperXmaxUpm);
      preferences->putLong64("stXaccUps"      , stepperXaccUps);
      preferences->putLong64("stXdecUps"      , stepperXdecUps);
      preferences->putFloat ("stepperXfeed"   , stepperXfeed);
      preferences->putLong  ("blStepsX"       , backlashStepsX);
      preferences->putFloat ("taperStartDia"  , taperStartDia);
      preferences->putFloat ("taperEndDia"    , taperEndDia);
      preferences->putFloat ("taperLength"    , taperLength);
      preferences->putFloat ("taperRatio"     , taperRatio);
      preferences->putFloat ("cycleStepX"     , cycleStepX);
      preferences->putFloat ("cycleRetractX"  , cycleRetractX);
      preferences->putFloat ("sphereDia"      , sphereDia);
      preferences->putBool  ("sphereFull"     , sphereFull);
      preferences->putFloat ("toolWidth"      , toolWidth);
    }

    void loadAll() {
      RUNAS                       = preferences->getInt   ("RUNAS"          , 1);
      threadZpitch                = preferences->getFloat ("threadZpitch"   , 5.0);
      stepperZstepsPerRound       = preferences->getLong64("stepZstPR"      , 1000);
      stepperZinvertDir           = preferences->getBool  ("stZinvDir"      , false);
      stepperZmaxUpm              = preferences->getLong64("stZmaxUpm"      , 300);
      rapidZmaxUpm                = preferences->getLong64("rapZmaxUpm"     , 200);
      stepperZaccUps              = preferences->getLong64("stZaccUps"      , 200);
      stepperZdecUps              = preferences->getLong64("stZdecUps"      , 200);
      handradInvertDirection      = preferences->getBool  ("handEncInv"     , false);
      WLSheight                   = preferences->getFloat ("WLSheight"      , 0);
      WZWbottom                   = preferences->getBool  ("wzwBottom"      , false);
      stepperZfeed                = preferences->getFloat ("stepperZfeed"   , 1.0);
      zMin                        = preferences->getFloat ("zMin"           , 0);
      lastPosition                = preferences->getFloat ("lastPos"        , 0);
      handradSafeMode             = preferences->getBool  ("HWsafe"         , false);
      upmEncoderInvertDirection   = preferences->getBool  ("upmEncInv"      , false);
      backlashSteps               = preferences->getLong  ("blSteps"        , 0);
      digits3                     = preferences->getBool  ("digits3"        , false);
      upmEncoderSteps             = preferences->getLong  ("upmEncStp"      , 600);

      // X-Achse laden
      threadXpitch                = preferences->getFloat ("threadXpitch"   , 1.0);
      stepperXstepsPerRound       = preferences->getLong64("stepXstPR"      , 800);
      stepperXinvertDir           = preferences->getBool  ("stXinvDir"      , false);
      stepperXmaxUpm              = preferences->getLong64("stXmaxUpm"      , 300);
      stepperXaccUps              = preferences->getLong64("stXaccUps"      , 200);
      stepperXdecUps              = preferences->getLong64("stXdecUps"      , 200);
      stepperXfeed                = preferences->getFloat ("stepperXfeed"   , 0.2);
      backlashStepsX              = preferences->getLong  ("blStepsX"       , 0);
taperStartDia               = preferences->getFloat ("taperStartDia"  , 20.0);
taperEndDia                 = preferences->getFloat ("taperEndDia"    , 25.0);
taperLength                 = preferences->getFloat ("taperLength"    , 50.0);
cycleStepX                  = preferences->getFloat ("cycleStepX"     , 0.10);
cycleRetractX               = preferences->getFloat ("cycleRetractX"  , 1.00);
sphereDia                   = preferences->getFloat ("sphereDia"      , 40.0);
sphereFull                  = preferences->getBool  ("sphereFull"     , false);
toolWidth                   = preferences->getFloat ("toolWidth"      , 2.00);
updateTaperRatio();
}
// ********************************************************************************* Setup-Seiten (0 .. 26)
void doSetup() {
if (setupHandrad->getID() == -1000) {
loadAll();
setupHandrad->setID(0);
}
if (setupPage == 0) {
stepperZstepsPerRound = (int)setupEntry("Z Schritte/U", 1000 + setupPage, stepperZstepsPerRound, 0, 200, 10000, 10, 1, 100, 0);
}
if (setupPage == 1) {
stepperZmaxUpm = (int)setupEntry("Z maximale UPM", 1000 + setupPage, stepperZmaxUpm, 0, 10, 3000, 10, 1, 100, 0);
}
if (setupPage == 2) {
stepperZaccUps = (int)setupEntry("Z Beschleunigung", 1000 + setupPage, stepperZaccUps, 0, 10, 3000, 10, 1, 100, 0);
}
if (setupPage == 3) {
stepperZdecUps = (int)setupEntry("Z Verzögerung", 1000 + setupPage, stepperZdecUps, 0, 10, 3000, 10, 1, 100, 0);
}
if (setupPage == 4) {
stepperZinvertDir = (bool)setupEntry("Z Drehrichtung", 1000 + setupPage, stepperZinvertDir, 0, 0, 1, 1, 1, 1, 1, "Rechts", "Links");
}
if (setupPage == 5) {
threadZpitch = (float)setupEntry("Z Spindelsteigung", 1000 + setupPage, threadZpitch, 2, 0.5, 10.0, 0.1, 0.01, 0.1, 0);
}
if (setupPage == 6) {
handradInvertDirection = (bool)setupEntry("Handrad Drehrichtung", 1000 + setupPage, handradInvertDirection, 0, 0, 1, 1, 1, 1, 1, "Rechts", "Links");
}
if (setupPage == 7) {
upmEncoderInvertDirection = (bool)setupEntry("UPM-Enc. Drehrichtung", 1000 + setupPage, upmEncoderInvertDirection, 0, 0, 1, 1, 1, 1, 1, "Rechts", "Links");
}
if (setupPage == 8) {
upmEncoderSteps = (int)setupEntry("UPM Schritte/U", 1000 + setupPage, upmEncoderSteps, 0, 10, 10000, 10, 1, 100, 0);
}
if (setupPage == 9) {
backlashSteps = (long)setupEntry("Z Spindelspiel", 1000 + setupPage, backlashSteps, 0, 0, 100000, 10, 1, 100, 0);
backlashMode = true;
} else {
backlashMode = false;
}
if (setupPage == 10) {
digits3 = (bool)setupEntry("Nachkommastellen", 1000 + setupPage, digits3, 0, 0, 1, 1, 1, 1, 1, "0.00", "0.000");
}
// --- X-Achse Setup-Seiten (11 .. 26) ---
if (setupPage == 11) {
stepperXstepsPerRound = (int)setupEntry("X Schritte/U", 1000 + setupPage, stepperXstepsPerRound, 0, 200, 10000, 10, 1, 100, 0);
}
if (setupPage == 12) {
stepperXmaxUpm = (int)setupEntry("X maximale UPM", 1000 + setupPage, stepperXmaxUpm, 0, 10, 3000, 10, 1, 100, 0);
}
if (setupPage == 13) {
stepperXaccUps = (int)setupEntry("X Beschleunigung", 1000 + setupPage, stepperXaccUps, 0, 10, 3000, 10, 1, 100, 0);
}
if (setupPage == 14) {
stepperXdecUps = (int)setupEntry("X Verzögerung", 1000 + setupPage, stepperXdecUps, 0, 10, 3000, 10, 1, 100, 0);
}
if (setupPage == 15) {
stepperXinvertDir = (bool)setupEntry("X Drehrichtung", 1000 + setupPage, stepperXinvertDir, 0, 0, 1, 1, 1, 1, 1, "Rechts", "Links");
}
if (setupPage == 16) {
threadXpitch = (float)setupEntry("X Spindelsteigung", 1000 + setupPage, threadXpitch, 2, 0.2, 10.0, 0.1, 0.01, 0.1, 0);
}
if (setupPage == 17) {
backlashStepsX = (long)setupEntry("X Spindelspiel", 1000 + setupPage, backlashStepsX, 0, 0, 100000, 10, 1, 100, 0);
backlashModeX = true;
} else {
backlashModeX = false;
}
if (setupPage == 18) {
taperStartDia = (float)setupEntry("Kegel Start-D", 1000 + setupPage, taperStartDia, 2, 0.0, 500.0, 0.1, 0.01, 1.0, 0);
}
if (setupPage == 19) {
taperEndDia = (float)setupEntry("Kegel End-D", 1000 + setupPage, taperEndDia, 2, 0.0, 500.0, 0.1, 0.01, 1.0, 0);
}
if (setupPage == 20) {
taperLength = (float)setupEntry("Kegel Länge", 1000 + setupPage, taperLength, 2, 0.1, 1000.0, 0.1, 0.01, 1.0, 0);
}
updateTaperRatio();
if (setupPage == 21) {
cycleStepX = (float)setupEntry("Zyklus Zustell. X", 1000 + setupPage, cycleStepX, 2, 0.01, 5.0, 0.01, 0.01, 0.1, 0);
}
if (setupPage == 22) {
cycleRetractX = (float)setupEntry("Zyklus Freifahren X", 1000 + setupPage, cycleRetractX, 2, 0.01, 5.0, 0.01, 0.01, 0.1, 0);
}
if (setupPage == 23) {
sphereDia = (float)setupEntry("Kugel Durchm.", 1000 + setupPage, sphereDia, 2, 2.0, 300.0, 0.1, 0.01, 1.0, 0);
}
if (setupPage == 24) {
sphereFull = (bool)setupEntry("Kugel Form", 1000 + setupPage, sphereFull, 0, 0, 1, 1, 1, 1, 1, "Spinner", "Vollkugel");
}
if (setupPage == 25) {
rapidZmaxUpm = (int)setupEntry("Z Eilgang UPM", 1000 + setupPage, rapidZmaxUpm, 0, 10, 3000, 10, 1, 100, 0);
}
if (setupPage == 26) {
toolWidth = (float)setupEntry("Stahlbreite mm", 1000 + setupPage, toolWidth, 2, 0.0, 10.0, 0.1, 0.01, 1.0, 0);
}
lastPage = 26;
}
void setupScreen() {
if (!screen) return;
float factor = setupHandrad ? setupHandrad->getMillimeterStep() : 0.1;
if (setupEntryType == 1) {
screen->displayInput2choice(setupEntryTitle, setupEntryChoiceA, setupEntryChoiceB, 2, (int)setupEntryValue);
} else {
screen->displayInputNumber(setupEntryTitle, setupEntryValue, setupEntryDecimals, factor);
}
}
void endScreen() {
saveAll();
setupHandrad->setID(0);
if (screen) screen->setupEndScreen();
}
// ********************************************************************************* Getter & Setter
int    GET_RUNAS()                    { return RUNAS; }
void   SET_RUNAS(int val)             { RUNAS = val; preferences->putInt("RUNAS", val); }
float  GETthreadZpitch()              { return threadZpitch; }
long   GETstepperZstepsPerRound()     { return stepperZstepsPerRound; }
bool   GETstepperZinvertDir()         { return stepperZinvertDir; }
long   GETstepperZmaxUpm()            { return stepperZmaxUpm; }
long   GETrapidZmaxUpm()              { return rapidZmaxUpm; }
long   GETstepperZaccUps()            { return stepperZaccUps; }
long   GETstepperZdecUps()            { return stepperZdecUps; }
float  GETstepperZfeed()              { return stepperZfeed; }
void   SETstepperZfeed(float val)     { stepperZfeed = val; preferences->putFloat("stepperZfeed", val); }
long   GETbacklashSteps()             { return backlashSteps; }
float  GETthreadXpitch()              { return threadXpitch; }
long   GETstepperXstepsPerRound()     { return stepperXstepsPerRound; }
bool   GETstepperXinvertDir()         { return stepperXinvertDir; }
long   GETstepperXmaxUpm()            { return stepperXmaxUpm; }
long   GETstepperXaccUps()            { return stepperXaccUps; }
long   GETstepperXdecUps()            { return stepperXdecUps; }
float  GETstepperXfeed()              { return stepperXfeed; }
void   SETstepperXfeed(float val)     { stepperXfeed = val; preferences->putFloat("stepperXfeed", val); }
long   GETbacklashStepsX()            { return backlashStepsX; }
float  GETtaperStartDia()             { return taperStartDia; }
void   SETtaperStartDia(float val)    { taperStartDia = val; updateTaperRatio(); }
float  GETtaperEndDia()               { return taperEndDia; }
void   SETtaperEndDia(float val)      { taperEndDia = val;   updateTaperRatio(); }
float  GETtaperLength()               { return taperLength; }
void   SETtaperLength(float val)      { taperLength = val;   updateTaperRatio(); }
float  GETtaperRatio()                { return taperRatio; }
float  GETcycleStepX()                { return cycleStepX; }
float  GETcycleRetractX()             { return cycleRetractX; }
bool   GEThandradInvertDirection()    { return handradInvertDirection; }
bool   GETupmEncoderInvertDirection() { return upmEncoderInvertDirection; }
long   GETupmEncoderSteps()           { return upmEncoderSteps; }
bool   GETdigits3()                   { return digits3; }
float  GETzMin()                      { return zMin; }
void   SETzMin(float val)             { zMin = val; preferences->putFloat("zMin", val); }
float  GETlastPosition()              { return lastPosition; }
void   SETlastPosition(float val)     { lastPosition = val; preferences->putFloat("lastPos", val); }
float  GETsphereDia()                 { return sphereDia; }
bool   GETsphereFull()                { return sphereFull; }
float  GETtoolWidth()                 { return toolWidth; }
// Getter für CYD-Setup-Anzeige
String GETsetupEntryTitle()           { return setupEntryTitle; }
float  GETsetupEntryValue()           { return setupEntryValue; }
int    GETsetupEntryDecimals()        { return setupEntryDecimals; }
int    GETsetupEntryType()            { return setupEntryType; }
String GETsetupEntryChoiceA()         { return setupEntryChoiceA; }
String GETsetupEntryChoiceB()         { return setupEntryChoiceB; }


};