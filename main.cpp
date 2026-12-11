#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <IRremoteESP8266.h>
#include <IRsend.h>
#include <ir_Fujitsu.h>

// Buttons connect between their assigned GPIO and GND.
const uint16_t kIrLed = 23;  // GPIO23 -> 1k resistor -> 2N2222 base
const int POWER_BTN = 18;
const int FAN_BTN   = 19;
const int UP_BTN    = 26;
const int DOWN_BTN  = 27;
const int SWING_BTN = 14;

// OLED: SDA = GPIO21, SCL = GPIO22, VCC = 3.3V
const int TEMP_MIN = 18;
const int TEMP_MAX = 30;
const int SWING_STATES = 4;  // Off, Vertical, Horizontal, Both

IRFujitsuAC ac(kIrLed);
Adafruit_SSD1306 display(128, 64, &Wire, -1);

bool acOn = false;
int fanState = 0;  // Auto, Quiet, Low, Medium, High
int swingState = 0;
int sentTemp = 24;
int pendingTemp = 24;
unsigned long pendingSince = 0;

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

// Detect one press edge and ignore presses within the debounce interval.
bool pressed(Button &b) {
  const bool now = digitalRead(b.pin);
  const bool hit = now == LOW && b.last == HIGH &&
                   millis() - b.lastTime > 200;
  if (hit) b.lastTime = millis();
  b.last = now;
  return hit;
}

void showState() {
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);

  display.setCursor(0, 0);
  display.print(acOn ? "AC: ON" : "AC: OFF");

  // Short labels fit on the 128px display.
  const char *swingNames[] = {"S:Off", "S:Vert", "S:Horz", "S:Both"};
  display.setCursor(88, 0);
  display.print(swingNames[swingState]);

  display.setTextSize(3);
  display.setCursor(0, 20);
  display.print(pendingTemp);
  display.print("C");

  display.setTextSize(1);
  display.setCursor(0, 54);
  const char *fanNames[] = {
    "Fan: Auto", "Fan: Quiet", "Fan: Low", "Fan: Medium", "Fan: High"
  };
  display.print(fanNames[fanState]);
  display.display();
}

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
  if (acOn) ac.on();
  else ac.off();

  ac.send();
  Serial.printf("Sent: %s, %dC, fan %d, swing %d\n",
                acOn ? "ON" : "OFF", sentTemp, fanState, swingState);
  showState();
}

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
  } else {
    showState();
  }
}

void loop() {
  if (pressed(bPower)) {
    acOn = !acOn;
    sendState();
  }

  if (pressed(bFan)) {
    fanState = (fanState + 1) % 5;
    if (acOn) sendState();
    else showState();
  }

  if (pressed(bSwing)) {
    swingState = (swingState + 1) % SWING_STATES;
    if (acOn) sendState();
    else showState();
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

  // Transmit the new temperature 600ms after the final adjustment.
  if (pendingTemp != sentTemp && millis() - pendingSince > 600) {
    sentTemp = pendingTemp;
    if (acOn) sendState();
    else showState();
  }

  delay(10);
}
