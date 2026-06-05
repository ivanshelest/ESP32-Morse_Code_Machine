#include <SPI.h>
#include <LoRa.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>


Adafruit_SSD1306 display(128, 64, &Wire, -1);


#define LORA_SCK  18
#define LORA_MISO 19
#define LORA_MOSI 23
#define LORA_CS    5
#define LORA_RST   4
#define LORA_DIO0  2


#define BTN_PIN 25


#define DOT_MAX    300
#define LETTER_GAP 800
#define WORD_GAP   3000


const char* morseAlphabet[] = {
  ".-",   // A
  "-...", // B
  "-.-.", // C
  "-..",  // D
  ".",    // E
  "..-.", // F
  "--.",  // G
  "....", // H
  "..",   // I
  ".---", // J
  "-.-",  // K
  ".-..", // L
  "--",   // M
  "-.",   // N
  "---",  // O
  ".--.", // P
  "--.-", // Q
  ".-.",  // R
  "...",  // S
  "-",    // T
  "..-",  // U
  "...-", // V
  ".--",  // W
  "-..-", // X
  "-.--", // Y
  "--.."  // Z
};


String currentMorse = "";
String currentWord = "";
String lastSent = "";
unsigned long pressStart = 0;
unsigned long lastRelease = 0;
bool wasPressed = false;


String lastReceived = "";


bool showingReceived = false;
unsigned long receivedAt = 0;
#define SHOW_RECEIVED_MS 5000  

char morseToChar(String morse) {
  for (int i = 0; i < 26; i++) {
    if (morse == morseAlphabet[i]) return 'A' + i;
  }
  return '?';
}

void updateDisplay() {
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);

  if (showingReceived) {
    
    display.setTextSize(1);
    display.setCursor(0, 0);
    display.println("<<< RECEIVED:");

    display.setTextSize(2);
    display.setCursor(0, 14);
    display.println(lastReceived);

    display.setTextSize(1);
    display.setCursor(0, 48);
    display.print("Sent: ");
    display.println(lastSent);
  } else {
    
    display.setTextSize(1);
    display.setCursor(0, 0);
    display.print("Morse: ");
    display.println(currentMorse);

    display.setCursor(0, 14);
    display.print("Word:  ");
    display.println(currentWord);

    display.setCursor(0, 28);
    display.print("Sent:  ");
    display.println(lastSent);

    display.setCursor(0, 42);
    display.print("RX:    ");
    display.println(lastReceived);

    display.setCursor(0, 56);
    display.println("TX ready");
  }

  display.display();
}

void sendWord() {
  if (currentWord.length() == 0) return;

  LoRa.beginPacket();
  LoRa.print(currentWord);
  LoRa.endPacket();

  lastSent = currentWord;
  currentWord = "";
  currentMorse = "";

  Serial.print("Відправлено: ");
  Serial.println(lastSent);

  showingReceived = false;
  updateDisplay();
}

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

    Serial.print("Отримано: ");
    Serial.println(lastReceived);

    updateDisplay();
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(BTN_PIN, INPUT_PULLUP);

  Wire.begin(21, 22);
  display.begin(SSD1306_SWITCHCAPVCC, 0x3C);
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);

  SPI.begin(LORA_SCK, LORA_MISO, LORA_MOSI, LORA_CS);
  LoRa.setPins(LORA_CS, LORA_RST, LORA_DIO0);

  display.setTextSize(1);
  display.setCursor(0, 0);

  if (!LoRa.begin(433E6)) {
    display.println("LoRa FAIL!");
    display.display();
    while (true);
  }

  display.println("LoRa OK!");
  display.display();
  delay(1000);
  updateDisplay();
}

void loop() {
  bool pressed = digitalRead(BTN_PIN) == LOW;
  unsigned long now = millis();

  
  checkReceive();

  
  if (showingReceived && now - receivedAt > SHOW_RECEIVED_MS) {
    showingReceived = false;
    updateDisplay();
  }

  
  if (pressed && !wasPressed) {
    pressStart = now;
    wasPressed = true;
    showingReceived = false;
  }

  
  if (!pressed && wasPressed) {
    unsigned long duration = now - pressStart;
    wasPressed = false;
    lastRelease = now;

    if (duration < DOT_MAX) {
      currentMorse += ".";
    } else {
      currentMorse += "-";
    }

    updateDisplay();
  }

  
  if (!pressed && !wasPressed && currentMorse.length() > 0) {
    if (now - lastRelease > LETTER_GAP && now - lastRelease < WORD_GAP) {
      char letter = morseToChar(currentMorse);
      currentWord += letter;
      currentMorse = "";
      Serial.print("Буква: ");
      Serial.println(letter);
      updateDisplay();
    }
  }

  
  if (!pressed && !wasPressed && now - lastRelease > WORD_GAP) {
    if (currentMorse.length() > 0) {
      char letter = morseToChar(currentMorse);
      currentWord += letter;
      currentMorse = "";
    }
    if (currentWord.length() > 0) {
      sendWord();
    }
  }
}