#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <esp_random.h>

#define SCREEN_WIDTH 128  // OLED display width, in pixels
#define SCREEN_HEIGHT 64  // OLED display height, in pixels

#define OLED_RESET -1        // Reset pin # (or -1 if sharing Arduino reset pin)
#define SCREEN_ADDRESS 0x3C  ///< See datasheet for Address; 0x3D for 128x64, 0x3C for 128x32
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

#define BITMAP_WIDTH 16
#define BITMAP_HEIGHT 16

#define BOOT_PIN 0

static const unsigned char PROGMEM snow[] = { 0b00000001, 0b00000000, 0b00000011, 0b10000000, 0b00101001, 0b00101000, 0b00010001, 0b00010000, 0b00101001, 0b00101000, 0b00000101, 0b01000000, 0b01000011, 0b10000100, 0b11111111, 0b11111110, 0b01000011, 0b10000100, 0b00000101, 0b01000000, 0b00101001, 0b00101000, 0b00010001, 0b00010000, 0b00101001, 0b00101000, 0b00000011, 0b10000000, 0b00000001, 0b00000000, 0b00000000, 0b00000000 };

static const unsigned char PROGMEM seven[] = { 0b00000000, 0b00000000, 0b00111111, 0b11111110, 0b00111111, 0b11111110, 0b00100000, 0b00000100, 0b00100000, 0b00001100, 0b00000000, 0b00011000, 0b00000000, 0b00110000, 0b00000000, 0b01100000, 0b00000000, 0b11000000, 0b00000001, 0b10000000, 0b00000011, 0b00000000, 0b00000110, 0b00000000, 0b00001100, 0b00000000, 0b00001000, 0b00000000, 0b00001000, 0b00000000, 0b00000000, 0b00000000 };

static const unsigned char PROGMEM skull[] = { 0b00000000, 0b00000000, 0b00000111, 0b11100000, 0b00001111, 0b11110000, 0b00011111, 0b11111000, 0b00111111, 0b11111100, 0b00110011, 0b11001100, 0b00110011, 0b11001100, 0b00111111, 0b11111100, 0b00111111, 0b11111100, 0b00111110, 0b01111100, 0b00011110, 0b01111000, 0b00001111, 0b11110000, 0b00000111, 0b11100000, 0b00000101, 0b01000000, 0b00001010, 0b10100000, 0b00001111, 0b11100000 };

static const unsigned char PROGMEM fruit[] = { 0b00000000, 0b00000000, 0b00000000, 0b00110000, 0b00000000, 0b01100000, 0b00000000, 0b11000000, 0b00000011, 0b01000000, 0b00000100, 0b01000000, 0b00001000, 0b01000000, 0b00111100, 0b01100000, 0b00111100, 0b00100000, 0b00111100, 0b00100000, 0b00111100, 0b11110000, 0b00000000, 0b11110000, 0b00000000, 0b11110000, 0b00000000, 0b11110000, 0b00000000, 0b00000000, 0b00000000, 0b00000000 };
const unsigned char* const symbols[] = { snow, seven, skull, fruit };
const uint8_t SYMBOL_COUNT = 4;
const uint8_t reelX[3] = { 16, 56, 96 };
const uint8_t REEL_Y = 24;

volatile bool gameStart = false;
volatile uint32_t lastIsrMs  = 0;

struct Reel {
    uint8_t  currentSymbol;   // текущий индекс из symbols[]
    uint32_t lastTickMs;      // когда последний раз сменили символ
    uint16_t tickPeriod;      // мс между сменами кадра (растёт = замедляется)
    uint32_t stopAtMs;        // абсолютное время остановки (millis)
    bool     spinning;        // крутится ли сейчас
};

Reel reels[3];

void IRAM_ATTR onBootPress(){
    uint32_t now = millis();
    if(now - lastIsrMs > 50){
        gameStart = true;
        lastIsrMs = now;
    }
}

void setup() {
  Serial.begin(9600);

    pinMode(BOOT_PIN, INPUT_PULLUP);
    attachInterrupt(BOOT_PIN, onBootPress, FALLING);

  // SSD1306_SWITCHCAPVCC = generate display voltage from 3.3V internally
  if (!display.begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS)) {
    Serial.println(F("SSD1306 allocation failed"));
    for (;;)
      ;  // Don't proceed, loop forever
  }

  display.clearDisplay();
  display.drawBitmap(16, 24, skull, BITMAP_WIDTH, BITMAP_HEIGHT, SSD1306_WHITE);
  display.drawBitmap(56, 24, skull, BITMAP_WIDTH, BITMAP_HEIGHT, SSD1306_WHITE);
  display.drawBitmap(96, 24, skull, BITMAP_WIDTH, BITMAP_HEIGHT, SSD1306_WHITE);
  display.display();
}

