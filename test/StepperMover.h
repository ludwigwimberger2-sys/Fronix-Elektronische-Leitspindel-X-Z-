#pragma once

class StepperMover {
  private:
    ESP_FlexyStepper *stepper1; // Z-Achse
    ESP_FlexyStepper *stepper2; // X-Achse
    Display *screen;
    Handrad *handradZ;
    Handrad *handradX;
    Setup *setup;

    // Z-Achse Parameter
    float threadZpitch;
    long  stepperZstepsPerRound;
    bool  stepperZinvertDir;
    long  stepperZmaxUpm;
    long  rapidZmaxUpm = 400; // Begrenzte Eilgang-Drehzahl (U/min)
    long  stepperZaccUps;
    long  stepperZdecUps;
    float stepperZfeed;

    // X-Achse Parameter
    float threadXpitch;
    long  stepperXstepsPerRound;
    bool  stepperXinvertDir;
    long  stepperXmaxUpm;
    long  stepperXaccUps;
    long  stepperXdecUps;
    float stepperXfeed;
    long  backlashStepsX;
    float taperStartDia;
    float taperEndDia;
    float taperLength;
    float taperRatio;
    float cycleStepX;
    float cycleRetractX;
    float sphereDia  = 20.0;
    bool  sphereFull = false;
    double sphereArcS = 0.0; // Aktuelle Bogenlänge entlang des Viertelkreises (mm)

    long  backlashSteps;
    int   gearMoveDir = 0;
    bool  pingPongZ = false;

    float targetZ = 0.0;
    float activeLimitZ = 0.0;
    float targetX = 0.0;
    float activeLimitX = 0.0;
    bool  useTargetX = false;

    // X-Achsen-Modi:
    // 0 = Handrad Z & X getrennt
    // 1 = Planzug X
    // 2 = Kegeldrehen (Einzelschnitt oder Kegel-Automatik)
    // 3 = Automatik-Zyklus (Zylindrisch / Gewinde)
    // 4 = Kugeldrehen / Propellerspinner (Einzelschnitt oder Spinner-Automatik)
    int   xAxisMode = 0;

    // Automatik-Zyklus Zustände (Zylindrisch & Kegel)
    bool  autoCycleActive = false;
    int   cycleState = 0;        // 0=Idle, 1=Cutting, 2=RetractX, 3=ReturnZ, 4=InfeedX
    float cycleStartZ = 0.0;
    float cycleBaseX = 0.0;
    float cycleCurrentDepth = 0.0;
    float cycleTotalDepth = 0.0;
    float cycleInfeedSign = -1.0;

    // Spinner-Automatik Zustände (Z-Offset-Zustellung + 3x Schlichten mit 1/3 Zustellung)
    bool  sphereAutoActive = false;
    float sphereZOffset    = 0.0;
    int   sphereCycleStep  = 0;  // 0=Aus, 1=Bogen schneiden, 2=Abheben X, 3=Zurück auf Z-Offset

    // Spindel-Synchronisation (Nulldurchgang / 0°-Trigger)
    bool   waitForSpindleZero = false;
    long   spindleZeroOffsetTicks = 0;
    long   prevModTicks = -1;

    long   lastEncoderCount = 0;
    double stepRemainderZ = 0.0;
    double stepRemainderX = 0.0;
    long   taperRefZ = 0;
    long   taperRefX = 0;

    void applyNormalSpeedZ() {
      if (stepper1 && threadZpitch > 0) {
        stepper1->setSpeedInMillimetersPerSecond(((float)stepperZmaxUpm / 60.0) * threadZpitch);
      }
    }

    void applyRapidSpeedZ() {
      if (stepper1 && threadZpitch > 0) {
        stepper1->setSpeedInMillimetersPerSecond(((float)rapidZmaxUpm / 60.0) * threadZpitch);
      }
    }

