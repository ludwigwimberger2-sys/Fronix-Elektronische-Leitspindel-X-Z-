#pragma once

class ButtonsELS {
  private:
    StepperMover *mover;
    Display *screen;
    Handrad *handradZ;
    Handrad *handradX;
    Setup *setup;

    bool setupActive = false;
    bool feedEditMode = false;
    int  targetEditMode = 0; // 0 = aus, 1 = Ziel Z (Z-Handrad), 2 = Ziel X (X-Handrad)
    float savedHrStep = 0.1;

    bool wasPressed[14] = { false };
    bool longHandled[14] = { false };

    void syncBothHandrads() {
      if (handradZ && mover) handradZ->setMillimeterValue(mover->getPositionZ());
      if (handradX && mover) handradX->setMillimeterValue(mover->getPositionX());
    }

  public:
    void begin(StepperMover *m, Display *d, Handrad *hrZ, Handrad *hrX, Setup *s) {
      mover = m;
      screen = d;
      handradZ = hrZ;
      handradX = hrX;
      setup = s;
      if (mover && screen && setup) {
        float feed = setup->GETstepperZfeed();
        mover->setFeed(feed);
        screen->setMotorFeed(feed);
        if (handradZ) handradZ->setMillimeterStep(0.1);
        if (handradX) handradX->setMillimeterStep(0.1);
        screen->setFactor(0.1);
      }
    }

    bool isSetupActive() {
      return setupActive;
    }

    bool isZHandradBusy() {
      return (feedEditMode || targetEditMode == 1);
    }

    bool isXHandradBusy() {
      return (targetEditMode == 2);
    }

