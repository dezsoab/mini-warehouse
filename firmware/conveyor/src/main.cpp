#include <Arduino.h>
#include <zone.h>

const int SENSOR_PIN = 34;
const int MOTOR_PIN = 17;
const int MOTOR_DUTY = 70 * 255 / 100; // below 60 % the belt stalls; 100 % is too loud

Zone zone;
ZoneState fakeNext = ZoneState::HOLDING;

void setup()
{
  Serial.begin(115200);
  pinMode(SENSOR_PIN, INPUT);
  ledcAttach(MOTOR_PIN, 20000, 8);
  zone.begin(digitalRead(SENSOR_PIN) == LOW, millis());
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

  ledcWrite(MOTOR_PIN, zone.motorOn() ? MOTOR_DUTY : 0);

  if (zone.state() != before)
  {
    Serial.print("State: ");
    Serial.println((int)zone.state());
  }
}