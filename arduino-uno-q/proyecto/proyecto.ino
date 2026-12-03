#include <Arduino.h>
#include <Arduino_RouterBridge.h>

const int TOUCH_PIN = 4;
const int SOUND_PIN = 6;

const int SOUND_ACTIVE = HIGH;

bool lastTouch = false;
bool lastSound = false;
bool initialized = false;

unsigned long lastSend = 0;

void setup() {
  pinMode(TOUCH_PIN, INPUT);
  pinMode(SOUND_PIN, INPUT);

  Bridge.begin();
}

void loop() {

  // Leer sensor touch
  bool touch = (digitalRead(TOUCH_PIN) == HIGH);

  // Leer sensor de sonido digital
  bool sound = (digitalRead(SOUND_PIN) == SOUND_ACTIVE);

  // Enviar cuando cambia un estado o cada segundo
  if (!initialized ||
      touch != lastTouch ||
      sound != lastSound ||
      millis() - lastSend >= 1000) {

    lastTouch = touch;
    lastSound = sound;
    initialized = true;
    lastSend = millis();

    Bridge.notify("on_sensors", touch, sound);
  }

  delay(1);
}
