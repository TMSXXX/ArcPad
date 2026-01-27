#ifndef KEY_H
#define KEY_H

#include <Arduino.h>
#include <USBMIDI.h>
#include <Wire.h>
#include "Adafruit_MPR121.h"

#define DEBUG_MODE false
extern USBMIDI MIDI;

class Key
{
private:
    Adafruit_MPR121* capSensor;
    int electrodeID;
    
    int note;
    int channel;
    int threshold;

    int strain = 2000;

    float filterAlpha = 0.85; 

    bool isPlaying;
    int basePressure = 0;
    unsigned long pressStartTime;
    bool pressureLock = false;

    // bend values
    float prevTouchValue = 0;
    unsigned long prevTime = 0;
    int16_t currentBend = 0;
    int16_t targetBend = 0;
    
    int16_t lastSentBend = 0; 

    bool isCorrecting = false;
    float correctionSpeed = 0.15;

    // delta rate
    float rateThreshold = 50.0;       
    int16_t minBendThreshold = -4000; 

    unsigned long lastDebounceTime = 0;
    const int debounceDelay = 30;

public:
    Key(Adafruit_MPR121* sensor, int electrode, int note, int channel, int threshold)
    {
        this->capSensor = sensor;
        this->electrodeID = electrode;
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
        int raw = capSensor->filteredData(electrodeID);
        int base = capSensor->baselineData(electrodeID);
        int newtouchValue = base - raw; 
        
        if (newtouchValue < 0) newtouchValue = 0;

        // IIR
        float touchValue = (filterAlpha * prevTouchValue) + ((1.0 - filterAlpha) * (float)newtouchValue);
        prevTouchValue = touchValue;

        int iTouchValue = (int)touchValue;

        if (millis() - lastDebounceTime > debounceDelay)
        {
            if (iTouchValue > threshold && !isPlaying)
            {
                int velocity = (bowValue == 0) ? 1 : bowValue;
                MIDI.noteOn(note, velocity, channel);
                isPlaying = true;
                pressStartTime = millis();
                pressureLock = false;
                if(DEBUG_MODE) Serial.println("Note On: " + String(note));
                lastDebounceTime = millis();
            }
            else if (iTouchValue <= threshold && isPlaying)
            {
                MIDI.noteOff(note, 0, channel);
                isPlaying = false;
                pressureLock = false;
                MIDI.pitchBend(0., channel);
                lastSentBend = 0;
                if(DEBUG_MODE) Serial.println("Note Off: " + String(note));
                lastDebounceTime = millis();
            }
        }

        if (isPlaying)
        {
            MIDI.controlChange(1, bowValue, channel);
            if (!pressureLock)
            {
                if (millis() - pressStartTime > 300)
                {
                    basePressure = iTouchValue;
                    pressureLock = true;
                }
            }
            else
            {
                int delta = iTouchValue - basePressure;

                // delta calculate & dead zone
                if (abs(delta) > 0.5) 
                {
                    int16_t bend;

                    int maxPress = 10; 
                    int maxRelease = -8;

                    if (delta > 0)
                    {
                        // quadratic curve for press
                        float normalized = (float)delta / maxPress;
                        bend = (int16_t)(pow(normalized, 2) * 8191);
                    }
                    else
                    {
                        // quadratic curve for release
                        float normalized = (float)abs(delta) / abs(maxRelease);
                        bend = (int16_t)(-pow(normalized, 2) * (6064 - strain));
                    }

                    bend = constrain(bend, -8192, 8191);

                    unsigned long currentTime = millis();
                    float rateOfChange = 0.0;
                    if (prevTime > 0 && currentTime > prevTime)
                    {
                        rateOfChange = (touchValue - prevTouchValue) / (currentTime - prevTime);
                    }
                    prevTime = currentTime;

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
                        targetBend = bend;
                        isCorrecting = false;
                        
                        // bend send with dead zone
                        if (abs(targetBend - lastSentBend) > 100 || targetBend == 0) {
                            MIDI.pitchBend(targetBend, channel);
                            lastSentBend = targetBend;
                        }
                    }
                }
                
                if (isCorrecting)
                {
                    if (abs(lastSentBend - targetBend) > 10)
                    {
                        // linear interpolation for smooth correction
                        int16_t nextVal = lastSentBend + (targetBend - lastSentBend) * correctionSpeed;
                        MIDI.pitchBend(nextVal, channel);
                        lastSentBend = nextVal;
                    }
                    else
                    {
                        isCorrecting = false;
                        MIDI.pitchBend(targetBend, channel);
                        lastSentBend = targetBend;
                    }
                }
            }
        }
    }
};

#endif // KEY_H