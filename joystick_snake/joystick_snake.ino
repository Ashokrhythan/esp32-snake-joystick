// SNAKE for ESP32 + 0.96" SSD1306 OLED (SPI) + KY-023 joystick
//
// OLED wiring (same as before):
//   GND -> GND   VCC -> 3V3   D0 -> GPIO18   D1 -> GPIO23
//   RES -> GPIO17   DC -> GPIO16   CS -> GPIO5
//
// Joystick wiring (all on the left header: chip facing you, USB at bottom):
//   GND  -> GND
//   +5V  -> GPIO33  (powered from a pin set HIGH = 3.3 V; the joystick draws < 1 mA)
//   VRx  -> GPIO34
//   VRy  -> GPIO35
//   SW   -> GPIO32
//   Do NOT connect the joystick to 5V: the ESP32's analog pins only accept up to 3.3 V.
//
// Controls: move the stick to steer, click (press down) the stick to start / pause.
// Keep your hand off the stick for the first second after power-up (centre calibration).
//
// Libraries: "Adafruit SSD1306" + "Adafruit GFX". Board: "ESP32 Dev Module".

#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Preferences.h>

// ---------- OLED ----------
#define OLED_CS   5
#define OLED_DC   16
#define OLED_RES  17
Adafruit_SSD1306 display(128, 64, &SPI, OLED_DC, OLED_RES, OLED_CS);

// ---------- Joystick ----------
#define JOY_X    34
#define JOY_Y    35
#define JOY_SW   32
#define JOY_PWR  33

// If the snake turns the wrong way, flip these and re-upload:
#define SWAP_XY   false   // up/down and left/right are swapped
#define INVERT_X  false   // left and right are reversed
#define INVERT_Y  false   // up and down are reversed
const int DEADZONE = 1200;  // how far (of ~2000) the stick must move to count

// ---------- Game grid ----------
const int CELL    = 4;                      // each cell is 4x4 px
const int COLS    = 128 / CELL;             // 32
const int PF_Y    = 10;                     // playfield starts below the score bar
const int ROWS    = (64 - PF_Y) / CELL;     // 13
const int MAX_LEN = COLS * ROWS;

enum Dir   { UP, DOWN, LEFT, RIGHT, NONE };
enum State { TITLE, PLAYING, PAUSED, GAME_OVER };

uint8_t snakeX[MAX_LEN], snakeY[MAX_LEN];   // index 0 is the head
int len;
Dir dir, nextDir;
uint8_t foodX, foodY;
uint32_t score, highScore;
bool newBest;
unsigned long lastStep, stepMs, gameOverAt;
State state = TITLE;

int centerX, centerY;
Preferences prefs;

// Forward declarations
Dir  readJoystick();
bool buttonPressed();
bool isOpposite(Dir a, Dir b);
bool onSnake(uint8_t x, uint8_t y);
void spawnFood();
void newGame();
void step();
void gameOver();
void printCentered(const char* s, int y, int size);
void drawTitle();
void drawGame();
void drawGameOver();

// ======================================================

void setup() {
  Serial.begin(115200);

  pinMode(JOY_PWR, OUTPUT);
  digitalWrite(JOY_PWR, HIGH);       // power the joystick
  pinMode(JOY_SW, INPUT_PULLUP);
  analogReadResolution(12);           // 0..4095

  if (!display.begin(SSD1306_SWITCHCAPVCC)) {
    Serial.println("SSD1306 init failed - check wiring");
    while (true) delay(1000);
  }
  display.setTextColor(SSD1306_WHITE);

  // Calibrate the stick's resting position
  delay(100);
  long ax = 0, ay = 0;
  for (int i = 0; i < 32; i++) {
    ax += analogRead(JOY_X);
    ay += analogRead(JOY_Y);
    delay(2);
  }
  centerX = ax / 32;
  centerY = ay / 32;

  prefs.begin("snake", false);
  highScore = prefs.getUInt("hi", 0);

  // ESP32's random() uses the hardware random generator, so no seed needed.
  drawTitle();
}

void loop() {
  bool btn = buttonPressed();
  Dir d = readJoystick();

  switch (state) {
    case TITLE:
      if (btn) newGame();
      break;

    case PLAYING:
      if (btn) {
        state = PAUSED;
        drawGame();
        break;
      }
      if (d != NONE && !isOpposite(d, dir)) nextDir = d;
      if (millis() - lastStep >= stepMs) {
        lastStep = millis();
        step();
        if (state == PLAYING) drawGame();
      }
      break;

    case PAUSED:
      if (btn) {
        state = PLAYING;
        lastStep = millis();
        drawGame();
      }
      break;

    case GAME_OVER:
      if (btn && millis() - gameOverAt > 600) newGame();
      break;
  }
}

// ---------- Input ----------

Dir readJoystick() {
  int x = analogRead(JOY_X) - centerX;
  int y = analogRead(JOY_Y) - centerY;
  if (SWAP_XY)  { int t = x; x = y; y = t; }
  if (INVERT_X) x = -x;
  if (INVERT_Y) y = -y;

  if (abs(x) < DEADZONE && abs(y) < DEADZONE) return NONE;
  if (abs(x) > abs(y)) return x > 0 ? RIGHT : LEFT;
  return y > 0 ? DOWN : UP;
}

