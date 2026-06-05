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

## 🔌 Wiring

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

## Project Structure

```
morse-lora-radio/
├── README.md
├── firmware/
│   └── morse_lora_radio/
│       └── morse_lora_radio.ino
└── hardware/
    └── photos/
        ├── device1_front.jpg
        ├── device1_side.jpg
        ├── device2_front.jpg
        ├── device2_side.jpg
        ├── tx_hello.jpg
        └── rx_hello.jpg
```

---

## Author

Ivan [surname]

---

## License

MIT License — free to use, modify and distribute.

---

## Code Explanation

### Libraries

```cpp
#include <SPI.h>
#include <LoRa.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
```

- `SPI.h` - built-in Arduino library that handles the SPI communication bus used to talk to the LoRa module
- `LoRa.h` - library by sandeep.mistry that abstracts all SX1278 radio operations into simple send/receive calls
- `Wire.h` - built-in Arduino library that handles the I2C communication bus used to talk to the OLED display
- `Adafruit_GFX.h` - base graphics library by Adafruit that provides text and drawing primitives
- `Adafruit_SSD1306.h` - driver library for the SSD1306 OLED controller chip, built on top of Adafruit GFX

---

### Display Initialization

```cpp
Adafruit_SSD1306 display(128, 64, &Wire, -1);
```

Creates a display object with resolution 128x64 pixels, using the Wire I2C bus. The `-1` means no hardware reset pin is connected.

---

### Pin Definitions

```cpp
#define LORA_SCK  18
#define LORA_MISO 19
#define LORA_MOSI 23
#define LORA_CS    5
#define LORA_RST   4
#define LORA_DIO0  2
```

SPI bus pins for the LoRa module. SCK is the clock, MISO is data from module to ESP32, MOSI is data from ESP32 to module, CS is chip select (tells the module when to listen), RST is hardware reset, DIO0 is the interrupt line used to signal when a packet has arrived or been sent.

```cpp
#define BTN_PIN 25
```

GPIO pin connected to the signal pin of the button module.

---

### Timing Constants

```cpp
#define DOT_MAX    300
#define LETTER_GAP 800
#define WORD_GAP   3000
```

- `DOT_MAX` - button presses shorter than 300ms are treated as a dot, longer as a dash
- `LETTER_GAP` - after 800ms of no input the current Morse symbol is decoded into a letter
- `WORD_GAP` - after 3000ms of no input the accumulated word is transmitted over LoRa

---

### Morse Alphabet Table

```cpp
const char* morseAlphabet[] = {
  ".-",    // A
  "-...",  // B
  ...
  "--.."   // Z
};
```

A 26-element array of strings indexed from 0 (A) to 25 (Z). Each string is the standard ITU Morse code representation of that letter. The index directly maps to the alphabet: index 0 = A, index 1 = B, and so on.

---

### State Variables

```cpp
String currentMorse = "";
String currentWord  = "";
String lastSent     = "";
unsigned long pressStart  = 0;
unsigned long lastRelease = 0;
bool wasPressed = false;
```

- `currentMorse` - the dots and dashes being built for the current symbol, e.g. `".-"` for A
- `currentWord` - letters accumulated so far in the current word, e.g. `"HI"`
- `lastSent` - the last word that was transmitted, kept for display purposes
- `pressStart` - timestamp recorded when the button goes down, used to measure press duration
- `lastRelease` - timestamp recorded when the button is released, used to detect gaps between symbols and words
- `wasPressed` - tracks whether the button was pressed on the previous loop iteration to detect press and release edges

```cpp
String lastReceived = "";
bool showingReceived = false;
unsigned long receivedAt = 0;
#define SHOW_RECEIVED_MS 5000
```

- `lastReceived` - the last message received from the other device
- `showingReceived` - flag that switches the display into received-message mode
- `receivedAt` - timestamp of when the last message arrived, used to auto-dismiss after 5 seconds
- `SHOW_RECEIVED_MS` - how long in milliseconds the received message stays on screen before returning to the normal input view

---

### morseToChar()

```cpp
char morseToChar(String morse) {
  for (int i = 0; i < 26; i++) {
    if (morse == morseAlphabet[i]) return 'A' + i;
  }
  return '?';
}
```

Iterates through all 26 entries of the Morse table looking for a match with the input string. When found, returns the corresponding character using ASCII arithmetic: `'A' + 0` = A, `'A' + 1` = B, and so on. If no match is found, returns `?` to indicate an unrecognized symbol.

---

### updateDisplay()