void drawReels(uint8_t s0, uint8_t s1, uint8_t s2) {
    uint8_t s[3] = { s0, s1, s2 };
    display.clearDisplay();
    for (int i = 0; i < 3; i++) {
        display.drawBitmap(reelX[i], REEL_Y,
                           symbols[s[i]], BITMAP_WIDTH, BITMAP_HEIGHT,
                           SSD1306_WHITE);
    }
    display.display();
}

void startSpin() {
    uint32_t now = millis();
    const uint16_t INITIAL_PERIOD = 60;   // быстрая прокрутка в начале
    
    for (int i = 0; i < 3; i++) {
        reels[i].spinning      = true;
        reels[i].lastTickMs    = now;
        reels[i].tickPeriod    = INITIAL_PERIOD;
        reels[i].stopAtMs      = now + 1500 + i * 700;  // 1.5с / 2.2с / 2.9с
        reels[i].currentSymbol = esp_random() % SYMBOL_COUNT;
    }
}

void updateReel(Reel& r) {
    if (!r.spinning) return;
    
    uint32_t now = millis();
    
    // время остановки наступило?
    if ((int32_t)(now - r.stopAtMs) >= 0) {
        r.spinning = false;
        r.currentSymbol = esp_random() % SYMBOL_COUNT;  // финальный бросок
        return;
    }
    
    // пора менять кадр?
    if (now - r.lastTickMs >= r.tickPeriod) {
        r.currentSymbol = (r.currentSymbol + 1) % SYMBOL_COUNT;
        r.lastTickMs = now;
        
        // плавное замедление: ближе к остановке тики реже
        uint32_t remaining = r.stopAtMs - now;
        if (remaining < 800) {
            r.tickPeriod = 60 + (800 - remaining) / 8;   // 60 → ~160 мс
        }
    }
}

struct IdleAnim {
    uint8_t  frame;
    uint32_t lastTickMs;
} idle = { 0, 0 };

void updateIdle() {
    if (millis() - idle.lastTickMs >= 500) {
        idle.frame = (idle.frame + 1) % SYMBOL_COUNT;
        idle.lastTickMs = millis();
    }
}

bool wasAnySpinning = false;

const char* const symbolNames[SYMBOL_COUNT] = {
    "Snow",     
    "Seven",    
    "Skull",    
    "Fruit"     
};

// Призы: [символ][совпадений-2]
// Колонка 0 = совпали 2, колонка 1 = совпали 3
const char* const payouts[SYMBOL_COUNT][2] = {
    { "Snow x1",   "Snow x3"     },   
    { "Seven x2",  "Seven x7"    },   
    { "Skull x0",  "Skull curse" },   
    { "Fruit x0.5","Fruit x2"    }    
};

// Возвращает индекс символа, который повторяется хотя бы дважды.
// -1 если все три разные.
int8_t findMatch() {
    uint8_t a = reels[0].currentSymbol;
    uint8_t b = reels[1].currentSymbol;
    uint8_t c = reels[2].currentSymbol;
    
    if (a == b) return a;     // покрывает и случай a==b==c
    if (b == c) return b;
    if (a == c) return a;     // <-- баг 4 пофикшен
    return -1;
}

uint8_t countMatches(int8_t symbol) {
    if (symbol < 0) return 0;
    uint8_t cnt = 0;
    for (int i = 0; i < 3; i++) {
        if (reels[i].currentSymbol == symbol) cnt++;
    }
    return cnt;
}

void showMessage(const char* msg) {
    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(WHITE);
    display.setCursor(10, 24);
    display.println(msg);
    display.display();
}

void result() {
    delay(1000);
    
    int8_t  symbol = findMatch();
    uint8_t matches = countMatches(symbol);
    
    if (matches == 3) {
        showMessage(payouts[symbol][1]);   // три в ряд
    } else if (matches == 2) {
        showMessage(payouts[symbol][0]);   // пара
    } else {
        showMessage("Lose");
    }
}

void loop() {
    if (gameStart) {
        startSpin();
        gameStart = false;   
        wasAnySpinning = true;
    }
    
    for (int i = 0; i < 3; i++) {
        updateReel(reels[i]);
    }

    drawReels(reels[0].currentSymbol, 
              reels[1].currentSymbol, 
              reels[2].currentSymbol);
    
   
    bool anySpinning = reels[0].spinning || reels[1].spinning || reels[2].spinning;
    if (wasAnySpinning && !anySpinning) {
        wasAnySpinning = false;
        result();           // здесь расшифровка
        delay(3000);
    }

    if (!anySpinning && !gameStart) {
        updateIdle();
        drawReels(idle.frame, idle.frame, idle.frame);
    }
}