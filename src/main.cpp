#include <Arduino.h>
#include "USB.h"
#include "USBMIDI.h"
#include <Wire.h>
#include "Adafruit_MPR121.h"
#include "Key.h"
#include "Bow.h"

#define BOWPIN 6

USBMIDI MIDI;
Bow bow(BOWPIN);
Adafruit_MPR121 cap = Adafruit_MPR121();

#define MY_SDA_PIN 11
#define MY_SCL_PIN 10

void setup() {
    USB.begin();
    MIDI.begin();
    
    Serial.begin(115200);
    unsigned long start = millis();
    while (!Serial && millis() - start < 5000) { delay(10); }
    
    // configure I2C for high speed and stable baseline
    Wire.begin(MY_SDA_PIN, MY_SCL_PIN);
    Wire.setClock(400000);

    if (!cap.begin(0x5A)) {
        Serial.println("MPR121 not found");
        while (1);
    }
    Serial.println("MPR121 found!");

    // MPR121 config adjustments
    cap.writeRegister(MPR121_ECR, 0x00); 
    cap.writeRegister(MPR121_CONFIG1, 0x41); 
    cap.writeRegister(MPR121_CONFIG2, 0x60); 
    cap.writeRegister(MPR121_AUTOCONFIG0, 0x00);

    // baseline lock thresholds
    int touchThresh = 4;
    int releaseThresh = 2;
    
    for (uint8_t i=0; i<12; i++) {
        cap.setThresholds(touchThresh, releaseThresh);
    }

    // enable all electrodes
    cap.writeRegister(MPR121_ECR, 0x8F); 

    analogSetAttenuation(ADC_0db);
    Serial.println("System Ready - High Speed & Baseline Locked");
}

Key key[8] = {
    Key(&cap, 0, 60, 2, 8), 
    Key(&cap, 1, 62, 3, 8), 
    Key(&cap, 2, 64, 4, 8), 
    Key(&cap, 3, 65, 5, 8), 
    Key(&cap, 4, 67, 6, 8), 
    Key(&cap, 5, 69, 7, 8), 
    Key(&cap, 6, 71, 8, 8), 
    Key(&cap, 7, 72, 9, 8)  
};

void loop() {
    int bowValue = bow.update();
    for(int i = 0; i < 8; i++) {
        key[i].update(bowValue);
    }
    delay(2); 
}