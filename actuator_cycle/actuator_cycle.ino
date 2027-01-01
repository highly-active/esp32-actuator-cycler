// Vier VEVOR OK648 lineaire actuatoren, elk met een eigen paar relais (8 relais).
// Elke actuator beweegt los in een eindeloze in/uit-cyclus:
//   150-1: 150 mm (relais op GPIO 32 / 33)
//   150-2: 150 mm (relais op GPIO 27 / 13)
//   150-3: 150 mm (relais op GPIO 25 / 26)
//   300-1: 300 mm (relais op GPIO 18 / 19)
// Sloebers: de standen zijn op de telefoon te zien, zonder ingebouwd scherm.
//
// Bediening met de telefoon: de ESP32 maakt een eigen wifi-netwerk. Verbind daarmee
// en open http://192.168.4.1 om elke actuator aan/uit te zetten of alles te stoppen.
//
// WiFi, WebServer en Update zitten in het ESP32-boardpakket (3.3.12).

#include <WiFi.h>
#include <WebServer.h>
#include <Update.h>
#include <Preferences.h>
#include <mutex>
#include "page.h"
#include "logo.h"
#include "sloebers_wifi.h"

// ---------- INSTELLINGEN ----------
// Het wachtwoord staat alleen lokaal in sloebers_wifi.h.
const char* WIFI_NAAM       = "Sloebers-Wagen";

const int PAUSE_PIN = 23;  // normaal open drukknop naar GND
const int MAX_OFFSET_S = 120;
const int MAX_MOVE_S = 120;

// Bewegingstijd = volledige slag / snelheid, plus ~2 s extra zodat elke actuator
// zijn eindstop haalt.
//   150 mm @ 14 mm/s ~ 11 s -> 13 s
//   300 mm @ 14 mm/s ~ 22 s -> 24 s   (1000 N-versie)
//   300 mm @  5 mm/s = 60 s -> 62 s   (1500 N-versie)
// De 300 mm-actuator staat op 62 s voor de langzame versie. Meet een echte
// slag en verlaag het als je de snelle versie hebt.
//
// De pauze komt na elke beweging (OMHOOG, pauze, OMLAAG, pauze).
// Houd die minstens 200 ms, zodat het ene relais open is voordat het andere sluit.

enum State { STARTING, MOVING_UP, REST_AFTER_UP, MOVING_DOWN, REST_AFTER_DOWN, STOPPED };

// Eén Group per actuator
struct Group {
  const char*   name;
  int           pinUp;     // relais IN -> rode draad van de actuator
  int           pinDown;   // relais IN -> zwarte draad van de actuator
  unsigned long moveMs;
  unsigned long restMs;
  unsigned long startDelayMs;  // wachttijd voor de eerste beweging
  // tijdens het draaien
  bool          enabled;
  int           state;
  int           resumeMove;    // beweging waarmee hij weer begint na aanzetten
  unsigned long stateStart;
  unsigned long cycles;        // aantal afgemaakte OMHOOG-bewegingen
};

// GPIO 0, 2, 5, 12 en 15 (opstartpinnen), 6-11 (flash), 14 (pulst bij opstarten),
// 21/22 en 34-39 (alleen ingang) worden bewust niet gebruikt.
Group groups[] = {
  // naam    omhoog omlaag beweging pauze startvertraging
  { "150-1", 32,    33,    13000,   1000, 0     },
  { "150-2", 27,    13,    13000,   1000, 9000  },
  { "150-3", 25,    26,    13000,   1000, 19000 },
  { "300-1", 18,    19,    62000,   1000, 3000  },
};
const int GROUP_COUNT = sizeof(groups) / sizeof(groups[0]);

struct Timings {
  uint8_t offsetS[GROUP_COUNT];  // De vorige versie bewaarde alleen deze vier bytes.
  uint8_t moveS[GROUP_COUNT];
};

const unsigned long RELAY_GAP_MS = 200;
std::mutex motionMutex;
bool buttonHeld = false;
Preferences settings;
bool storageReady = false;

WebServer server(80);
bool otaArmed = false;
unsigned long otaIssuedMs = 0;
const unsigned long OTA_WINDOW_MS = 120000;
const char *otaError = nullptr;

