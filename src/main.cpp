#include "wiring_digital.h"
#include <Arduino.h>
#include <Wire.h>
#include <VL53L0X.h>
#include <Adafruit_SSD1306.h>
#include <cstdio>

#define BAUD_RATE 115200

#define SCREEN_W 128
#define SCREEN_H 64
#define OLED_ADDR 0x3C

#define READ_BUTTON_PIN 2
#define DISPLAY_SELECT_PIN 5
#define TOF_SELECT_PIN 7

// the actual tof sensor sits back in the case a little this offset is used to
// fix the output value based on that
#define SENSOR_OFFSET 0

// Define the display thresholds for when the units swap between mm, cm and m
// These thresholds are all defined in mm
#define MM_THRESHOLD 99
#define CM_THRESHOLD 999


VL53L0X sensor;
Adafruit_SSD1306 display(SCREEN_W, SCREEN_H, &Wire, -1);
uint16_t lastDistanceMm;


// forward declarations
void updateDistanceReading();
void renderDisplay();


void setup()
{
    // setup io
    pinMode(DISPLAY_SELECT_PIN, OUTPUT);
    pinMode(TOF_SELECT_PIN, OUTPUT);
    digitalWrite(DISPLAY_SELECT_PIN, HIGH);
    digitalWrite(TOF_SELECT_PIN, HIGH);
    pinMode(READ_BUTTON_PIN, INPUT_PULLUP);

    // init the tof sensor
    digitalWrite(TOF_SELECT_PIN, LOW);
    if (!sensor.init()) {
        Serial.println("failed to init VL53L0X sensor");
        while (true);
    }
    digitalWrite(TOF_SELECT_PIN, HIGH);

    // init the display
    digitalWrite(DISPLAY_SELECT_PIN, LOW);
    if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) {
        Serial.println("failed to init SSD1306 display");
        while (true);
    }

    display.display();
    delay(100);
    display.clearDisplay();
    digitalWrite(DISPLAY_SELECT_PIN, HIGH);

    // start serial connection
    Serial.begin(BAUD_RATE);
    while (!Serial);
    Serial.println("Serial initialised");
}


void loop()
{
    if (digitalRead(READ_BUTTON_PIN) == HIGH) {
        updateDistanceReading();
    }

    renderDisplay();

    delay(100);
}


void renderDisplay()
{
    digitalWrite(DISPLAY_SELECT_PIN, LOW);

    display.setTextSize(2);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(0, 0);

    char* displayText;
    if (lastDistanceMm <= MM_THRESHOLD) {
        sprintf(displayText, "%d mm", lastDistanceMm);
    } else if (lastDistanceMm <= CM_THRESHOLD) {
        sprintf(displayText, "%.1f cm", (float)lastDistanceMm / 10.0f);
    } else {
        sprintf(displayText, "%.3f m", (float)lastDistanceMm / 1000.0f);
    }

    display.print(displayText);
    digitalWrite(DISPLAY_SELECT_PIN, HIGH);
}


void updateDistanceReading()
{
    digitalWrite(TOF_SELECT_PIN, LOW);

    lastDistanceMm = sensor.readRangeSingleMillimeters();
    if (lastDistanceMm) {
        lastDistanceMm -= SENSOR_OFFSET;
    }

    if (sensor.timeoutOccurred()) {
        Serial.println("TIMEOUT");
    }

    digitalWrite(TOF_SELECT_PIN, HIGH);
}