  public:
    void begin(ESP_FlexyStepper *motorZ, ESP_FlexyStepper *motorX, Display *displayClass, Handrad *hrZ, Handrad *hrX, Setup *setupClass) {
      stepper1 = motorZ;
      stepper2 = motorX;
      screen   = displayClass;
      handradZ = hrZ;
      handradX = hrX;
      setup    = setupClass;
      updateSetupValues();
    }

    void updateSetupValues() {
      if (!setup) return;

      threadZpitch          = setup->GETthreadZpitch();
      stepperZstepsPerRound = setup->GETstepperZstepsPerRound();
      stepperZinvertDir     = setup->GETstepperZinvertDir();
      stepperZmaxUpm        = setup->GETstepperZmaxUpm();
      rapidZmaxUpm          = setup->GETrapidZmaxUpm();
      stepperZaccUps        = setup->GETstepperZaccUps();
      stepperZdecUps        = setup->GETstepperZdecUps();
      stepperZfeed          = setup->GETstepperZfeed();
      backlashSteps         = setup->GETbacklashSteps();

      threadXpitch          = setup->GETthreadXpitch();
      stepperXstepsPerRound = setup->GETstepperXstepsPerRound();
      stepperXinvertDir     = setup->GETstepperXinvertDir();
      stepperXmaxUpm        = setup->GETstepperXmaxUpm();
      stepperXaccUps        = setup->GETstepperXaccUps();
      stepperXdecUps        = setup->GETstepperXdecUps();
      stepperXfeed          = setup->GETstepperXfeed();
      backlashStepsX        = setup->GETbacklashStepsX();
      taperStartDia         = setup->GETtaperStartDia();
      taperEndDia           = setup->GETtaperEndDia();
      taperLength           = setup->GETtaperLength();
      taperRatio            = setup->GETtaperRatio();
      cycleStepX            = setup->GETcycleStepX();
      cycleRetractX         = setup->GETcycleRetractX();
      sphereDia             = setup->GETsphereDia();
      sphereFull            = setup->GETsphereFull();

      if (stepper1 && threadZpitch > 0) {
        float curZ = stepper1->getCurrentPositionInMillimeters();
        float spmZ = (float)stepperZstepsPerRound / threadZpitch;
        stepper1->setStepsPerMillimeter(spmZ);
        stepper1->setCurrentPositionInMillimeters(curZ);
        applyNormalSpeedZ();
        stepper1->setAccelerationInMillimetersPerSecondPerSecond((float)stepperZaccUps * threadZpitch);
        stepper1->setDecelerationInMillimetersPerSecondPerSecond((float)stepperZdecUps * threadZpitch);
      }

      if (stepper2 && threadXpitch > 0) {
        float curX = stepper2->getCurrentPositionInMillimeters();
        float spmX = (float)stepperXstepsPerRound / threadXpitch;
        stepper2->setStepsPerMillimeter(spmX);
        stepper2->setCurrentPositionInMillimeters(curX);
        stepper2->setSpeedInMillimetersPerSecond(((float)stepperXmaxUpm / 60.0) * threadXpitch);
        stepper2->setAccelerationInMillimetersPerSecondPerSecond((float)stepperXaccUps * threadXpitch);
        stepper2->setDecelerationInMillimetersPerSecondPerSecond((float)stepperXdecUps * threadXpitch);
      }
    }

    // --- Positionen & Nullen ---
    float getPositionZ() { return stepper1 ? stepper1->getCurrentPositionInMillimeters() : 0.0; }
    float getPositionX() { return stepper2 ? stepper2->getCurrentPositionInMillimeters() : 0.0; }

    void setZeroZ() {
      if (stepper1) {
        stepper1->setCurrentPositionInMillimeters(0.0);
        stepper1->setTargetPositionInMillimeters(0.0);
      }
      if (handradZ) handradZ->setMillimeterValue(0.0);
    }

