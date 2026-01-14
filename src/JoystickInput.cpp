JoystickInput.cpp
 
#include "JoystickInput.h"
 
#define JOY_X_PIN 17
#define JOY_Y_PIN 18
#define JOY_SW_PIN 4
 
static const int NUM_CALIB_SAMPLES = 40;
static const int THRESHOLD = 300;
 
static int centerX = 2048;
static int centerY = 2048;
static Dir lastDir = NONE;
 
static void calibrateCenter() {
    long sumX = 0;
    long sumY = 0;
 
    for (int i = 0; i < NUM_CALIB_SAMPLES; ++i) {
        sumX += analogRead(JOY_X_PIN);
        sumY += analogRead(JOY_Y_PIN);
        delay(10);
    }
 
    centerX = sumX / NUM_CALIB_SAMPLES;
    centerY = sumY / NUM_CALIB_SAMPLES;
}
 
void joystickInit() {
    pinMode(JOY_SW_PIN, INPUT_PULLUP);
    analogReadResolution(12);
 
    Serial.println("Calibrating joystick center...");
    calibrateCenter();
 
    Serial.print("CenterX=");
    Serial.print(centerX);
    Serial.print(" CenterY=");
    Serial.println(centerY);
}
 
Dir joystickUpdate() {
    int joyX = analogRead(JOY_X_PIN);
    int joyY = analogRead(JOY_Y_PIN);
 
    int dx = joyX - centerX;
    int dy = joyY - centerY;
 
    Dir dir = NONE;
 
    if (abs(dx) > abs(dy)) {
        if (dx > THRESHOLD) dir = RIGHT;
        else if (dx < -THRESHOLD) dir = LEFT;
    } else {
        if (dy > THRESHOLD) dir = DOWN;
        else if (dy < -THRESHOLD) dir = UP;
    }
 
    if (dir != lastDir) {
        lastDir = dir;
        return dir;
    }
 
    return NONE;
}