bool buttonPressed() {               // debounced, true once per click
  static int lastStable = HIGH, lastRead = HIGH;
  static unsigned long lastFlip = 0;
  int r = digitalRead(JOY_SW);
  if (r != lastRead) {
    lastRead = r;
    lastFlip = millis();
  }
  if (millis() - lastFlip > 25 && r != lastStable) {
    lastStable = r;
    if (r == LOW) return true;
  }
  return false;
}

bool isOpposite(Dir a, Dir b) {
  return (a == UP && b == DOWN) || (a == DOWN && b == UP) ||
         (a == LEFT && b == RIGHT) || (a == RIGHT && b == LEFT);
}

// ---------- Game logic ----------

bool onSnake(uint8_t x, uint8_t y) {
  for (int i = 0; i < len; i++)
    if (snakeX[i] == x && snakeY[i] == y) return true;
  return false;
}

void spawnFood() {
  do {
    foodX = random(COLS);
    foodY = random(ROWS);
  } while (onSnake(foodX, foodY));
}

void newGame() {
  len = 3;
  for (int i = 0; i < len; i++) {
    snakeX[i] = COLS / 2 - i;
    snakeY[i] = ROWS / 2;
  }
  dir = nextDir = RIGHT;
  score = 0;
  newBest = false;
  stepMs = 160;                       // starting speed (ms per move)
  spawnFood();
  lastStep = millis();
  state = PLAYING;
  drawGame();
}

void step() {
  dir = nextDir;
  int nx = snakeX[0], ny = snakeY[0];
  switch (dir) {
    case UP:    ny--; break;
    case DOWN:  ny++; break;
    case LEFT:  nx--; break;
    case RIGHT: nx++; break;
    default: break;
  }
  // Walls wrap around to the other side
  if (nx < 0) nx = COLS - 1; else if (nx >= COLS) nx = 0;
  if (ny < 0) ny = ROWS - 1; else if (ny >= ROWS) ny = 0;

  bool eating = (nx == foodX && ny == foodY);

  // Hit yourself? (the tail moves out of the way unless we're growing)
  int checkLen = eating ? len : len - 1;
  for (int i = 0; i < checkLen; i++) {
    if (snakeX[i] == nx && snakeY[i] == ny) {
      gameOver();
      return;
    }
  }

  if (eating) len++;
  for (int i = len - 1; i > 0; i--) {
    snakeX[i] = snakeX[i - 1];
    snakeY[i] = snakeY[i - 1];
  }
  snakeX[0] = nx;
  snakeY[0] = ny;

  if (eating) {
    score++;
    if (stepMs > 60) stepMs -= 5;     // speed up a little
    if (len >= MAX_LEN) {             // filled the whole screen
      gameOver();
      return;
    }
    spawnFood();
  }
}

void gameOver() {
  state = GAME_OVER;
  gameOverAt = millis();
  if (score > highScore) {
    highScore = score;
    newBest = true;
    prefs.putUInt("hi", highScore);   // saved even after power off
  }
  drawGameOver();
}

// ---------- Drawing ----------

void printCentered(const char* s, int y, int size) {
  display.setTextSize(size);
  int w = strlen(s) * 6 * size;
  display.setCursor((128 - w) / 2, y);
  display.print(s);
}

void drawTitle() {
  char buf[24];
  display.clearDisplay();
  printCentered("SNAKE", 6, 3);
  printCentered("Click stick to play", 40, 1);
  snprintf(buf, sizeof(buf), "Best: %lu", (unsigned long)highScore);
  printCentered(buf, 54, 1);
  display.display();
}

void drawGame() {
  char buf[24];
  display.clearDisplay();

  display.setTextSize(1);
  display.setCursor(0, 0);
  snprintf(buf, sizeof(buf), "Score:%lu", (unsigned long)score);
  display.print(buf);
  snprintf(buf, sizeof(buf), "Best:%lu", (unsigned long)highScore);
  display.setCursor(128 - strlen(buf) * 6, 0);
  display.print(buf);
  display.drawFastHLine(0, 8, 128, SSD1306_WHITE);

  // Food = hollow square, snake = filled squares
  display.drawRect(foodX * CELL, PF_Y + foodY * CELL, 3, 3, SSD1306_WHITE);
  for (int i = 0; i < len; i++)
    display.fillRect(snakeX[i] * CELL, PF_Y + snakeY[i] * CELL, 3, 3, SSD1306_WHITE);

  if (state == PAUSED) {
    display.fillRect(32, 26, 64, 15, SSD1306_BLACK);
    display.drawRect(32, 26, 64, 15, SSD1306_WHITE);
    printCentered("PAUSED", 30, 1);
  }
  display.display();
}

void drawGameOver() {
  char buf[24];
  display.clearDisplay();
  printCentered("GAME OVER", 2, 2);
  snprintf(buf, sizeof(buf), "Score: %lu", (unsigned long)score);
  printCentered(buf, 26, 1);
  if (newBest) {
    printCentered("NEW BEST!", 38, 1);
  } else {
    snprintf(buf, sizeof(buf), "Best: %lu", (unsigned long)highScore);
    printCentered(buf, 38, 1);
  }
  printCentered("Click to play again", 54, 1);
  display.display();
}