    void setZeroX() {
      if (stepper2) {
        stepper2->setCurrentPositionInMillimeters(0.0);
        stepper2->setTargetPositionInMillimeters(0.0);
      }
      if (handradX) handradX->setMillimeterValue(0.0);
    }

    void setSpindleZeroOffset(long currentEncoderCount, long encoderStepsPerRev) {
      long ticksPerRev = (encoderStepsPerRev > 0 ? encoderStepsPerRev : 600) * 4;
      long mod = currentEncoderCount % ticksPerRev;
      if (mod < 0) mod += ticksPerRev;
      spindleZeroOffsetTicks = mod;
    }

    bool isWaitingForSpindleZero() { return waitForSpindleZero; }

    void setTargetZ(float val) {
      targetZ = val;
      activeLimitZ = val;
    }
    float getTargetZ() { return targetZ; }

    void setTargetX(float val) {
      targetX = val;
      activeLimitX = val;
      useTargetX = true;
    }
    float getTargetX() { return targetX; }
    void clearTargetX() {
      useTargetX = false;
      targetX = 0.0;
      activeLimitX = 0.0;
    }

    void setFeed(float val) {
      if (val < 0.01) val = 0.01;
      stepperZfeed = val;
      stepperXfeed = val;
      if (setup) {
        setup->SETstepperZfeed(val);
        setup->SETstepperXfeed(val);
      }
    }
    float getFeed() { return stepperZfeed; }

        // --- KEGEL-AUTOMATIK STARTEN ---
    void startTaperCycle(long currentEncoderCount) {
      if (!stepper1 || !stepper2) return;
      float curZ = getPositionZ();

      float destZ = targetZ;
      if (abs(destZ - curZ) < 0.01) {
        if (taperLength > 0.01) {
          destZ = curZ - taperLength;
          targetZ = destZ;
          if (screen) screen->setMotorTarget(destZ);
        } else {
          return;
        }
      }

      applyNormalSpeedZ();
      xAxisMode = 2;
      autoCycleActive = true;
      sphereAutoActive = false;
      cycleStartZ = curZ;
      cycleBaseX  = getPositionX();

      float diaDiff = abs(taperEndDia - taperStartDia);
      if (diaDiff < 0.01) diaDiff = abs(targetX - cycleBaseX);
      if (diaDiff < 0.01) diaDiff = cycleStepX;

      cycleTotalDepth = diaDiff;

      // Zustellrichtung X: Bei Ihnen ist Zustellen ins Werkstück = Minus (-1.0), Abheben nach außen = Plus (+1.0)
      if (abs(targetX - cycleBaseX) >= 0.01) {
        cycleInfeedSign = (targetX >= cycleBaseX) ? 1.0 : -1.0;
      } else {
        cycleInfeedSign = +1.0; // Standard Außenkegel: Zustellung ins Minus, Rückzug ins Plus (nach außen)
      }

      cycleCurrentDepth = (cycleStepX > cycleTotalDepth) ? cycleTotalDepth : cycleStepX;
      float firstStartX = cycleBaseX + (cycleCurrentDepth * cycleInfeedSign);

      activeLimitZ = destZ;
      gearMoveDir = (destZ > curZ) ? 2 : -2;
      lastEncoderCount = currentEncoderCount;
      stepRemainderZ = 0.0;
      stepRemainderX = 0.0;
      waitForSpindleZero = false;

      stepper2->setTargetPositionInMillimeters(firstStartX);
      cycleState = 4;
    }



