// Prints raw KY-023 joystick values so wiring faults show up on Serial (115200).
// Uses the same pins as joystick_snake. The extra pins are read with pull-ups
// to catch the SW wire being plugged into a neighbouring header hole.

#define JOY_X    34
#define JOY_Y    35
#define JOY_SW   32
#define JOY_PWR  33

const int SCAN_PINS[] = {25, 26, 27, 14, 13};
const int SCAN_COUNT  = sizeof(SCAN_PINS) / sizeof(SCAN_PINS[0]);

void setup() {
  Serial.begin(115200);
  pinMode(JOY_PWR, OUTPUT);
  digitalWrite(JOY_PWR, HIGH);
  pinMode(JOY_SW, INPUT_PULLUP);
  for (int i = 0; i < SCAN_COUNT; i++) pinMode(SCAN_PINS[i], INPUT_PULLUP);
  analogReadResolution(12);
}

void loop() {
  Serial.printf("JOY X=%4d Y=%4d SW32=%d others:", analogRead(JOY_X), analogRead(JOY_Y), digitalRead(JOY_SW));
  for (int i = 0; i < SCAN_COUNT; i++) Serial.printf(" %d=%d", SCAN_PINS[i], digitalRead(SCAN_PINS[i]));
  Serial.println();
  delay(100);
}