```cpp
void updateDisplay() {
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);

  if (showingReceived) {
    // large received message view
  } else {
    // normal input view
  }

  display.display();
}
```

Redraws the entire screen from scratch every time it is called. Has two modes controlled by the `showingReceived` flag.

In normal mode it shows four rows: the current Morse symbol being typed, the word in progress, the last sent word, and the last received word. In received mode it shows the incoming message in large size 2 text with a `<<< RECEIVED:` header. The final `display.display()` call pushes the frame buffer to the physical screen.

---

### sendWord()

```cpp
void sendWord() {
  if (currentWord.length() == 0) return;

  LoRa.beginPacket();
  LoRa.print(currentWord);
  LoRa.endPacket();

  lastSent = currentWord;
  currentWord = "";
  currentMorse = "";
  ...
}
```

Guards against sending an empty packet with the length check. Opens a LoRa packet, writes the word string into it, and closes the packet which triggers the actual radio transmission. After sending, saves the word to `lastSent` for display and clears both `currentWord` and `currentMorse` to prepare for the next input.

---

### checkReceive()

```cpp
void checkReceive() {
  int packetSize = LoRa.parsePacket();
  if (packetSize) {
    String incoming = "";
    while (LoRa.available()) {
      incoming += (char)LoRa.read();
    }
    lastReceived = incoming;
    receivedAt = millis();
    showingReceived = true;
    updateDisplay();
  }
}
```

Polls the LoRa radio for any incoming packet without blocking. `LoRa.parsePacket()` returns 0 if nothing arrived, or the byte length of the packet if one is waiting. The payload is read byte by byte and concatenated into a string. After reading, `showingReceived` is set to true which causes `updateDisplay()` to switch into received-message mode.

---

### setup()

```cpp
void setup() {
  Serial.begin(115200);
  pinMode(BTN_PIN, INPUT_PULLUP);

  Wire.begin(21, 22);
  display.begin(SSD1306_SWITCHCAPVCC, 0x3C);

  SPI.begin(LORA_SCK, LORA_MISO, LORA_MOSI, LORA_CS);
  LoRa.setPins(LORA_CS, LORA_RST, LORA_DIO0);

  if (!LoRa.begin(433E6)) {
    display.println("LoRa FAIL!");
    while (true);
  }
}
```

Runs once on power-on. Initializes Serial for debug output at 115200 baud. Configures the button pin with `INPUT_PULLUP` which enables an internal resistor that pulls the pin to 3.3V so no external resistor is needed. Starts the I2C bus on GPIO21 and GPIO22, initializes the OLED at I2C address `0x3C`. Starts the SPI bus and initializes the LoRa module at 433 MHz. If LoRa fails to start, displays an error message and halts forever with `while(true)`.

---

### loop()

```cpp
void loop() {
  bool pressed = digitalRead(BTN_PIN) == LOW;
  unsigned long now = millis();

  checkReceive();

  // auto-dismiss received screen after 5 seconds
  if (showingReceived && now - receivedAt > SHOW_RECEIVED_MS) { ... }

  // detect button press (falling edge)
  if (pressed && !wasPressed) { pressStart = now; wasPressed = true; }

  // detect button release (rising edge), classify dot or dash
  if (!pressed && wasPressed) {
    unsigned long duration = now - pressStart;
    if (duration < DOT_MAX) currentMorse += ".";
    else                    currentMorse += "-";
  }

  // detect letter gap — decode symbol into letter
  if (!pressed && currentMorse.length() > 0) {
    if (now - lastRelease > LETTER_GAP && now - lastRelease < WORD_GAP) { ... }
  }

  // detect word gap — send the accumulated word
  if (!pressed && now - lastRelease > WORD_GAP) { sendWord(); }
}
```

Runs continuously without any `delay()` calls, which is critical. Because the loop never blocks, `checkReceive()` is called thousands of times per second and can catch an incoming packet at any moment, even while the user is actively typing. 

Button edge detection uses the `wasPressed` flag: `pressed && !wasPressed` means the button just went down this iteration, `!pressed && wasPressed` means it just came up. Timing is measured with `millis()` which returns the number of milliseconds since boot as an unsigned long, making it safe from overflow for up to 49 days.

The letter and word gap detection compares `now - lastRelease` against the threshold constants. The letter gap check additionally requires the elapsed time to be less than `WORD_GAP` to avoid decoding the same symbol twice when the word gap fires.

## Author

Ivan Shelest

---

## License

MIT License — free to use, modify and distribute.