// Relais-jumper op "L" (laag-actief): IN naar GND trekken = relais aan.
// "Uit" laat de pin los (input / zwevend) in plaats van 3,3 V te sturen, omdat
// 3,3 V niet hoog genoeg is om een module op 5 V helemaal uit te zetten.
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

bool isMoving(const Group &g) {
  return g.state == MOVING_UP || g.state == MOVING_DOWN;
}

unsigned long stateLength(const Group &g) {
  switch (g.state) {
    case STARTING:    return RELAY_GAP_MS + g.startDelayMs;
    case MOVING_UP:
    case MOVING_DOWN: return g.moveMs;
    case STOPPED:     return 0;
    default:          return g.restMs;
  }
}

void updateGroup(Group &g) {
  unsigned long inState = millis() - g.stateStart;

  if (g.state == STOPPED) {
    if (g.enabled) enterState(g, STARTING);
    return;
  }
  // Uitgezet: een lopende beweging wordt eerst afgemaakt, een pauze of startwacht stopt meteen
  if (!g.enabled && !isMoving(g)) {
    enterState(g, STOPPED);
    return;
  }
  if (inState < stateLength(g)) return;

  switch (g.state) {
    case STARTING:
      enterState(g, g.resumeMove);
      break;
    case MOVING_UP:
      g.cycles++;
      g.resumeMove = MOVING_DOWN;
      enterState(g, g.enabled ? REST_AFTER_UP : STOPPED);
      break;
    case REST_AFTER_UP:
      enterState(g, MOVING_DOWN);
      break;
    case MOVING_DOWN:
      g.resumeMove = MOVING_UP;
      enterState(g, g.enabled ? REST_AFTER_DOWN : STOPPED);
      break;
    case REST_AFTER_DOWN:
      enterState(g, MOVING_UP);
      break;
  }
}

void stopAll(bool disable) {
  for (Group &g : groups) {
    if (disable) g.enabled = false;
    g.resumeMove = MOVING_DOWN;
    enterState(g, STOPPED);
  }
}

void updateMotion() {
  static unsigned long lastPressed = 0;
  std::lock_guard<std::mutex> lock(motionMutex);
  if (digitalRead(PAUSE_PIN) == LOW) {
    if (!buttonHeld) stopAll(false);
    buttonHeld = true;
    lastPressed = millis();
    return;
  }
  // Meteen stoppen bij indrukken, alleen het loslaten ontdenderen.
  if (buttonHeld && millis() - lastPressed < 50) return;
  buttonHeld = false;
  for (Group &g : groups) updateGroup(g);
}

// Geen netwerkverkeer, flashopslag of schermupdates in de relaisbesturing.
void motionTask(void *) {
  for (;;) {
    updateMotion();
    vTaskDelay(pdMS_TO_TICKS(5));
  }
}

bool snapshot(Group *copy) {
  std::lock_guard<std::mutex> lock(motionMutex);
  memcpy(copy, groups, sizeof(groups));
  return buttonHeld;
}

Timings currentTimings() {
  std::lock_guard<std::mutex> lock(motionMutex);
  Timings times;
  for (int i = 0; i < GROUP_COUNT; i++) {
    times.offsetS[i] = groups[i].startDelayMs / 1000;
    times.moveS[i] = groups[i].moveMs / 1000;
  }
  return times;
}

void applyTimings(const Timings &times) {
  for (int i = 0; i < GROUP_COUNT; i++) {
    groups[i].startDelayMs = times.offsetS[i] * 1000UL;
    groups[i].moveMs = times.moveS[i] * 1000UL;
  }
}

void loadTimings() {
  storageReady = settings.begin("actuator", false);
  if (!storageReady) {
    Serial.println("Opslag niet beschikbaar - standaardtijden actief");
    return;
  }
  if (!settings.isKey("offsets")) return;
  Timings times = currentTimings();
  size_t size = settings.getBytes("offsets", &times, sizeof(times));
  if (size != sizeof(times.offsetS) && size != sizeof(times)) {
    Serial.println("Leesfout - standaardtijden actief");
    return;
  }
  for (int i = 0; i < GROUP_COUNT; i++) {
    if (times.offsetS[i] > MAX_OFFSET_S || times.moveS[i] < 1 || times.moveS[i] > MAX_MOVE_S) {
      Serial.println("Ongeldige tijden - standaardtijden actief");
      return;
    }
  }
  applyTimings(times);
}