    // --- SPINNER-AUTOMATIK STARTEN (inkl. 3x Schlichten mit 1/3 Zustellung) ---
    void startSphereAutoCycle(long currentEncoderCount) {
      if (!stepper1 || !stepper2) return;
      double D = (double)sphereDia;
      double R = D / 2.0;
      if (R < 0.5) return;

      xAxisMode = 4;
      autoCycleActive = false;
      sphereAutoActive = true;
      sphereZOffset = (float)R;
      sphereArcS = 0.0;

      float stepNow = (sphereZOffset <= cycleStepX + 0.001) ? (cycleStepX / 3.0) : cycleStepX;
      if (stepNow < 0.01) stepNow = 0.01;
      sphereZOffset -= stepNow;
      if (sphereZOffset < 0.005) sphereZOffset = 0.0;

      // Einstech-Startpunkt knapp vor der Zylinderecke berechnen
      double zStartMm = sphereZOffset;
      double xStartMm = 0.0;
      if (sphereZOffset > 0.15) {
        double cosEntry   = max(-1.0, min(1.0, 1.0 - ((double)sphereZOffset / R)));
        double thetaEntry = acos(cosEntry);
        double startArc   = max(0.0, (thetaEntry * R) - 0.3);
        double thStart    = startArc / R;
        zStartMm = sphereZOffset - R * (1.0 - cos(thStart));
        xStartMm = -D * sin(thStart);
      }

      applyRapidSpeedZ();
      stepper1->setTargetPositionInMillimeters(zStartMm);
      stepper2->setTargetPositionInMillimeters(xStartMm);

      activeLimitZ = sphereZOffset - (float)R;
      gearMoveDir = -2;
      lastEncoderCount = currentEncoderCount;
      stepRemainderZ = 0.0;
      stepRemainderX = 0.0;
      waitForSpindleZero = false;
      sphereCycleStep = 3;
    }


// --- SPINNER-EINZELSCHNITT STARTEN (dir = -1 nach außen bis -R, dir = +1 zurück zur Spitze 0.00) ---
void startSphereSinglePass(int dir, long currentEncoderCount) {
if (!stepper1 || !stepper2) return;
double R = (double)sphereDia / 2.0;
if (R < 0.5) return;
applyNormalSpeedZ();
xAxisMode = 4;
autoCycleActive = false;
sphereAutoActive = false;
sphereZOffset = 0.0;
sphereCycleStep = 0;
double curZ = abs((double)getPositionZ());
if (curZ > R) curZ = R;
double cosVal = 1.0 - (curZ / R);
if (cosVal < -1.0) cosVal = -1.0;
if (cosVal >  1.0) cosVal =  1.0;
sphereArcS = acos(cosVal) * R;
activeLimitZ = (dir < 0) ? -(float)R : 0.0;
gearMoveDir = (dir < 0) ? -2 : 2;
lastEncoderCount = currentEncoderCount;
stepRemainderZ = 0.0;
stepRemainderX = 0.0;
waitForSpindleZero = false;
}
void setGearMove(int dir, long currentEncoderCount) {
applyNormalSpeedZ();
gearMoveDir = dir;
lastEncoderCount = currentEncoderCount;
sphereArcS = 0.0;
stepRemainderZ = 0.0;
stepRemainderX = 0.0;
autoCycleActive = (xAxisMode == 3);
sphereAutoActive = false;
sphereZOffset = 0.0;
sphereCycleStep = 0;
if (gearMoveDir != 0 && stepper1 && stepper2) {
waitForSpindleZero = (xAxisMode != 4 && xAxisMode != 1);
taperRefZ = stepper1->getCurrentPositionInSteps();
taperRefX = stepper2->getCurrentPositionInSteps();
if (xAxisMode == 3) {
cycleStartZ = getPositionZ();
cycleBaseX  = getPositionX();
float totalDepth = abs(targetX - cycleBaseX);
if (totalDepth < 0.005) {
gearMoveDir = 0;
cycleState = 0;
autoCycleActive = false;
waitForSpindleZero = false;
return;
}
cycleTotalDepth = totalDepth;
cycleInfeedSign = (targetX >= cycleBaseX) ? 1.0 : -1.0;
cycleCurrentDepth = (cycleStepX > totalDepth) ? totalDepth : cycleStepX;
stepper2->setTargetPositionInMillimeters(cycleBaseX + (cycleCurrentDepth * cycleInfeedSign));
cycleState = 4;
}
} else {
waitForSpindleZero = false;
autoCycleActive = false;
cycleState = 0;
if (handradZ) handradZ->setMillimeterValue(getPositionZ());
if (handradX) handradX->setMillimeterValue(getPositionX());
}
}
void startGearToPositionZ(float destMm, long currentEncoderCount) {
float curZ = getPositionZ();
if (abs(destMm - curZ) < 0.005) return;
activeLimitZ = destMm;
int dir = (destMm > curZ) ? 2 : -2;
setGearMove(dir, currentEncoderCount);
}
void startGearToPositionX(float destMm, long currentEncoderCount) {
float curX = getPositionX();
if (abs(destMm - curX) < 0.005) return;
activeLimitX = destMm;
useTargetX = true;
xAxisMode = 1;
int dir = (destMm > curX) ? 2 : -2;
setGearMove(dir, currentEncoderCount);
waitForSpindleZero = false;
}
void rapidMoveZ(float posMm) {
if (gearMoveDir == 0 && stepper1) {
applyRapidSpeedZ();
stepper1->setTargetPositionInMillimeters(posMm);
if (handradZ) handradZ->setMillimeterValue(posMm);
}
}
void rapidMoveX(float posMm) {
if (gearMoveDir == 0 && stepper2) {
stepper2->setTargetPositionInMillimeters(posMm);
if (handradX) handradX->setMillimeterValue(posMm);
}
}
int  getGearMove() { return gearMoveDir; }
void setPingPongZ(bool val) { pingPongZ = val; }
bool getPingPongZ() { return pingPongZ; }
void setXAxisMode(int mode) {
xAxisMode = mode % 5;
autoCycleActive = false;
sphereAutoActive = false;
sphereZOffset = 0.0;
sphereCycleStep = 0;
cycleState = 0;
if (stepper1 && stepper2) {
taperRefZ = stepper1->getCurrentPositionInSteps();
taperRefX = stepper2->getCurrentPositionInSteps();
}
}
int  getXAxisMode() { return xAxisMode; }
void nextXAxisMode() { setXAxisMode(xAxisMode + 1); }
void stopAll() {
gearMoveDir = 0;
cycleState = 0;
autoCycleActive = false;
sphereAutoActive = false;
sphereZOffset = 0.0;
sphereCycleStep = 0;
waitForSpindleZero = false;
applyNormalSpeedZ();
if (stepper1) stepper1->setTargetPositionToStop();
if (stepper2) stepper2->setTargetPositionToStop();
if (handradZ) handradZ->setMillimeterValue(getPositionZ());
if (handradX) handradX->setMillimeterValue(getPositionX());
}


// --- Echtzeit-Loop (läuft auf Core 0) ---
void loop(long currentEncoderCount, long encoderStepsPerRev) {
if (!stepper1 || !stepper2) return;
long deltaTicks = currentEncoderCount - lastEncoderCount;
lastEncoderCount = currentEncoderCount;
long ticksPerRevLong = (encoderStepsPerRev > 0 ? encoderStepsPerRev : 600) * 4;
long curMod = (currentEncoderCount - spindleZeroOffsetTicks) % ticksPerRevLong;
if (curMod < 0) curMod += ticksPerRevLong;
// 1. Handrad-Betrieb (solange Gear AUS)
if (gearMoveDir == 0) {
prevModTicks = curMod;
if (stepper1->motionComplete()) {
applyNormalSpeedZ();
}
if (handradZ) stepper1->setTargetPositionInMillimeters(handradZ->getMillimeterValue());
if (handradX) stepper2->setTargetPositionInMillimeters(handradX->getMillimeterValue());
return;
}
double ticksPerRev = (double)ticksPerRevLong;
double dirSign     = (gearMoveDir > 0) ? 1.0 : -1.0;
bool stopAtLimit   = (abs(gearMoveDir) == 2);
double spmZ = (double)stepperZstepsPerRound / (double)threadZpitch;
double spmX = (double)stepperXstepsPerRound / (double)threadXpitch;
// =================================================================
// AUTOMATIK-STEUERUNG FÜR ZUSTELLUNG, FREIFAHREN & RÜCKZUG (Zyl. & Kegel)
// =================================================================
if (autoCycleActive && cycleState != 1) {
prevModTicks = curMod;
if (cycleState == 4) {
if (stepper1->motionComplete() && stepper2->motionComplete()) {
applyNormalSpeedZ();
stepRemainderZ = 0.0;
stepRemainderX = 0.0;
taperRefZ = stepper1->getCurrentPositionInSteps();
taperRefX = stepper2->getCurrentPositionInSteps();
if (xAxisMode == 3) {
waitForSpindleZero = true;
}
cycleState = 1;
}
} else if (cycleState == 2) {
if (stepper2->motionComplete()) {
applyRapidSpeedZ();
stepper1->setTargetPositionInMillimeters(cycleStartZ);
cycleState = 3;
}
} else if (cycleState == 3) {
if (stepper1->motionComplete()) {
applyNormalSpeedZ();
if (cycleCurrentDepth >= cycleTotalDepth - 0.001) {
stepper2->setTargetPositionInMillimeters(cycleBaseX);
cycleState = 0;
autoCycleActive = false;
gearMoveDir = 0;
} else {
cycleCurrentDepth += cycleStepX;
if (cycleCurrentDepth > cycleTotalDepth) cycleCurrentDepth = cycleTotalDepth;
stepper2->setTargetPositionInMillimeters(cycleBaseX + (cycleCurrentDepth * cycleInfeedSign));
cycleState = 4;
}
}
}
return;
}
// 2. Nulldurchgangs-Trigger (0°) abwarten, falls aktiv
if (waitForSpindleZero) {
if (deltaTicks == 0 || prevModTicks == -1) {
prevModTicks = curMod;
return;
}
bool crossedZero = false;
if (deltaTicks > 0 && curMod < prevModTicks) {
crossedZero = true;
deltaTicks = curMod;
} else if (deltaTicks < 0 && curMod > prevModTicks) {
crossedZero = true;
deltaTicks = -(ticksPerRevLong - curMod);
}
prevModTicks = curMod;
if (!crossedZero) return;
waitForSpindleZero = false;
stepRemainderZ = 0.0;
stepRemainderX = 0.0;
} else {
prevModTicks = curMod;
}
if (deltaTicks == 0) return;
double absTicks = (double)abs(deltaTicks);
// FALL A: Zylindrischer Automatik-Zyklus (xAxisMode == 3)
if (xAxisMode == 3) {
double dMmZ = (absTicks / ticksPerRev) * (double)stepperZfeed * dirSign;
stepRemainderZ += dMmZ * spmZ;
long stZ = (long)stepRemainderZ;
if (stZ != 0) {
stepRemainderZ -= stZ;
long nextStepsZ = stepper1->getTargetPositionInSteps() + stZ;
long limitZ = (long)round(targetZ * spmZ);
bool reachedZ = (dirSign > 0) ? (nextStepsZ >= limitZ) : (nextStepsZ <= limitZ);
if (reachedZ) {
nextStepsZ = limitZ;
stepRemainderZ = 0.0;
stepper1->setTargetPositionInSteps(nextStepsZ);
stepper2->setTargetPositionInMillimeters(cycleBaseX - (cycleRetractX * cycleInfeedSign));
cycleState = 2;
} else {
stepper1->setTargetPositionInSteps(nextStepsZ);
}
}
return;
}
// FALL B: Synchronisierter Planzug (xAxisMode == 1)
if (xAxisMode == 1) {
double feedX = (stepperXfeed > 0.001) ? (double)stepperXfeed : (double)stepperZfeed;
double dMmX = (absTicks / ticksPerRev) * feedX * dirSign;
stepRemainderX += dMmX * spmX;
long stX = (long)stepRemainderX;
if (stX != 0) {
stepRemainderX -= stX;
long nextStepsX = stepper2->getTargetPositionInSteps() + stX;
if (stopAtLimit) {
long limitX = (long)round(activeLimitX * spmX);
if ((dirSign > 0 && nextStepsX >= limitX) || (dirSign < 0 && nextStepsX <= limitX)) {
nextStepsX = limitX;
stepRemainderX = 0.0;
gearMoveDir = 0;
xAxisMode = 0;
}
}
stepper2->setTargetPositionInSteps(nextStepsX);
}
return;
}
      // FALL D: Kugeldrehen / Propellerspinner über echten Kreiswinkel θ (0° .. 90°)
      if (xAxisMode == 4) {
        if (sphereAutoActive && sphereCycleStep != 1) {

          if (sphereCycleStep == 2) { // Abheben X abwarten
            if (stepper2->motionComplete()) {
              applyRapidSpeedZ();
              if (sphereZOffset <= 0.001) {
                stepper1->setTargetPositionInMillimeters(0.0);
                stepper2->setTargetPositionInMillimeters(0.0);
                sphereAutoActive = false;
                sphereCycleStep = 0;
                gearMoveDir = 0;
              } else {
                float stepNow = (sphereZOffset <= cycleStepX + 0.001) ? (cycleStepX / 3.0) : cycleStepX;
                if (stepNow < 0.01) stepNow = 0.01;

                sphereZOffset -= stepNow;
                if (sphereZOffset < 0.005) sphereZOffset = 0.0;

                // Berechne Einstech-Startpunkt knapp vor der Zylinderecke (Z = +0.15 mm)
                double R = (double)sphereDia / 2.0;
                double D = (double)sphereDia;
                double zStartMm = sphereZOffset;
                double xStartMm = 0.0;

                if (sphereZOffset > 0.15 && R > 0.5) {
                  double cosEntry   = max(-1.0, min(1.0, 1.0 - ((double)sphereZOffset / R)));
                  double thetaEntry = acos(cosEntry);
                  double startArc   = max(0.0, (thetaEntry * R) - 0.3);
                  double thStart    = startArc / R;
                  zStartMm = sphereZOffset - R * (1.0 - cos(thStart));
                  xStartMm = -D * sin(thStart);
                }

                stepper1->setTargetPositionInMillimeters(zStartMm);
                stepper2->setTargetPositionInMillimeters(xStartMm);
                sphereCycleStep = 3;
              }
            }

          } else if (sphereCycleStep == 3) { // Warten bis Startpunkt erreicht ist
            applyRapidSpeedZ();
            if (stepper1->motionComplete() && stepper2->motionComplete()) {
              applyNormalSpeedZ();
              double D = (double)sphereDia;
              double R = D / 2.0;
              activeLimitZ = sphereZOffset - (float)R;
              gearMoveDir = -2;

              // Startwinkel berechnen, ab dem das zylindrische Rohmaterial (Z <= 0) tatsächlich berührt wird:
              // Z(theta) = sphereZOffset - R*(1 - cos(theta)) <= 0  =>  cos(theta) <= 1 - (sphereZOffset / R)
              double startArc = 0.0;
              if (sphereZOffset > 0.05 && R > 0.5) {
                double cosEntry = 1.0 - ((double)sphereZOffset / R);
                cosEntry = max(-1.0, min(1.0, cosEntry));
                double thetaEntry = acos(cosEntry);
                // 0.3 mm Sicherheitsabstand vor dem ersten Materialkontakt lassen
                startArc = max(0.0, (thetaEntry * R) - 0.3);
              }

              sphereArcS = startArc;
              stepRemainderZ = 0.0;
              sphereCycleStep = 1;
            }
          }

          return;
        }

double D = (double)sphereDia;
double R = D / 2.0;
if (R < 0.5) R = 0.5;
double maxArcS = (PI / 2.0) * R;
double zOff = sphereAutoActive ? (double)sphereZOffset : 0.0;
double curTheta = sphereArcS / R;
double speedScale = 0.15 + 0.85 * sin(curTheta);
double ds = (absTicks / ticksPerRev) * (double)stepperZfeed * 0.5 * speedScale;
bool movingFromTip = (dirSign < 0);
if (movingFromTip) {
sphereArcS += ds;
} else {
sphereArcS -= ds;
}
bool finishPass = false;
if (movingFromTip && sphereArcS >= maxArcS) {
sphereArcS = maxArcS;
finishPass = true;
} else if (!movingFromTip && sphereArcS <= 0.0) {
sphereArcS = 0.0;
finishPass = true;
}
double theta = sphereArcS / R;
double zRelNew = -R * (1.0 - cos(theta));
double xNewMm  = -D * sin(theta);
if (abs(zRelNew) < 0.005) zRelNew = 0.0;
if (abs(xNewMm)  < 0.005) xNewMm  = 0.0;
double zTargetMm = zOff + zRelNew;
if (!sphereAutoActive && stopAtLimit) {
if ((dirSign < 0 && zTargetMm <= activeLimitZ) || (dirSign > 0 && zTargetMm >= activeLimitZ)) {
zTargetMm = activeLimitZ;
double zLimAbs = min(R, abs(zTargetMm - zOff));
double thLim = acos(max(-1.0, min(1.0, 1.0 - (zLimAbs / R))));
xNewMm = -D * sin(thLim);
finishPass = true;
}
}
stepper1->setTargetPositionInSteps((long)round(zTargetMm * spmZ));
stepper2->setTargetPositionInSteps((long)round(xNewMm * spmX));
if (finishPass) {
sphereArcS = 0.0;
stepRemainderZ = 0.0;
if (sphereAutoActive) {
stepper2->setTargetPositionInMillimeters(-D - cycleRetractX);
sphereCycleStep = 2;
} else {
gearMoveDir = 0;
}
}
return;
}
// FALL C: Längszug Z & Kegeldrehen (xAxisMode == 0 oder 2)
double dMmZ = (absTicks / ticksPerRev) * (double)stepperZfeed * dirSign;
stepRemainderZ += dMmZ * spmZ;
long stZ = (long)stepRemainderZ;
if (stZ != 0) {
stepRemainderZ -= stZ;
long nextStepsZ = stepper1->getTargetPositionInSteps() + stZ;
bool finishPass = false;
if (stopAtLimit) {
long limitZ = (long)round(activeLimitZ * spmZ);
if ((dirSign > 0 && nextStepsZ >= limitZ) || (dirSign < 0 && nextStepsZ <= limitZ)) {
nextStepsZ = limitZ;
stepRemainderZ = 0.0;
finishPass = true;
}
}
stepper1->setTargetPositionInSteps(nextStepsZ);
if (xAxisMode == 2) {
long dRefZ = nextStepsZ - taperRefZ;
double dMmRefZ = (double)dRefZ / spmZ;
double dMmRefX = dMmRefZ * (double)taperRatio;
long nextStepsX = taperRefX + (long)round(dMmRefX * spmX);
stepper2->setTargetPositionInSteps(nextStepsX);
}
if (finishPass) {
if (autoCycleActive && xAxisMode == 2) {
float curX = getPositionX();
stepper2->setTargetPositionInMillimeters(curX - (cycleRetractX * cycleInfeedSign));
cycleState = 2;
} else if (pingPongZ) {
if (abs(activeLimitZ - targetZ) < 0.01) activeLimitZ = 0.0;
else activeLimitZ = targetZ;
long newLimitSteps = (long)round(activeLimitZ * spmZ);
gearMoveDir = (newLimitSteps >= nextStepsZ) ? 2 : -2;
} else {
gearMoveDir = 0;
}
}
}
}
};