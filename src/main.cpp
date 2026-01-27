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

void setup()
{
    USB.begin();
    MIDI.begin();

    Serial.begin(115200);
    unsigned long start = millis();
    while (!Serial && millis() - start < 5000)
    {
        delay(10);
    }

    // configure I2C for high speed and stable baseline
    Wire.begin(MY_SDA_PIN, MY_SCL_PIN);
    Wire.setClock(400000);

    if (!cap.begin(0x5A))
    {
        Serial.println("MPR121 not found");
        while (1)
            ;
    }
    Serial.println("MPR121 found!");

    // MPR121 config adjustments
    cap.writeRegister(MPR121_ECR, 0x00);
    cap.writeRegister(MPR121_CONFIG1, 0x41);
    cap.writeRegister(MPR121_CONFIG2, 0x60);
    cap.writeRegister(MPR121_AUTOCONFIG0, 0x00);
    cap.writeRegister(MPR121_FDLT, 0x00);
    cap.writeRegister(MPR121_NCLT, 0x00);
    cap.writeRegister(MPR121_MHDR, 0x01); // Max Half Delta Rising
    cap.writeRegister(MPR121_NHDR, 0x01); // Noise Half Delta Rising
    cap.writeRegister(MPR121_NCLR, 0x00); // Noise Count Limit Rising
    cap.writeRegister(MPR121_FDLR, 0x00); // Filter Delay Limit Rising

    // Falling (下降沿/按下过程) - 允许快速变化
    cap.writeRegister(MPR121_MHDF, 0x01); // Max Half Delta Falling
    cap.writeRegister(MPR121_NHDF, 0x01); // Noise Half Delta Falling
    cap.writeRegister(MPR121_NCLF, 0x01); // Noise Count Limit Falling
    cap.writeRegister(MPR121_FDLF, 0x01); // Filter Delay Limit Falling

    // baseline lock thresholds
    int touchThresh = 4;
    int releaseThresh = 2;

    for (uint8_t i = 0; i < 12; i++)
    {
        if (i == 0)
        {
            cap.setThresholds(touchThresh * 1.5, releaseThresh * 1.5);
            continue;
        }
        cap.setThresholds(touchThresh, releaseThresh);
    }

    // enable all electrodes
    cap.writeRegister(MPR121_ECR, 0x8F);

    analogSetAttenuation(ADC_0db);
    Serial.println("System Ready - High Speed & Baseline Locked");
}

Key key[12] = {
    Key(&cap, 0, 60, 2, 4),
    Key(&cap, 2, 61, 3, 8),
    Key(&cap, 4, 62, 4, 8),
    Key(&cap, 6, 63, 5, 8),
    Key(&cap, 8, 64, 6, 8),
    Key(&cap, 10, 65, 7, 8),
    Key(&cap, 1, 66, 2, 8),
    Key(&cap, 3, 67, 3, 8),
    Key(&cap, 5, 68, 4, 8),
    Key(&cap, 7, 69, 5, 8),
    Key(&cap, 9, 70, 6, 8),
    Key(&cap, 11, 71, 7, 8),
};
void loop()
{
    int bowValue = bow.update();
    for (int i = 0; i < 12; i++)
    {
        key[i].update(bowValue);
    }
    delay(2);
}