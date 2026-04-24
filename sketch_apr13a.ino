#include <Wire.h> //i2c
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET    -1      // нет аппаратного reset pin
#define SCREEN_ADDRESS 0x3C   // стандартный адрес для 128x64 (иногда 0x3D)

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);
// 'skull', 24x24px
const unsigned char epd_bitmap_skull [] PROGMEM = {
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x7c, 0x00, 0x00, 0xfe, 0x00, 0x01, 0xff, 0x00, 0x01, 
	0xff, 0x00, 0x00, 0xfe, 0x00, 0x00, 0x92, 0x00, 0x01, 0x11, 0x00, 0x01, 0x39, 0x00, 0x00, 0xee, 
	0x00, 0x00, 0x38, 0x00, 0x00, 0x82, 0x00, 0x00, 0xc6, 0x00, 0x00, 0x7c, 0x00, 0x00, 0x38, 0x00, 
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
};

// Array of all bitmaps for convenience. (Total bytes used to store images in PROGMEM = 96)
const int epd_bitmap_allArray_LEN = 1;
const unsigned char* epd_bitmap_allArray[1] = {
	epd_bitmap_skull
};





void setup() {
  Wire.begin(115200);

  Wire.begin(21,22);

  if (!display.begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS)) {
          Serial.println(F("SSD1306 allocation failed"));
          for (;;); // зависаем, если дисплей не найден
  }
  display.clearDisplay();
  display.setTextSize(2);
  display.setCursor(10,25);
  display.println(F("Hello,"));
  display.setCursor(10, 45);
  display.println(F("Player!"));
  display.display();                   // отправить буфер на экран

  delay(1000);

  display.clearDisplay();
  display.setTextSize(2);
  display.setCursor(31, 43);
  display.drawBitmap(31,24, epd_bitmap_skull, 16,16, WHITE);
  display.display();
}

void loop() {

}
