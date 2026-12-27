#include <Arduino.h>
#line 1 "/home/deepdevjose/Downloads/BeetleBot_IoT_Fleet/tools/neo_test/neo_test.ino"
#include <Adafruit_NeoPixel.h>

#define RGB_PIN 48
#define NUM_LEDS 1

Adafruit_NeoPixel led(NUM_LEDS, RGB_PIN, NEO_GRB + NEO_KHZ800);

#line 8 "/home/deepdevjose/Downloads/BeetleBot_IoT_Fleet/tools/neo_test/neo_test.ino"
void setup();
#line 15 "/home/deepdevjose/Downloads/BeetleBot_IoT_Fleet/tools/neo_test/neo_test.ino"
void loop();
#line 8 "/home/deepdevjose/Downloads/BeetleBot_IoT_Fleet/tools/neo_test/neo_test.ino"
void setup() {
  led.begin();
  led.setBrightness(80);
  led.clear();
  led.show();
}

void loop() {
  led.setPixelColor(0, led.Color(255, 0, 0));
  led.show();
  delay(1000);

  led.setPixelColor(0, led.Color(0, 255, 0));
  led.show();
  delay(1000);

  led.setPixelColor(0, led.Color(0, 0, 255));
  led.show();
  delay(1000);
}

