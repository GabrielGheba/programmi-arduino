#include <ArduinoBLE.h>
#include "Arduino_LED_Matrix.h"

BLEService customService("19b10000-e8f2-537e-4f6c-d104768a1214"); 
BLEByteCharacteristic commandChar("19b10001-e8f2-537e-4f6c-d104768a1214", BLERead | BLEWrite);

ArduinoLEDMatrix matrix;

const int BUZZER_PIN = A0;
const int IGNITER_PIN = 8;  // pin che attiva il TIP120

byte rocket[8][12] = {
  {0,0,0,0,0,1,1,0,0,0,0,0},
  {0,0,0,0,1,1,1,1,0,0,0,0},
  {0,0,0,0,1,1,1,1,0,0,0,0},
  {0,0,0,1,1,1,1,1,1,0,0,0},
  {0,0,0,1,0,1,1,0,1,0,0,0},
  {0,0,0,0,0,1,1,0,0,0,0,0},
  {0,0,0,0,1,0,0,1,0,0,0,0},
  {0,0,0,0,0,1,1,0,0,0,0,0}
};

void setup() {
  Serial.begin(9600);
  pinMode(LED_BUILTIN, OUTPUT); 
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(IGNITER_PIN, OUTPUT);       // pin 8 come output
  digitalWrite(IGNITER_PIN, LOW);     // spento di default, sicurezza

  matrix.begin();

  if (!BLE.begin()) {
    Serial.println("Inizializzazione modulo BLE fallita!");
    while (1);
  }

  BLE.setLocalName("ArduinoR4");
  BLE.setAdvertisedService(customService);
  customService.addCharacteristic(commandChar);
  BLE.addService(customService);
  
  commandChar.writeValue(0);
  BLE.advertise();
}

void drawCountdown(byte num) {
  byte frame[8][12] = {0}; 
  for(int i = 0; i < num; i++) {
    frame[3][i + 1] = 1;
    frame[4][i + 1] = 1;
  }
  matrix.renderBitmap(frame, 8, 12);
  tone(BUZZER_PIN, 1000, 200);
}

void animateRocket() {
  for(int offset = 0; offset < 8; offset++) {
    byte temp[8][12] = {0};
    for(int r = 0; r < 8 - offset; r++) {
      for(int c = 0; c < 12; c++) {
        temp[r][c] = rocket[r + offset][c];
      }
    }
    matrix.renderBitmap(temp, 8, 12);
    tone(BUZZER_PIN, 1200 + (offset * 300), 150);
    delay(150);
  }
  
  byte empty[8][12] = {0};
  matrix.renderBitmap(empty, 8, 12);
  tone(BUZZER_PIN, 4000, 1000); 
}


void loop() {
  BLEDevice central = BLE.central();

  if (central) {
    while (central.connected()) {
      if (commandChar.written()) {
        byte val = commandChar.value();
        
        if (val >= 1 && val <= 10) {
          drawCountdown(val);
        } 
        else if (val == 100) {
          digitalWrite(LED_BUILTIN, HIGH);
          animateRocket();

          // accende il pin 8 per 1 secondo poi lo spegne
          digitalWrite(IGNITER_PIN, HIGH);
          delay(1000);
          digitalWrite(IGNITER_PIN, LOW);
        } 
        else if (val == 0) {
          digitalWrite(LED_BUILTIN, LOW);
          digitalWrite(IGNITER_PIN, LOW);  // abort: spegne subito
          byte empty[8][12] = {0};
          matrix.renderBitmap(empty, 8, 12);
          tone(BUZZER_PIN, 300, 800);
        }
      }
    }
    
    // disconnessione: spegne tutto incluso pin 8
    digitalWrite(LED_BUILTIN, LOW);
    digitalWrite(IGNITER_PIN, LOW);
    byte empty[8][12] = {0};
    matrix.renderBitmap(empty, 8, 12);
    noTone(BUZZER_PIN); 
  }
}