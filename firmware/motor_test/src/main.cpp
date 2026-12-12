#include <Arduino.h>

const int MOTOR_PIN = 17;
const int MOTOR_DUTY = 70 * 255 / 100;

void setup()
{
  ledcAttach(MOTOR_PIN, 20000, 8);
  ledcWrite(MOTOR_PIN, MOTOR_DUTY);
}

void loop()
{
}
