#include <Arduino.h>
class Button {
  private:
    Adafruit_MCP23X17 *buttonMcp;
    bool buttonPins[14];
    int  buttonInterruptPinA;
    int  buttonInterruptPinB;
    int  buttonLongPressAfterMillis;
    int64_t buttonDownAtMillis[14];
    bool buttonShortPress[14];
    bool buttonLongPress[14];
    bool filterPins[14];
    unsigned long stateMillis[14];
    bool isConnected;
    bool setupRouterlift;
    bool portAstate=HIGH;  
    bool portAisLow=false;
    unsigned long portAlowTimestamp=0;
  public:

    void begin(Adafruit_MCP23X17 *mcp, int interruptPinA, int interruptPinB, int longPressAfterMillis) {
      buttonMcp = mcp;
      buttonMcp->setupInterrupts(true, false, LOW);

      for (int i = 0; i < 14; i++) {
        buttonMcp->setupInterruptPin(i, LOW);
        buttonMcp->pinMode(i, INPUT_PULLUP);
      }

      // ************** Motoren enabled dauerhaft
      buttonMcp->pinMode(14, OUTPUT);
      buttonMcp->pinMode(15, OUTPUT);
      buttonMcp->digitalWrite(14, false); // enabled StepperZ =false
      buttonMcp->digitalWrite(15, false); // enabled StepperX =false
      
      buttonInterruptPinA = interruptPinA;
      buttonInterruptPinB = interruptPinB;
      buttonLongPressAfterMillis = longPressAfterMillis;
      for (int i = 0; i < 14; i++) {
        buttonDownAtMillis[i] = millis();
      }
      isConnected = true;
      pinMode(buttonInterruptPinA,INPUT);
      pinMode(buttonInterruptPinB,INPUT);


    }
    void read() {
      portAstate=digitalRead(buttonInterruptPinA); // Port B wird nicht abgefragt, das A & B durch "setupInterrupts(true" zusammen geschaltet sind
      
      if(portAstate==true){// wird auf millis() gehalten, solange keine Taste gedrückt wurde
        portAlowTimestamp=millis();      
      }
            
      int portA = buttonMcp->readGPIO(0);
      buttonPins[0] = portA & 0b00000001;
      buttonPins[1] = portA & 0b00000010;
      buttonPins[2] = portA & 0b00000100;
      buttonPins[3] = portA & 0b00001000;
      buttonPins[4] = portA & 0b00010000;
      buttonPins[5] = portA & 0b00100000;
      buttonPins[6] = portA & 0b01000000;
      buttonPins[7] = portA & 0b10000000;
       
      int portB = buttonMcp->readGPIO(1);
      buttonPins[8]  = portB & 0b00000001;
      buttonPins[9]  = portB & 0b00000010;
      buttonPins[10] = portB & 0b00000100;
      buttonPins[11] = portB & 0b00001000;
      buttonPins[12] = portB & 0b00010000;
      buttonPins[13] = portB & 0b00100000;

      if(millis()-portAlowTimestamp < 50){ // wenn Tastzeit kleiner X, Eingabe löschen
        for (int i = 0; i < 14; i++) {          
            buttonPins[i] = true;          
        }
      }
      
      if (isConnected == false) { // Alles deaktivieren bis auf button 2 (Setup)
        for (int i = 0; i < 14; i++) {
          if (i != 2) {
            buttonPins[i] = true;
          }
        }
      }
      
      // ****************************************************************************************************************************************
      //                      SETUP BUTTONS DEAKTIVIEREN
      // ****************************************************************************************************************************************
 
      for (int i = 0; i < 14; i++) {
        if (filterPins[i] != buttonPins[i] && stateMillis[i] + 100 < millis()) { // Pinstatus bleibt für 100ms bestehen
          filterPins[i] = buttonPins[i];
          stateMillis[i] = millis();
        }
        if (millis() < stateMillis[i]) { // millis Overflow
          stateMillis[i] = millis();
        }

      }
      for (int i = 0; i < 14; i++) {
        if (filterPins[i] == true) {
          if (millis() > buttonDownAtMillis[i] + 100 && millis() < buttonDownAtMillis[i] + buttonLongPressAfterMillis) {
            buttonShortPress[i] = true;
          }
          buttonDownAtMillis[i] = millis();
        } else {
          if (millis() >= buttonDownAtMillis[i] + buttonLongPressAfterMillis) {
            buttonLongPress[i] = true;
          }
        }
      }
    }

    bool getStateShortPress(int buttonNumber) { // Nach dem Loslassen eines Buttons. Mindestens 50ms maximal longPressAfterMillis (wird 1x getriggert, da Übergang zu longPress)
      return buttonShortPress[buttonNumber];
    }
    bool getStateLongPress(int buttonNumber) { // löst dauerhaft aus nach longPressAfterMillis
      return buttonLongPress[buttonNumber];
    }
    bool getStatePressed(int buttonNumber) { // Löst den Status gedrückt/nicht gedrückt unabhängig sofort und dauerhaft aus.
      return !buttonPins[buttonNumber];
    }
    void resetState(int buttonNumber) { // Löscht den Status eines Buttons
      buttonShortPress[buttonNumber] = false;
      buttonLongPress[buttonNumber] = false;
    }
    void resetState() { // Löscht den Status aller Buttons
      for (int i = 0; i < 14; i++) {
        buttonShortPress[i] = false;
        buttonLongPress[i] = false;                        
      }
    }
    void setConnected(bool value){
      isConnected=value;
    }   
};
