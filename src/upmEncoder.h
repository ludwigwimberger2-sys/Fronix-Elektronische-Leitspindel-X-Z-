class UpmEncoder {
  private:
    ESP32Encoder *upmEncoder;
    int pinA;
    int pinB;
    bool invertDir;
    int64_t upmEncoderMod;
    float degPos;
    float degDiff;
    long encoderResolution;
    int64_t degCorrector;
    int64_t millisOld;
    int64_t getCountOld;
    int64_t getCountLastValue;
    long upmMeasureMillis;
    long upm;


  public:
    void begin(ESP32Encoder *encoder, int setPinA, int setPinB, bool invertDirection) {
      pinA = setPinA;
      pinB = setPinB;
      upmEncoder = encoder;
      invertDir = invertDirection;
      setInvertDirection(invertDir);
      upmEncoder->clearCount();
      setResolution(600);
      upmMeasureMillis = 500;
      degDiff = 0;
    }

    // ***************************************************************************************** Auflösung des Encoders setzen
    void setResolution(long value) {
      encoderResolution = value * 4;
    }

    // ***************************************************************************************** Drehrichtung invertieren
    void setInvertDirection(bool value) {
      upmEncoder->detach();
      invertDir = value;
      if (!invertDir) {
        upmEncoder->attachFullQuad(pinA, pinB);
      } else {
        upmEncoder->attachFullQuad(pinB, pinA);
      }

    }

    // ***************************************************************************************** Gibt aus, ob die Drehrichtung invertiert ist
    bool getInvertDirection() {
      return invertDir;
    }

    // ***************************************************************************************** Gibt den reinen Zählwert aus
    int64_t getCount() {
      return upmEncoder->getCount();
      //return micros()/100; // Simulator für Testzwecke
    }

    // ***************************************************************************************** Gibt die Differenz an steps seit dem letzten aufrufen dieser Funktion aus
    int64_t getCountSteps() {
      int64_t steps;
      int64_t actualCount;
      actualCount = getCount();
      steps = actualCount - getCountLastValue;
      getCountLastValue = actualCount;
      return steps;
    }

    // ***************************************************************************************** gibt die Position innerhalb einer Umdrehung in Steps aus
    long getCountMod() {
      upmEncoderMod = getCount()  % (encoderResolution);
      return upmEncoderMod;
    }

    // ***************************************************************************************** gibt die Position innerhalb einer Umdrehung in Grad aus
    float getDeg(bool realValue = false) {
      if (realValue == false) {
        degPos = (float(getCountMod()) * 360 / encoderResolution) - degDiff;
      } else {
        degPos = float(getCountMod()) * 360 / encoderResolution;
      }
      if (degPos < 0) {
        degPos = degPos + 360;
      }
      return degPos;
    }

    // ***************************************************************************************** Nullt die Gradanzeige
    void zeroDeg() {
      degDiff = getDeg(true);
    }

    // ***************************************************************************************** gibt die Drehzahl aus
    int getUpm() {
      if (millis() > millisOld + upmMeasureMillis) {
        upm = (60000 * (getCount() - getCountOld) / (millis() - millisOld)) / encoderResolution;
        millisOld = millis();
        getCountOld = getCount();
      }
      return upm;
    }


};
