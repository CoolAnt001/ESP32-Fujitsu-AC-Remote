#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <IRremoteESP8266.h>
#include <IRsend.h>
#include <ir_Fujitsu.h>

// ---------- Pins (each button: one leg to the pin, other leg to GND) ----------
const uint16_t kIrLed = 23;   // IR drive: GPIO23 -> 1k resistor -> 2N2222 base
const int POWER_BTN = 18;
const int FAN_BTN   = 19;
const int UP_BTN    = 26;
const int DOWN_BTN  = 27;
const int SWING_BTN = 14;     // new
// OLED: SDA = 21, SCL = 22, VCC = 3.3V

const int TEMP_MIN = 18;
const int TEMP_MAX = 30;

// Swing options: 0 Off, 1 Vertical, 2 Horizontal, 3 Both
// Set to 2 if your AC only has up-down swing (cycles Off <-> Vertical)
const int SWING_STATES = 4;

// ---------- Objects ----------
IRFujitsuAC ac(kIrLed);
Adafruit_SSD1306 display(128, 64, &Wire, -1);

// ---------- State ----------
bool acOn = false;
int fanState = 0;              // 0 Auto, 1 Quiet, 2 Low, 3 Medium, 4 High
int swingState = 0;
int sentTemp = 24;
int pendingTemp = 24;
unsigned long pendingSince = 0;

// ---------- Button helper ----------
struct Button {
  int pin;
  bool last;
  unsigned long lastTime;
};

Button bPower = {POWER_BTN, HIGH, 0};
Button bFan   = {FAN_BTN,   HIGH, 0};
Button bUp    = {UP_BTN,    HIGH, 0};
Button bDown  = {DOWN_BTN,  HIGH, 0};
Button bSwing = {SWING_BTN, HIGH, 0};

// true once per press (with debounce)
bool pressed(Button &b) {
  bool now = digitalRead(b.pin);
  bool hit = false;
  if (now == LOW && b.last == HIGH && millis() - b.lastTime > 200) {
    hit = true;
    b.lastTime = millis();
  }
  b.last = now;
  return hit;
}

// ---------- OLED ----------
void showState() {
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);

  display.setTextSize(1);
  display.setCursor(0, 0);
  display.print(acOn ? "AC: ON" : "AC: OFF");

  const char* swingNames[] = {"Swing:Off", "Swing:Vert", "Swing:Horz", "Swing:Both"};
  display.setCursor(66, 0);
  display.print(swingNames[swingState]);

  display.setTextSize(3);
  display.setCursor(0, 20);
  display.print(pendingTemp);
  display.print("C");

  display.setTextSize(1);
  display.setCursor(0, 54);
  const char* names[] = {"Fan: Auto", "Fan: Quiet", "Fan: Low", "Fan: Medium", "Fan: High"};
  display.print(names[fanState]);

  display.display();
}

// ---------- AC ----------
void applyFan() {
  switch (fanState) {
    case 0: ac.setFanSpeed(kFujitsuAcFanAuto);  break;
    case 1: ac.setFanSpeed(kFujitsuAcFanQuiet); break;
    case 2: ac.setFanSpeed(kFujitsuAcFanLow);   break;
    case 3: ac.setFanSpeed(kFujitsuAcFanMed);   break;
    case 4: ac.setFanSpeed(kFujitsuAcFanHigh);  break;
  }
}

void applySwing() {
  switch (swingState) {
    case 0: ac.setSwing(kFujitsuAcSwingOff);   break;
    case 1: ac.setSwing(kFujitsuAcSwingVert);  break;
    case 2: ac.setSwing(kFujitsuAcSwingHoriz); break;
    case 3: ac.setSwing(kFujitsuAcSwingBoth);  break;
  }
}

void sendState() {
  ac.setMode(kFujitsuAcModeCool);
  ac.setTemp(sentTemp);
  applyFan();
  applySwing();
  if (acOn) ac.on(); else ac.off();
  ac.send();
  Serial.printf("Sent: %s, %dC, fan %d, swing %d\n",
                acOn ? "ON" : "OFF", sentTemp, fanState, swingState);
  showState();
}

// ---------- Setup ----------
void setup() {
  Serial.begin(115200);
  pinMode(POWER_BTN, INPUT_PULLUP);
  pinMode(FAN_BTN, INPUT_PULLUP);
  pinMode(UP_BTN, INPUT_PULLUP);
  pinMode(DOWN_BTN, INPUT_PULLUP);
  pinMode(SWING_BTN, INPUT_PULLUP);

  ac.begin();
  ac.setModel(ARRAH2E);

  Wire.begin(21, 22);
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("OLED not found");
  }
  showState();
}

// ---------- Loop ----------
void loop() {
  if (pressed(bPower)) {
    acOn = !acOn;
    sendState();
  }

  if (pressed(bFan)) {
    fanState = (fanState + 1) % 5;
    if (acOn) sendState(); else showState();
  }

  if (pressed(bSwing)) {
    swingState = (swingState + 1) % SWING_STATES;
    if (acOn) sendState(); else showState();
  }

  if (pressed(bUp) && pendingTemp < TEMP_MAX) {
    pendingTemp++;
    pendingSince = millis();
    showState();
  }

  if (pressed(bDown) && pendingTemp > TEMP_MIN) {
    pendingTemp--;
    pendingSince = millis();
    showState();
  }

  // Send the new temp 0.6 s after the last up/down press
  if (pendingTemp != sentTemp && millis() - pendingSince > 600) {
    sentTemp = pendingTemp;
    if (acOn) sendState(); else showState();
  }

  delay(10);
}


// Libraries to install: IRremoteESP8266, Adafruit SSD1306, Adafruit GFX.
// Power: GPIO18
// Fan: GPIO19
// Swing: GPIO14
// Temp up: GPIO26
// Temp down: GPIO27
// IR driver: GPIO23 -> 1k -> 2N2222 base, emitter -> GND, collector -> IR LED cathode, LED anode -> R2 -> 5V (VIN)
// OLED: VCC to 3.3V, GND to GND, SDA to GPIO21, SCL to GPIO22