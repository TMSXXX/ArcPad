#ifndef BOW_H
#define BOW_H

#include <Arduino.h>
#include <USBMIDI.h>
#include <cmath>

#define DEBUG_MODE false
#define MAX_ENVELOPE 300.0
extern USBMIDI MIDI;

class Bow
{
private:
    int pin; // ADC
    float envelope = 0.;

    float attackCoeff = 0.05;
    float releaseCoeff = 0.01;
    float sustainCoeff = 0.001;
    float inputGain = 280.0;

    bool isBowing = false;
    float turnOnThreshold = 80.0;
    float turnOffThreshold = 50.0;

    int lastSentVal = -1;
    int channel = 1;
    int noiseThreshold = 50;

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
        if (cleanRaw < noiseThreshold)
            cleanRaw = 0;
        else
            cleanRaw -= noiseThreshold;

        // Amp
        float input = sqrt((float)cleanRaw * (float)inputGain);
        if (raw > 0) {
                Serial.print("Raw:"); Serial.print(raw);
                Serial.print(" | Clean:"); Serial.print(cleanRaw);
                Serial.print(" | SqrtInput:"); Serial.print(input);
                Serial.print(" | Threshold:"); Serial.println(turnOnThreshold);
            }
        // Gate
        if (!isBowing)
        {
            if (input > turnOnThreshold)
            {
                isBowing = true;
                if (envelope < input)
                    envelope = input;
            }
            else
            {
                input = 0;
            }
        }
        else
        {
            if (input < turnOffThreshold)
            {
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
            if (isBowing)
                envelope = envelope + (input - envelope) * sustainCoeff;
            else
                envelope = envelope + (input - envelope) * releaseCoeff;
        }

        // clamp
        if (envelope > MAX_ENVELOPE)
            envelope = MAX_ENVELOPE;

        int currentVal = map(envelope, 0, MAX_ENVELOPE, 0, 127);

        if (abs(currentVal - lastSentVal) > 1)
        {
            MIDI.controlChange(1, currentVal, channel);
            lastSentVal = currentVal;
        }

        if (DEBUG_MODE)
        {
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