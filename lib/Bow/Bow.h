#ifndef BOW_H
#define BOW_H

#include <Arduino.h>
#include <USBMIDI.h>

#define DEBUG_MODE false
extern USBMIDI MIDI;

class Bow
{
private:
    int pin; // ADC
    float envelope = 0.;
    
    float attackCoeff = 0.3;
    float releaseCoeff = 0.01;
    float inputGain = 30.0;

    bool isBowing = false;
    float turnOnThreshold = 150.0;
    float turnOffThreshold = 18.0;

    int lastSentVal = -1;
    int channel = 1;
    int noiseThreshold = 5;

public:
    Bow(int pin)
    {
        this->pin = pin;
    }

    int update()
    {
        int raw = analogRead(pin);
        
        // Noise Gate
        int cleanRaw = raw;
        if (cleanRaw < noiseThreshold) cleanRaw = 0;
        else cleanRaw -= noiseThreshold;

        // Amp
        float input = cleanRaw * inputGain;

        // Gate
        if (!isBowing) {
            if (input > turnOnThreshold) {
                isBowing = true;
                if(envelope < input) envelope = input; 
            } else {
                input = 0;
            }
        } else {
            if (input < turnOffThreshold && envelope < turnOffThreshold) {
                isBowing = false;
                input = 0;
            }
        }

        if (input > envelope)
        {
            envelope = envelope + (input - envelope) * attackCoeff;
        }
        else
        {
            envelope = envelope + (input - envelope) * releaseCoeff;
        }

        // clamp
        if(envelope > 4000) envelope = 4000;

        int currentVal = map(envelope, 0, 4000, 0, 127);
        
        if (abs(currentVal - lastSentVal) > 1)
        {
            MIDI.controlChange(1, currentVal, channel);
            lastSentVal = currentVal;
        }

        if (DEBUG_MODE) {
            Serial.print("Raw:");
            Serial.print(raw);
            Serial.print(" Env:");
            Serial.print(envelope);
            Serial.print(" State:");
            Serial.print(isBowing ? 1000 : 0); 
            Serial.print(" MIDI:");
            Serial.println(currentVal * 10);
        }
        return currentVal;
    }
};

#endif // BOW_H