// Vaste code voor de webpagina (die vertaalt hem zelf)
const char* stateCode(const Group &g) {
  switch (g.state) {
    case MOVING_UP:   return "UP";
    case MOVING_DOWN: return "DOWN";
    case STARTING:    return "WAIT";
    case STOPPED:     return "OFF";
    default:          return "REST";
  }
}

// ---------- WEB ----------
bool otaReady() {
  if (millis() - otaIssuedMs >= OTA_WINDOW_MS) otaArmed = false;
  return otaArmed;
}

void handleStatus() {
  Group current[GROUP_COUNT];
  bool paused = snapshot(current);
  String json = "{\"clients\":" + String(WiFi.softAPgetStationNum());
  json += ",\"otaReady\":" + String(otaReady() ? "true" : "false");
  json += ",\"paused\":" + String(paused ? "true" : "false") + ",\"groups\":[";
  for (int i = 0; i < GROUP_COUNT; i++) {
    const Group &g = current[i];
    unsigned long len = stateLength(g);
    unsigned long elapsed = millis() - g.stateStart;
    if (elapsed > len) elapsed = len;
    int pct = len ? (int)(100UL * elapsed / len) : 0;
    unsigned long left = (len - elapsed + 999) / 1000;
    if (i) json += ",";
    json += "{\"name\":\"" + String(g.name) + "\"";
    json += ",\"on\":" + String(g.enabled ? "true" : "false");
    json += ",\"state\":\"" + String(stateCode(g)) + "\"";
    json += ",\"left\":" + String(left);
    json += ",\"pct\":" + String(pct);
    json += ",\"offset\":" + String(g.startDelayMs / 1000);
    json += ",\"duration\":" + String(g.moveMs / 1000);
    json += ",\"cycles\":" + String(g.cycles) + "}";
  }
  json += "]}";
  server.send(200, "application/json", json);
}

void setEnabled(int index) {
  bool on = server.arg("on") == "1";
  bool blocked;
  {
    std::lock_guard<std::mutex> lock(motionMutex);
    blocked = on && (buttonHeld || digitalRead(PAUSE_PIN) == LOW);
    if (!blocked) {
      if (on) otaArmed = false;
      for (int i = 0; i < GROUP_COUNT; i++) {
        if (index == -1 || index == i) groups[i].enabled = on;
      }
    }
  }
  if (blocked) server.send(409, "text/plain", "Fysieke pauzeknop ingedrukt");
  else server.send(200, "text/plain", "ok");
}

void handleSet() {
  String id = server.arg("g");
  int i = id.toInt();
  if (id != String(i) || i < 0 || i >= GROUP_COUNT) {
    server.send(400, "text/plain", "onbekende actuator");
    return;
  }
  setEnabled(i);
}

void handleAll() {
  setEnabled(-1);
}

bool readSeconds(const String &name, int minimum, int maximum, uint8_t &seconds) {
  String value = server.arg(name);
  long s = value.toInt();
  if (s < minimum || s > maximum || value != String(s)) return false;
  seconds = s;
  return true;
}

void handleTimings() {
  Timings times = currentTimings();
  // Een nog geopende oude webpagina stuurt alleen de startvertragingen.
  bool hasDurations = false;
  for (int i = 0; i < GROUP_COUNT; i++) {
    if (server.hasArg("m" + String(i))) hasDurations = true;
  }
  for (int i = 0; i < GROUP_COUNT; i++) {
    if (!readSeconds("s" + String(i), 0, MAX_OFFSET_S, times.offsetS[i]) ||
        (hasDurations && !readSeconds("m" + String(i), 1, MAX_MOVE_S, times.moveS[i]))) {
      server.send(400, "text/plain", "Vul hele seconden in: startvertraging 0 tot 120, slagduur 1 tot 120.");
      return;
    }
  }
  if (!storageReady || settings.putBytes("offsets", &times, sizeof(times)) != sizeof(times)) {
    server.send(500, "text/plain", "Opslaan mislukt. De oude tijden blijven actief.");
    return;
  }
  {
    std::lock_guard<std::mutex> lock(motionMutex);
    applyTimings(times);
    stopAll(false);
  }
  server.send(200, "text/plain", "ok");
}

