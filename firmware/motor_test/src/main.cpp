#include <Arduino.h>

const int MOTOR_PIN = 17;

void setup()
{
  Serial.begin(115200);
  ledcAttach(MOTOR_PIN, 20000, 8);
}

void loop()
{
  int steps[] = {100, 70, 50, 30, 20};

  for (int percent : steps)
  {
    int duty = percent * 255 / 100;

    Serial.print("Duty: ");
    Serial.print(percent);
    Serial.println("%");

    ledcWrite(MOTOR_PIN, duty);
    delay(15000);
    ledcWrite(MOTOR_PIN, 0);
    delay(2000);
  }
}
