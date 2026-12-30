#include <ESP32Encoder.h>
class Handrad {
  private:
 ESP32Encoder *handrad; 

    float millimeterValue;
    float millimeterStep;
    float millimeterStepMin;
    float millimeterStepMax;
    float millimeterMin;
    float millimeterMax;


    float millimeterStepState;    // Statevariablen speichern den aktuellen Wert der normalen Variablen per "saveState-Funktion"
    float millimeterStepMinState;
    float millimeterStepMaxState;
    float millimeterMinState;
    float millimeterMaxState;

    bool invertDir;
    int handradWrongValueCount;
    int idValue; // irgend ein Wert, der dem Handrad zugeordnet wird
    bool handradValueChanged;
    int64_t handradValueChangedTimer;
    int handradChangedMillis = 50;
    bool enabled;

    int pinA;
    int pinB;

    bool digits3;

  public:
    void begin(ESP32Encoder *encoder, int setPinA, int setPinB, bool invertDirection) {
      pinA = setPinA;
      pinB = setPinB;
      handrad = encoder;
      setInvertDirection(invertDirection);
      handrad->clearCount();
      handradValueChanged = false;
      handradValueChangedTimer = millis();
      enabled = true;
      digits3 = false;
    }
    void setDigits3(bool value) {
      digits3 = value;
      if (digits3 == false) {
        setMillimeterStepRange(0.01, 1);
        if(millimeterStep<millimeterStepMin){
          millimeterStep=millimeterStepMin;
        }
      } else {
        setMillimeterStepRange(0.001, 1);
      }
      
    }
    void setInvertDirection(bool value) {
      handrad->detach();
      if (!value) {
        handrad->attachHalfQuad(pinA, pinB);
      } else {
        handrad->attachHalfQuad(pinB, pinA);
      }
    }

    void setID(int id) {
      idValue = id;
    }
    int getID() {
      return idValue;
    }
    void saveState() {
      millimeterStepState = millimeterStep;
      millimeterStepMinState = millimeterStepMin;
      millimeterStepMaxState = millimeterStepMax;
      millimeterMinState = millimeterMin;
      millimeterMaxState = millimeterMax;
    }
    void recoverState() {
      millimeterStep = millimeterStepState;
      millimeterStepMin = millimeterStepMinState;
      millimeterStepMax = millimeterStepMaxState;
      millimeterMin = millimeterMinState;
      millimeterMax = millimeterMaxState;
    }
    void setMillimeterValue(float value) {
      millimeterValue = value;      
    }
    void setMillimeterStep(float value) {
      if (value < millimeterStepMin) {
        value = millimeterStepMin;
      }
      if (value > millimeterStepMax) {
        value = millimeterStepMax;
      }
      millimeterStep = value;
    }
    void setMillimeterStepRange(float valueMin, float valueMax) {
      millimeterStepMin = valueMin;
      millimeterStepMax = valueMax;
    }
    void setMillimeterRange(float valueMin, float valueMax) {
      millimeterMin = valueMin;
      millimeterMax = valueMax;
    }
    void setMillimeterRangeMin(float valueMin) {
      millimeterMin = valueMin;
    }
    void setMillimeterRangeMax(float valueMax) {
      millimeterMax = valueMax;
    }
    float getMillimeterRangeMin() {
      return millimeterMin;
    }
    float getMillimeterRangeMax() {
      return millimeterMax;
    }
    float getMillimeterStep() {
      return millimeterStep;
    }
    void stepUp() {

      millimeterStep = millimeterStep * 10;
      if (millimeterStep > millimeterStepMax) {
        millimeterStep = millimeterStepMin;
      }
    }
    void stepDown() {

      millimeterStep = millimeterStep / 10;
      if (millimeterStep < millimeterStepMin) {
        millimeterStep = millimeterStepMax;
      }
    }



    float getMillimeterValue(bool temporaryInvertDirection = false) {
      bool invertDirLocal = invertDir;
      if (temporaryInvertDirection) {
        invertDirLocal = !invertDir;
      }
      if (enabled) {
        if (handrad->getCount() != 0) {
          handradValueChanged = true;
          handradValueChangedTimer = millis();
        }
        if (handradValueChangedTimer + handradChangedMillis < millis()) {
          handradValueChanged = false;
        }
        if (millis() < handradValueChangedTimer) {
          handradValueChangedTimer = 0;
        }
        if (handrad->getCount() % 2 == 0) {
          if (invertDirLocal == false) {
            millimeterValue = millimeterValue - (handrad->getCount() / 2) * millimeterStep ;
          } else {
            millimeterValue = millimeterValue + (handrad->getCount() / 2) * millimeterStep ;
          }
          handrad->clearCount();
          handradWrongValueCount = 0;
        } else {
          handradWrongValueCount++;
        }
        if (handradWrongValueCount > 500) {
          handradWrongValueCount = 0;
          handrad->clearCount();
        }
        millimeterValue = round(millimeterValue * 1000) / 1000;
        if (millimeterValue > millimeterMax) {
          millimeterValue = millimeterMax;
        }
        if (millimeterValue < millimeterMin) {
          millimeterValue = millimeterMin;
        }
      }      
      return millimeterValue;
    }
    void setEnabled(bool value) {
      handrad->clearCount();
      enabled = value;
    }    
    bool isMoving() {
      return handradValueChanged;
    }

};
