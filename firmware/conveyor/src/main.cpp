#include <Arduino.h>
#include <zone.h>

const int SENSOR_PIN = 34;
const int MOTOR_PIN = 17;

Zone zone;
ZoneState fakeNext = ZoneState::HOLDING;

void setup()
{
  Serial.begin(115200);
  pinMode(SENSOR_PIN, INPUT);
  ledcAttach(MOTOR_PIN, 20000, 8);
}

void loop()
{
  bool sensorOn = digitalRead(SENSOR_PIN) == LOW;
  ZoneState fakePrev = ZoneState::EMPTY;

  if (Serial.available())
  {
    char key = Serial.read();
    if (key == 'p')
      fakePrev = ZoneState::SENDING;
    if (key == 'n')
      fakeNext = (fakeNext == ZoneState::HOLDING) ? ZoneState::EMPTY : ZoneState::HOLDING;
  }

  ZoneState before = zone.state();
  zone.update(sensorOn, fakePrev, fakeNext, millis());

  ledcWrite(MOTOR_PIN, zone.motorOn() ? 255 : 0);

  if (zone.state() != before)
  {
    Serial.print("State: ");
    Serial.println((int)zone.state());
  }
}