# ESP32 Snake (SSD1306 OLED + KY-023 joystick)

The classic Snake game on an ESP32 with a 0.96" 128x64 SSD1306 OLED (SPI) and a KY-023 analog joystick. It saves the high score in flash, so the score survives a power-off.

| Sketch | What it does |
|---|---|
| [`joystick_snake`](joystick_snake/joystick_snake.ino) | The game |
| [`joystick_test`](joystick_test/joystick_test.ino) | Prints raw joystick X/Y and button readings over Serial (115200), so you can check the wiring |
| [`oled_hello`](oled_hello/oled_hello.ino) | Shows "hello" on the OLED, so you can check the screen wiring before uploading the game |

## Hardware

- ESP32 dev board (tested on a NodeMCU ESP-32S, CP210x USB)
- 0.96" SSD1306 OLED, 7-pin SPI version
- KY-023 joystick module

### Wiring

**OLED**

| OLED | ESP32 |
|---|---|
| GND | GND |
| VCC | 3V3 |
| D0 (SCK) | GPIO18 |
| D1 (MOSI) | GPIO23 |
| RES | GPIO17 |
| DC | GPIO16 |
| CS | GPIO5 |

**Joystick**

| KY-023 | ESP32 |
|---|---|
| GND | GND |
| +5V | GPIO33 (driven HIGH, so the joystick gets 3.3 V) |
| VRx | GPIO34 |
| VRy | GPIO35 |
| SW | GPIO32 |

Don't power the joystick from 5V. The ESP32's analog pins only accept up to 3.3 V.

## Building

1. Install the ESP32 board package in the Arduino IDE (Boards Manager: **esp32** by Espressif).
2. Install the libraries **Adafruit SSD1306** and **Adafruit GFX Library**.
3. Select the board **ESP32 Dev Module**.
4. Open `joystick_snake/joystick_snake.ino` and click Upload.

If the upload fails with `Checksum error` or `No more data to read from the serial port`, set **Tools > Upload Speed** to **115200**. If it gets stuck on `Connecting...`, hold **IO0/BOOT**, tap **EN/RST**, then release **IO0**.

## Playing

- Keep your hand off the stick for the first second after power-up, because the stick's centre position is calibrated then.
- Click (press down) the stick to start, pause and resume.
- Move the stick to steer. The snake wraps around the screen edges and speeds up as it eats.

If the snake turns the wrong way, set `SWAP_XY`, `INVERT_X` or `INVERT_Y` near the top of the sketch to `true` and upload again.

## Troubleshooting

If the screen stays black, upload `oled_hello` first. When "hello" appears, the OLED wiring is fine. If Serial says `OLED init done` but the screen stays black, check the D0, D1, DC, CS and RES wires against the table.

To check the joystick, upload `joystick_test`, open the Serial Monitor at 115200 and move and click the stick.

- **X and Y** should sit around 1800–2000 at rest and swing towards 0 and 4095 when you move the stick.
- **SW32** should be 1 at rest and drop to 0 when you click.
- If SW32 never changes but one of the other listed pins does, the SW wire is in the wrong header hole.
