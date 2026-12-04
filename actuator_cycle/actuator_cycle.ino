// Two groups of VEVOR OK648 linear actuators, each group moving together in an
// endless in/out cycle:
//   group A: 2x 150 mm (relays on GPIO 32 / 33)
//   group B: 2x 300 mm (relays on GPIO 25 / 26)
// Shows the state, time left and a progress bar per group on the built-in OLED.
//
// Libraries (Arduino IDE > Library Manager): "Adafruit SSD1306" + "Adafruit GFX Library"

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// Board: Ideaspark ESP32 with 0.96" OLED (SSD1306, I2C address 0x3C)
#define OLED_SDA 21
#define OLED_SCL 22
#define OLED_RST -1

// ---------- SETTINGS ----------
// Full stroke time = stroke / speed, plus ~2 s extra so both actuators in a
// group always reach their internal end stop (keeps them in sync).
//   150 mm @ 14 mm/s ~ 11 s -> 13 s
//   300 mm @ 14 mm/s ~ 22 s -> 24 s   (1000 N version)
//   300 mm @  5 mm/s = 60 s -> 62 s   (1500 N version)
// Group B uses 62 s so it works for both 300 mm versions; time a real stroke
// and lower it if yours is the fast one.
//
// REST_MS is the break after every move (UP, break, DOWN, break).
// Keep it at least 200 ms so a relay opens before the other one closes.

struct Group {
  const char*   name;
  int           pinUp;     // relay IN -> red actuator wires
  int           pinDown;   // relay IN -> black actuator wires
  unsigned long moveMs;
  unsigned long restMs;
  unsigned long startDelayMs;  // wait before the first move
  // runtime
  int           state;
  unsigned long stateStart;
  unsigned long cycles;
};

enum State { STARTING, MOVING_UP, REST_AFTER_UP, MOVING_DOWN, REST_AFTER_DOWN };

Group groups[] = {
  // name    up  down  move   rest  start delay
  { "150mm", 32, 33,   13000, 1000, 0    },
  // Started 1 s later so both groups don't draw their start-up current at once
  { "300mm", 25, 26,   62000, 1000, 1000 },
};
const int GROUP_COUNT = sizeof(groups) / sizeof(groups[0]);

Adafruit_SSD1306 display(128, 64, &Wire, OLED_RST);

// Relay jumper on "L" (low-level trigger): pulling IN to GND = relay on.
// "Off" releases the pin (input / floating) instead of driving 3.3 V, because
// 3.3 V is not high enough to fully switch off a module powered from 5 V.
void setRelay(int pin, bool on) {
  if (on) {
    digitalWrite(pin, LOW);
    pinMode(pin, OUTPUT);
  } else {
    pinMode(pin, INPUT);
  }
}

void enterState(Group &g, int s) {
  setRelay(g.pinUp, false);
  setRelay(g.pinDown, false);
  g.state = s;
  g.stateStart = millis();
  if (s == MOVING_UP)   setRelay(g.pinUp, true);
  if (s == MOVING_DOWN) setRelay(g.pinDown, true);
}

unsigned long stateLength(const Group &g) {
  switch (g.state) {
    case STARTING:    return g.startDelayMs;
    case MOVING_UP:
    case MOVING_DOWN: return g.moveMs;
    default:          return g.restMs;
  }
}

void updateGroup(Group &g) {
  if (millis() - g.stateStart < stateLength(g)) return;
  switch (g.state) {
    // Start by going down so both actuators begin from the same end
    case STARTING:        enterState(g, MOVING_DOWN);     break;
    case MOVING_UP:       enterState(g, REST_AFTER_UP);   break;
    case REST_AFTER_UP:   enterState(g, MOVING_DOWN);     break;
    case MOVING_DOWN:     enterState(g, REST_AFTER_DOWN); break;
    case REST_AFTER_DOWN: g.cycles++; enterState(g, MOVING_UP); break;
  }
}

// One group row in the blue area: "150mm UP     11s" + progress bar
void drawGroup(const Group &g, int y) {
  unsigned long len = stateLength(g);
  unsigned long elapsed = millis() - g.stateStart;
  if (elapsed > len) elapsed = len;
  unsigned long left = (len - elapsed + 999) / 1000;

  display.setCursor(0, y);
  display.print(g.name);
  display.print(" ");
  switch (g.state) {
    case MOVING_UP:   display.print("UP");   break;
    case MOVING_DOWN: display.print("DOWN"); break;
    case STARTING:    display.print("WAIT"); break;
    default:          display.print("REST"); break;
  }

  // Direction arrow after the text
  int ax = 84;
  if (g.state == MOVING_UP)   display.fillTriangle(ax, y + 6, ax + 6, y + 6, ax + 3, y, SSD1306_WHITE);
  if (g.state == MOVING_DOWN) display.fillTriangle(ax, y, ax + 6, y, ax + 3, y + 6, SSD1306_WHITE);

  String t = String(left) + "s";
  display.setCursor(128 - 6 * t.length(), y);
  display.print(t);

  int w = len ? (int)(126UL * elapsed / len) : 126;
  display.drawRect(0, y + 10, 128, 8, SSD1306_WHITE);
  display.fillRect(1, y + 11, w, 6, SSD1306_WHITE);
}

void drawScreen() {
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);

  // Top band (yellow, y 0-15): cycle counts
  display.setCursor(0, 4);
  display.print("Cycles A:");
  display.print(groups[0].cycles);
  display.print(" B:");
  display.print(groups[1].cycles);

  // Blue area (y 16-63): one row + bar per group
  drawGroup(groups[0], 18);
  drawGroup(groups[1], 42);

  display.display();
}

void setup() {
  for (int i = 0; i < GROUP_COUNT; i++) {
    setRelay(groups[i].pinUp, false);
    setRelay(groups[i].pinDown, false);
  }

  Serial.begin(115200);

  Wire.begin(OLED_SDA, OLED_SCL);
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("OLED not found - check board selection");
  }

  for (int i = 0; i < GROUP_COUNT; i++) {
    groups[i].cycles = 0;
    enterState(groups[i], STARTING);
  }
}

void loop() {
  for (int i = 0; i < GROUP_COUNT; i++) updateGroup(groups[i]);

  static unsigned long lastDraw = 0;
  if (millis() - lastDraw > 200) {
    lastDraw = millis();
    drawScreen();
  }
}