    void loop(Button *btns, long currentEncoderCount, UpmEncoder *upm = nullptr) {
      if (!btns || !mover || !screen || !setup) return;

      int btn = -1;
      bool isLong = false;

      for (int i = 0; i < 12; i++) {
        bool pressedNow = btns->getStatePressed(i);
        bool longNow    = btns->getStateLongPress(i);

        if (longNow && !longHandled[i]) {
          longHandled[i] = true;
          btn = i;
          isLong = true;
          btns->resetState(i);
          break;
        }

        if (pressedNow) {
          wasPressed[i] = true;
        } else if (wasPressed[i]) {
          wasPressed[i] = false;
          if (!longHandled[i]) {
            btn = i;
            isLong = false;
          }
          longHandled[i] = false;
          btns->resetState(i);
          if (btn != -1) break;
        }
      }

      if (btn == -1) return;

      // ===============================================================
      // A) SETUP-MODUS AKTIV (Taste 4 lang = Setup verlassen)
      // ===============================================================
      if (setupActive) {
        if (btn == 4 && isLong) {
          setupActive = false;
          setup->endScreen();
          mover->updateSetupValues();
          bool invHr = setup->GEThandradInvertDirection();
          bool dig3  = setup->GETdigits3();
          if (handradZ) {
            handradZ->setInvertDirection(invHr);
            handradZ->setDigits3(dig3);
            handradZ->setMillimeterRange(-9999.0, 9999.0);
            handradZ->setMillimeterStep(savedHrStep);
          }
          if (handradX) {
            handradX->setInvertDirection(invHr);
            handradX->setDigits3(dig3);
            handradX->setMillimeterRange(-9999.0, 9999.0);
            handradX->setMillimeterStep(savedHrStep);
          }
          syncBothHandrads();
          if (handradZ) handradZ->getMillimeterValue();
          if (handradX) handradX->getMillimeterValue();
          syncBothHandrads();
          screen->setDigits3(dig3);
          screen->setFactor(savedHrStep);
          delay(500);
        } else if (btn == 4 && !isLong) {
          setup->setupNextPage();
        } else if (btn == 3 && !isLong) {
          setup->setupPrevPage();
        } else if (btn == 5 && !isLong && handradZ) {
          float st = handradZ->getMillimeterStep();
          if (st >= 1.0) st = 0.01;
          else st *= 10.0;
          handradZ->setMillimeterStep(st);
        }
        return;
      }

      // ===============================================================
      // B) STEIGUNG / VORSCHUB EINSTELLEN MIT Z-HANDRAD (0.01 - 10.00)
      // ===============================================================
      if (feedEditMode && handradZ) {
        if (btn == 5 && !isLong) {
          float st = handradZ->getMillimeterStep();
          if (st < 0.05) st = 0.10;
          else if (st < 0.5) st = 1.00;
          else st = 0.01;
          handradZ->setMillimeterStep(st);
          screen->setFactor(st);
        } else if (btn == 6 || btn == 1 || btn == 9) {
          feedEditMode = false;
          screen->setMotorFeedBlink(false);
          handradZ->setMillimeterValue(mover->getPositionZ());
          handradZ->setMillimeterStep(savedHrStep);
          screen->setFactor(savedHrStep);
        }
        return;
      }

      // ===============================================================
      // C) ZIELWERT SETZEN MIT Z-HANDRAD (1) ODER X-HANDRAD (2)
      // ===============================================================
      if (targetEditMode != 0) {
        Handrad *activeHr = (targetEditMode == 1) ? handradZ : handradX;
        if (btn == 5 && !isLong && activeHr) {
          float st = activeHr->getMillimeterStep();
          if (st < 0.05) st = 0.10;
          else if (st < 0.50) st = 1.00;
          else st = 0.01;
          activeHr->setMillimeterStep(st);
          screen->setFactor(st);
        } else if ((targetEditMode == 1 && btn == 3) || (targetEditMode == 2 && btn == 11) || btn == 1 || btn == 9) {
          targetEditMode = 0;
          screen->setMotorTargetBlink(false);
          screen->setMotorXTargetBlink(false);
          if (handradZ) {
            handradZ->setMillimeterValue(mover->getPositionZ());
            handradZ->setMillimeterStep(savedHrStep);
          }
          if (handradX) {
            handradX->setMillimeterValue(mover->getPositionX());
            handradX->setMillimeterStep(savedHrStep);
          }
          screen->setFactor(savedHrStep);
        }
        return;
      }

      // ===============================================================
      // D) REGULÄRER BETRIEB: DEINE 12 TASTEN (3 REIHEN x 4 TASTEN)
      // ===============================================================
      switch (btn) {
        // =================== OBEN (0..3): Z-ACHSE ====================
        case 0: // Kurz = Z Rapid auf 0 | Lang = Z nullen
          if (isLong) {
            mover->setZeroZ();
            if (handradZ) handradZ->setMillimeterValue(0.0);
            screen->setMotorPosSW(0.0);
          } else if (mover->getGearMove() == 0) {
            mover->rapidMoveZ(0.0);
          }
          break;

        case 1: // Kurz = Gear nach 0 (oder Kugel nach außen -R) | Lang = Stopp
          if (isLong || mover->getGearMove() != 0) {
            mover->stopAll();
            screen->showGearMove(0);
            syncBothHandrads();
          } else if (mover->getXAxisMode() == 4) {
            // Einzel-Kugelschnitt von der Spitze nach außen (-R)
            mover->startSphereSinglePass(-1, currentEncoderCount);
            screen->showGearMove(mover->getGearMove());
          } else {
            if (mover->getXAxisMode() == 1) mover->setXAxisMode(0);
            mover->startGearToPositionZ(0.0, currentEncoderCount);
            screen->showGearMove(mover->getGearMove());
          }
          break;

        case 2: // Kurz = Gear zum Ziel (oder Kugel zur Spitze) | Lang = Automatik-Zyklus starten
          if (mover->getGearMove() != 0) {
            mover->stopAll();
            screen->showGearMove(0);
            syncBothHandrads();
          } else {
            if (isLong) {
              int curM = mover->getXAxisMode();
              if (curM == 2) {
                // Kegel-Automatik starten
                mover->startTaperCycle(currentEncoderCount);
                screen->setXAxisMode(3);
              } else if (curM == 4) {
                // Kugel- / Spinner-Automatik starten (inkl. 3x Schlichten)
                mover->startSphereAutoCycle(currentEncoderCount);
                screen->setXAxisMode(5);
              } else {
                // Standard Auto-Zyklus (Gewinde / Schruppen Z+X)
                mover->setXAxisMode(3);
                screen->setXAxisMode(4);
                mover->startGearToPositionZ(mover->getTargetZ(), currentEncoderCount);
              }
            } else if (mover->getXAxisMode() == 4) {
              // Einzel-Kugelschnitt zurück zur Spitze (0.00)
              mover->startSphereSinglePass(1, currentEncoderCount);
            } else {
              if (mover->getXAxisMode() == 1) {
                mover->setXAxisMode(0);
                screen->setXAxisMode(0);
              }
              mover->startGearToPositionZ(mover->getTargetZ(), currentEncoderCount);
            }
            screen->showGearMove(mover->getGearMove());
          }
          break;

        case 3: // Kurz = Z Rapid zum Ziel | Lang = Z-Ziel mit Z-Handrad einstellen
          if (isLong) {
            if (mover->getGearMove() == 0 && handradZ) {
              targetEditMode = 1;
              savedHrStep = handradZ->getMillimeterStep();
              handradZ->setMillimeterValue(mover->getTargetZ());
              screen->setMotorTargetBlink(true);
            }
          } else if (mover->getGearMove() == 0) {
            mover->rapidMoveZ(mover->getTargetZ());
          }
          break;

        // ================ MITTE (4..7): EINSTELLUNGEN ================
        case 4: // Kurz = Spindelwinkel nullen | Lang = Setup öffnen
          if (isLong) {
            if (mover->getGearMove() == 0) {
              savedHrStep = handradZ ? handradZ->getMillimeterStep() : 0.1;
setupActive = true;
}
} else {
if (upm) upm->zeroDeg();
mover->setSpindleZeroOffset(currentEncoderCount, setup->GETupmEncoderSteps());
screen->setEncoderPosDeg(0.0);
}
break;
case 5: // Kurz = Handrad-Schrittweite (0.01 / 0.10 / 1.00) für beide Handräder
if (handradZ && handradX) {
float curStep = handradZ->getMillimeterStep();
float nextStep = 0.10;
if (curStep < 0.05) nextStep = 0.10;
else if (curStep < 0.50) nextStep = 1.00;
else nextStep = 0.01;
handradZ->setMillimeterStep(nextStep);
handradX->setMillimeterStep(nextStep);
screen->setFactor(nextStep);
}
break;
case 6: // Kurz = Steigung / Vorschub einstellen mit Z-Handrad (0.01 - 10.00)
if (handradZ && mover->getGearMove() == 0) {
feedEditMode = true;
savedHrStep = handradZ->getMillimeterStep();
handradZ->setMillimeterValue(mover->getFeed());
handradZ->setMillimeterStep(0.01);
screen->setFactor(0.01);
screen->setMotorFeedBlink(true);
}
break;
case 7: // Kurz = PingPong Z | Lang = Z+X Kopplungsmodus (Manuell -> Kegel -> Kugel -> Auto-Zyklus)
if (isLong) {
if (mover->getGearMove() == 0) {
int m = mover->getXAxisMode();
if (m == 0 || m == 1) {
mover->setXAxisMode(2);
screen->setXAxisMode(3); // Kegeldrehen Z+X
} else if (m == 2) {
mover->setXAxisMode(4);
screen->setXAxisMode(5); // Kugeldrehen / Propellerspinner
} else if (m == 4) {
mover->setXAxisMode(3);
screen->setXAxisMode(4); // Auto-Zyklus Z+X
} else {
mover->setXAxisMode(0);
screen->setXAxisMode(0); // Manuell Z+X
}
}
} else {
bool nextPP = !mover->getPingPongZ();
mover->setPingPongZ(nextPP);
screen->setPingPongZ(nextPP);
}
break;
// =================== UNTEN (8..11): X-ACHSE ==================
case 8: // Kurz = X Rapid auf 0 | Lang = X nullen
if (isLong) {
mover->setZeroX();
if (handradX) handradX->setMillimeterValue(0.0);
screen->setMotorXPosSW(0.0);
} else if (mover->getGearMove() == 0) {
mover->rapidMoveX(0.0);
}
break;
case 9: // Kurz = X Gear nach 0 | Lang = Stopp
if (isLong || mover->getGearMove() != 0) {
mover->stopAll();
screen->showGearMove(0);
syncBothHandrads();
} else {
mover->startGearToPositionX(0.0, currentEncoderCount);
screen->showGearMove(mover->getGearMove());
}
break;
case 10: // Kurz = X Gear zum Ziel | Lang = Stopp
if (isLong || mover->getGearMove() != 0) {
mover->stopAll();
screen->showGearMove(0);
syncBothHandrads();
} else {
mover->startGearToPositionX(mover->getTargetX(), currentEncoderCount);
screen->showGearMove(mover->getGearMove());
}
break;
case 11: // Kurz = X Rapid zum Ziel | Lang = X-Ziel mit X-Handrad einstellen
if (isLong) {
if (mover->getGearMove() == 0 && handradX) {
targetEditMode = 2;
savedHrStep = handradX->getMillimeterStep();
handradX->setMillimeterValue(mover->getTargetX());
screen->setMotorXTargetBlink(true);
}
} else if (mover->getGearMove() == 0) {
mover->rapidMoveX(mover->getTargetX());
}
break;
}
}
void updateFeedFromHandrad() {
if (!mover || !screen) return;
if (feedEditMode && handradZ) {
float newFeed = handradZ->getMillimeterValue();
if (newFeed < 0.01) {
newFeed = 0.01;
handradZ->setMillimeterValue(0.01);
} else if (newFeed > 10.00) {
newFeed = 10.00;
handradZ->setMillimeterValue(10.00);
}
mover->setFeed(newFeed);
screen->setMotorFeed(newFeed);
} else if (targetEditMode == 1 && handradZ) {
float newTargetZ = handradZ->getMillimeterValue();
mover->setTargetZ(newTargetZ);
screen->setMotorTarget(newTargetZ);
} else if (targetEditMode == 2 && handradX) {
float newTargetX = handradX->getMillimeterValue();
mover->setTargetX(newTargetX);
screen->setMotorXTarget(newTargetX);
}
}
};