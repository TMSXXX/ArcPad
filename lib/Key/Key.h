#ifndef KEY_H
#define KEY_H

#include <Arduino.h>
#include <USBMIDI.h>


#define DEBUG_MODE false
extern USBMIDI MIDI;

class Key
{
private:
    int pin;
    int note;
    int channel;
    int threshold;

    int strain = 2000;
    int filterAlpha = 0.5;

    bool isPlaying;
    int basePressure = 0;
    unsigned long pressStartTime;
    bool pressureLock = false;

    // bend values
    int prevTouchValue = 0;
    unsigned long prevTime = 0;
    int16_t currentBend = 0;
    int16_t targetBend = 0;
    bool isCorrecting = false;
    float correctionSpeed = 0.1; // 10% per update

    // delta rate
    float rateThreshold = 500.0;      // delta thres
    int16_t minBendThreshold = -4000; // min bend thres

    unsigned long lastDebounceTime = 0;
    const int debounceDelay = 30; // ms

public:
    Key(int pin, int note, int channel, int threshold)
    {
        this->pin = pin;
        this->note = note;
        this->channel = channel;
        this->threshold = threshold;
        this->isPlaying = false;
        this->prevTouchValue = 0;
        this->prevTime = 0;
        this->currentBend = 0;
        this->targetBend = 0;
        this->isCorrecting = false;
    }

    void update(int bowValue)
    {
        int newtouchValue = touchRead(pin);
        int touchValue = filterAlpha * prevTouchValue + (1 - filterAlpha) * newtouchValue; // IIR filter
        prevTouchValue = touchValue;

        if (millis() - lastDebounceTime > debounceDelay)
        {
            if (touchValue > threshold && !isPlaying)
            {
                int velocity = (bowValue == 0) ? 1 : bowValue;
                MIDI.noteOn(note, velocity, channel);
                isPlaying = true;
                pressStartTime = millis();
                pressureLock = false;
                if(DEBUG_MODE) Serial.println("Note On: " + String(note));
                lastDebounceTime = millis();
            }
            else if (touchValue <= threshold && isPlaying)
            {
                MIDI.noteOff(note, 0, channel);
                isPlaying = false;
                pressureLock = false;
                MIDI.pitchBend(0., channel);
                if(DEBUG_MODE) Serial.println("Note Off: " + String(note));
                lastDebounceTime = millis();
            }
        }

        if (isPlaying)
        {
            MIDI.controlChange(7, bowValue, channel); // CC7
            if (!pressureLock)
            {
                if (millis() - pressStartTime > 300)
                {
                    basePressure = touchValue;
                    pressureLock = true;
                }
            }
            else
            {
                int delta = touchValue - basePressure;

                // delta rate calculation
                unsigned long currentTime = millis();
                float rateOfChange = 0.0;
                if (prevTime > 0 && currentTime > prevTime)
                {
                    rateOfChange = (float)(touchValue - prevTouchValue) / (currentTime - prevTime);
                }
                prevTouchValue = touchValue;
                prevTime = currentTime;

                if (abs(delta) > 500)
                {
                    int16_t bend;

                    if (delta > 0)
                    {
                        bend = map(delta, 0, 12000, 0, 8191 - strain / 4); // larger bend upwards
                    }
                    else
                    {
                        bend = map(delta, 0, -10000, 0, -4096 + strain); // smaller bend downwards
                    }

                    bend = constrain(bend, -8192, 8191);

                    // edge case handling
                    bool shouldCorrect = false;
                    if (delta < 0)
                    {
                        if (rateOfChange < -rateThreshold || bend < minBendThreshold)
                        {
                            shouldCorrect = true;
                        }
                    }

                    if (shouldCorrect)
                    {
                        targetBend = 0;
                        isCorrecting = true;
                    }
                    else
                    {
                        currentBend = bend;
                        targetBend = bend;
                        isCorrecting = false;
                        MIDI.pitchBend(bend, channel);
                    }
                }

                // correction process
                if (isCorrecting)
                {
                    if (abs(currentBend - targetBend) > 10)
                    {
                        currentBend += (targetBend - currentBend) * correctionSpeed;
                        MIDI.pitchBend(currentBend, channel);
                    }
                    else
                    {
                        isCorrecting = false;
                        currentBend = targetBend;
                    }
                }
            }
        }
    }
};

#endif // KEY_H