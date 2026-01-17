#include <Arduino.h>
#include "USB.h"
#include "USBMIDI.h"
#include "Key.h"
#include "Bow.h"


#define BOWPIN 12

USBMIDI MIDI;
Bow bow(BOWPIN);


void setup() {
    USB.begin();
    MIDI.begin();
    
    Serial.begin(115200);

    unsigned long start = millis();
    while (!Serial && millis() - start < 5000) {
        delay(10);
    }
    pinMode(1, INPUT_PULLDOWN);
    analogSetAttenuation(ADC_0db);
    Serial.println("System Ready - MIDI & CDC Active");
}

bool isPlaying = false;
Key key[8] = {
    Key(4, 60, 2, 35000),  // C4
    Key(5, 62, 3, 35000),  // D4
    Key(6, 64, 4, 35000), // E4
    Key(7, 65, 5, 35000), // F4
    Key(8, 67, 6, 35000), // G4
    Key(9, 69, 7, 39000), // A4
    Key(10, 71, 8, 38000), // B4
    Key(11, 72, 9, 38000)  // C5
};
void loop() {
    int bowValue = bow.update();
    for(int i = 0; i < 8; i++) {
        key[i].update(bowValue);
    }

    //Serial.println("Pin1, ADC_1:" + String(analogRead(BOWPIN)));

    delay(20);
}