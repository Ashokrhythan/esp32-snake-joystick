/*
  OLED hello - 0.96" 7-pin SPI SSD1306, wired the same as the Snake game
  Wiring: GND->GND, VCC->3V3, D0->P18, D1->P23, RES->P17, DC->P16, CS->P5
  Shows "hello" in large text, so you can check the screen before uploading the game.
*/
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define OLED_SCK  18
#define OLED_MOSI 23
#define OLED_RES  17
#define OLED_DC   16
#define OLED_CS   5

Adafruit_SSD1306 oled(128, 64, &SPI, OLED_DC, OLED_RES, OLED_CS);

void setup() {
  Serial.begin(115200);
  delay(300);
  SPI.begin(OLED_SCK, -1, OLED_MOSI, OLED_CS);
  bool ok = oled.begin(SSD1306_SWITCHCAPVCC);
  Serial.println(ok ? "OLED init done - showing hello" : "OLED init failed (out of memory)");

  oled.clearDisplay();
  oled.setTextColor(SSD1306_WHITE);
  oled.setTextSize(3);
  oled.setCursor(19, 21);
  oled.print("hello");
  oled.display();
}

void loop() {
  Serial.println("hello on screen");
  delay(2000);
}
