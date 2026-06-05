# Morse LoRa Radio

A DIY two-way radio communication device based on ESP32 and SX1278 LoRa module. Messages are typed in Morse code using a single button and automatically decoded into English text displayed on an OLED screen. Both devices run identical firmware, each acting as transmitter and receiver simultaneously with no internet, Wi-Fi, or any infrastructure required.

---

## What it looks like

Device 1:

![Device 1 front](hardware/photos/photo_01.jpg)
![Device 1 side](hardware/photos/photo_02.jpg)

Device 2:

![Device 2 front](hardware/photos/photo_08.jpg)
![Device 2 side](hardware/photos/photo_09.jpg)

Transmitting "HELLO":

![Transmitting HELLO](hardware/photos/photo_14.jpg)

Receiving "HELLO" on the second device:

![Receiving HELLO](hardware/photos/photo_15.jpg)

---

## Features

- Single-button Morse code input — short press is a dot, long press is a dash
- Real-time Morse to English letter decoding on-device
- Automatic word transmission after 3 seconds of inactivity
- Both devices can send and receive at any time without switching modes
- OLED display shows current Morse symbol being typed, word in progress, last sent message, and last received message
- When a message arrives, the display switches to a large-text received view for 5 seconds
- Operates on 433 MHz LoRa radio — no internet or Wi-Fi required
- Tested range: up to 7 km in open terrain with approximately 0.5 second latency, 3-4 km in urban environments between buildings

---

## Components

| Component | Description |
|---|---|
| ESP32-WROOM-32U | Main microcontroller |
| SX1278 Ra-02 v4.0 | LoRa 433 MHz transceiver module |
| SSD1306 GM009605V4.3 | 0.96 inch 128x64 OLED display, I2C |
| OKY3223 | Tactile push button module |
| 433 MHz antenna | Whip antenna, u.FL connector |
| Breadboard | For prototyping |
| Jumper wires | Various |

---

## Wiring

### OLED Display (I2C)

| OLED Pin | ESP32 Pin |
|---|---|
| GND | GND |
| VDD | 3.3V |
| SCK | GPIO22 |
| SDA | GPIO21 |

> ⚠️ This module has pin order GND, VDD, SCK, SDA — GND comes first, not VCC. Double-check before powering on.

### SX1278 LoRa Module (SPI)

| LoRa Pin | ESP32 Pin |
|---|---|
| GND | GND |
| 3.3V | 3.3V |
| MISO | GPIO19 |
| DIO0 | GPIO2 |
| SCK | GPIO18 |
| MOSI | GPIO23 |
| RST | GPIO4 |
| NSS | GPIO5 |

> ⚠️ Power with 3.3V only — connecting 5V will permanently damage the module. Always attach the antenna before powering on.

### Button (OKY3223)

| Button Pin | ESP32 Pin |
|---|---|
| GND | GND |
| S (signal) | GPIO25 |

> The VCC pin is not connected. INPUT_PULLUP is used in firmware instead.

---

## Libraries Required

Install all three via Arduino IDE: Sketch -> Include Library -> Manage Libraries

- LoRa by sandeep.mistry
- Adafruit SSD1306 by Adafruit
- Adafruit GFX Library by Adafruit

---

## How to Flash

1. Download and install Arduino IDE from arduino.cc/en/software

2. Add ESP32 board support. Open File -> Preferences, find the "Additional Boards Manager URLs" field and paste the following:
```
https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json
```

3. Open Tools -> Board -> Boards Manager, search for "esp32", find the package by Espressif Systems and click Install. This will download approximately 300 MB.

4. Select the board: Tools -> Board -> ESP32 Arduino -> ESP32 Dev Module

5. Install all three libraries listed above.

6. Open firmware/morse_lora_radio/morse_lora_radio.ino

7. Connect the ESP32 via USB, select the correct port under Tools -> Port

8. Click Upload

9. Flash the same firmware to both devices. No changes needed between units.

---

## How to Use

| Action | Result |
|---|---|
| Short press, under 300 ms | Dot |
| Long press, over 300 ms | Dash |
| Pause of 800 ms | Current Morse symbol is decoded and added to the word |
| Pause of 3000 ms | Word is sent via LoRa to the other device |

### Morse Code Reference

```
A .-      B -...    C -.-.    D -..
E .       F ..-.    G --.     H ....
I ..      J .---    K -.-     L .-..
M --      N -.      O ---     P .--.
Q --.-    R .-.     S ...     T -
U ..-     V ...-    W .--     X -..-
Y -.--    Z --..
```

### Example — typing SOS

```
S: three short presses, pause
O: three long presses, pause
S: three short presses, then wait 3 seconds
```

The word SOS is automatically transmitted after the 3 second gap.

---

## Configurable Parameters

The following timing constants can be adjusted at the top of the firmware file:

```cpp
#define DOT_MAX    300   // ms — threshold between dot and dash
#define LETTER_GAP 800   // ms — pause duration to finalize a letter
#define WORD_GAP  3000   // ms — pause duration to send the word
```

---

## How It Works

The firmware runs a single loop on each device that handles both input and radio simultaneously.

When the button is pressed, the firmware records the start time. When released, it measures the duration — under 300 ms is a dot, 300 ms or more is a dash. The symbol is appended to the current Morse string and shown on the display.

After 800 ms of inactivity the current Morse string is looked up in a 26-entry character table. The matching letter is appended to the current word and the Morse string is cleared.

After 3000 ms of inactivity the current word is packed into a LoRa packet and transmitted at 433 MHz. The display updates to show the sent word.

On the receiving side, the loop calls LoRa.parsePacket() on every iteration. When a packet arrives, the payload is read byte by byte into a string and shown on the display in large text for 5 seconds. After that the display returns to the normal input view.

Because the loop never blocks with delay(), incoming packets are processed even while the user is actively typing on the same device.

---


## Author

Ivan Shelest

---

## License

MIT License — free to use, modify and distribute.
