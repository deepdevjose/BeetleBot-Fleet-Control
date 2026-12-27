#include <Adafruit_NeoPixel.h>

#define RGB_PIN 48
Adafruit_NeoPixel led(1, RGB_PIN, NEO_GRB + NEO_KHZ800);

void setup() {
  led.begin();
  led.setBrightness(80);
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