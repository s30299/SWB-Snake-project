#pragma once
#include <Arduino.h>
 
enum Dir { NONE, UP, DOWN, LEFT, RIGHT };
 
void joystickInit();
Dir joystickUpdate();