void handleStop() {
  {
    std::lock_guard<std::mutex> lock(motionMutex);
    stopAll(true);
  }
  otaIssuedMs = millis();
  otaArmed = true;
  server.send(200, "text/plain", "ok");
}

// Alleen NOODSTOP opent het uploadvenster. De fysieke pauzeknop is niet voldoende.
void receiveFirmware() {
  if (!server.hasRaw()) return;
  HTTPRaw &chunk = server.raw();
  if (chunk.status == RAW_START) {
    otaError = nullptr;
    bool allowed = otaReady();
    otaArmed = false;
    if (!allowed) {
      otaError = "Tik eerst op NOODSTOP en start de upload binnen 2 minuten.";
      return;
    }
    int bytes = server.clientContentLength();
    if (server.header("Content-Type") != "application/octet-stream" || bytes <= 0) {
      otaError = "Kies het firmwarebestand actuator_cycle.ino.bin.";
      return;
    }
    if (!Update.begin(bytes, U_FLASH)) {
      otaError = Update.hasError() ? Update.errorString() : "Kan de firmware-update niet starten.";
      return;
    }
  } else if (chunk.status == RAW_ABORTED) {
    if (Update.isRunning()) Update.abort();
    Serial.println("Firmware-upload afgebroken");
  } else if (chunk.status == RAW_WRITE && !otaError) {
    if (Update.write(chunk.buf, chunk.currentSize) != chunk.currentSize) {
      otaError = Update.hasError() ? Update.errorString() : "Firmware niet volledig geschreven.";
      if (Update.isRunning()) Update.abort();
    }
  }
}

void finishFirmware() {
  if (!server.hasRaw() || server.raw().status != RAW_END) {
    server.send(400, "text/plain", "Geen firmware ontvangen.");
    return;
  }
  if (!otaError && !Update.end()) {
    otaError = Update.hasError() ? Update.errorString() : "Firmware niet geaccepteerd.";
  }
  if (otaError) {
    server.send(400, "text/plain", otaError);
    return;
  }
  server.send(200, "text/plain", "Update geslaagd. De ESP32 start nu opnieuw.");
  delay(500);
  ESP.restart();
}

void setupWeb() {
  WiFi.mode(WIFI_AP);
  if (!WiFi.softAP(WIFI_NAAM, WIFI_WACHTWOORD)) {
    Serial.println("Wifi starten mislukt - actuatoren werken zonder telefoon");
    return;
  }

  const char *headers[] = {"Content-Type"};
  server.collectHeaders(headers, 1);
  server.on("/", HTTP_GET, []() { server.send_P(200, "text/html", PAGE_HTML); });
  server.on("/logo.png", HTTP_GET, []() {
    server.sendHeader("Cache-Control", "max-age=86400");
    server.send_P(200, "image/png", (const char*)LOGO_PNG, LOGO_PNG_LEN);
  });
  server.on("/status", HTTP_GET, handleStatus);
  server.on("/set", HTTP_POST, handleSet);
  server.on("/all", HTTP_POST, handleAll);
  server.on("/offsets", HTTP_POST, handleTimings);
  server.on("/stop", HTTP_POST, handleStop);
  server.on("/update", HTTP_POST, finishFirmware, receiveFirmware);
  server.onNotFound([]() { server.send(404, "text/plain", "niet gevonden"); });
  server.begin();
}

void setup() {
  pinMode(PAUSE_PIN, INPUT_PULLUP);
  stopAll(false);

  Serial.begin(115200);
  loadTimings();
  for (Group &g : groups) g.enabled = true;
  if (xTaskCreate(motionTask, "actuatoren", 4096, nullptr, 2, nullptr) != pdPASS) {
    Serial.println("Fout: relaisbesturing niet gestart - alle relais blijven uit");
    for (;;) delay(1000);
  }

  setupWeb();
  Serial.print("Wifi: ");
  Serial.print(WIFI_NAAM);
  Serial.print("  pagina: http://");
  Serial.println(WiFi.softAPIP());
}

void loop() {
  server.handleClient();
}