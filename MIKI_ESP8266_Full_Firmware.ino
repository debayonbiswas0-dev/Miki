/*
  MIKI AI DESK PET - ESP8266 FULL FIRMWARE
  Board: NodeMCU ESP8266 (ESP-12E)
  OLED: SSD1306 128x64 I2C
  Button: D6 to GND (INPUT_PULLUP)
  Passive buzzer: D5 to GND
  On-board LED: D4 (active LOW)

  Libraries:
    - ESP8266 board package
    - Adafruit GFX Library
    - Adafruit SSD1306
    - ArduinoJson 7.x

  Static IP example:
    Device IP: 192.168.1.200
    Router:    192.168.1.1

  IMPORTANT:
    Make sure 192.168.1.200 is outside your router's DHCP pool
    or reserve it for this ESP8266 in your router settings.
*/

#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <ArduinoJson.h>
#include <EEPROM.h>
#include <time.h>

// -------------------- USER SETTINGS --------------------
const char* WIFI_SSID     = "YOUR_WIFI_NAME";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";

const char* PET_DEFAULT_NAME = "MIKI";
const char* TIME_ZONE        = "BDT-6";  // Bangladesh UTC+6

// -------------------- STATIC NETWORK -------------------
IPAddress local_IP(192, 168, 1, 200);
IPAddress gateway(192, 168, 1, 1);
IPAddress subnet(255, 255, 255, 0);
IPAddress primaryDNS(8, 8, 8, 8);
IPAddress secondaryDNS(1, 1, 1, 1);

// -------------------- HARDWARE PINS --------------------
#define OLED_SDA       D2
#define OLED_SCL       D1
#define BUZZER_PIN     D5
#define BUTTON_PIN     D6
#define BUILTIN_LED_PIN D4

#define SCREEN_WIDTH  128
#define SCREEN_HEIGHT 64
#define OLED_RESET    -1
#define EEPROM_SIZE   96

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);
ESP8266WebServer server(80);

// -------------------- PET STATE ------------------------
String petName = "MIKI";
String currentMood = "happy";
String customText = "";
bool sleeping = false;
bool goodBoy = false;
bool alarmEnabled = false;
bool alarmRinging = false;
int alarmHour = 7;
int alarmMinute = 0;
int textSize = 1;
bool textCentered = true;
unsigned long alarmRingStarted = 0;
unsigned long lastAppRequest = 0;
unsigned long lastButtonChange = 0;
unsigned long buttonDownAt = 0;
unsigned long lastButtonAction = 0;
unsigned long lastAnimation = 0;
bool buttonLastReading = HIGH;
bool buttonStableState = HIGH;
bool longPressHandled = false;
bool appSessionActive = false;
bool ledBlinking = false;
int ledBlinksRemaining = 0;
bool ledOn = false;
unsigned long ledNextChange = 0;
bool oledReady = false;
bool wifiWasConnected = false;
bool menuActive = false;
int menuIndex = 0;
String screenState = "face";
int alarmEditStep = 0; // 0=off, 1=hour, 2=minute
bool reactionGame = false;
bool reactionReady = false;
unsigned long reactionStarted = 0;
unsigned long reactionGoAt = 0;
int bestReactionMs = 9999;
unsigned long clickWindowStarted = 0;
uint8_t pendingClicks = 0;
const char* menuItems[] = {"BUTTON GUIDE", "SET ALARM", "GAME MODE", "EXIT"};


const unsigned long APP_SESSION_TIMEOUT = 15000UL;
const unsigned long DEBOUNCE_MS = 35UL;
const unsigned long LONG_PRESS_MS = 900UL;

// -------------------- HELPERS --------------------------
String jsonEscape(const String& input) {
  String out;
  out.reserve(input.length() + 8);
  for (size_t i = 0; i < input.length(); i++) {
    char c = input[i];
    if (c == '"' || c == '\\') out += '\\';
    if (c == '\n') { out += "\\n"; continue; }
    if (c == '\r') continue;
    out += c;
  }
  return out;
}

void sendJson(int statusCode, const String& body) {
  server.sendHeader("Access-Control-Allow-Origin", "*");
  server.sendHeader("Access-Control-Allow-Methods", "GET,POST,OPTIONS");
  server.sendHeader("Access-Control-Allow-Headers", "Content-Type");
  server.send(statusCode, "application/json", body);
}

void sendOk(const String& message = "ok") {
  sendJson(200, String("{\"ok\":true,\"message\":\"") + jsonEscape(message) + "\"}");
}

void handleOptions() {
  server.sendHeader("Access-Control-Allow-Origin", "*");
  server.sendHeader("Access-Control-Allow-Methods", "GET,POST,OPTIONS");
  server.sendHeader("Access-Control-Allow-Headers", "Content-Type");
  server.send(204);
}

String getArgValue(const String& key, const String& fallback = "") {
  if (server.hasArg(key)) return server.arg(key);
  if (server.hasArg("plain")) {
    StaticJsonDocument<512> doc;
    DeserializationError err = deserializeJson(doc, server.arg("plain"));
    if (!err && doc[key].is<const char*>()) return String(doc[key].as<const char*>());
    if (!err && doc[key].is<int>()) return String(doc[key].as<int>());
    if (!err && doc[key].is<bool>()) return doc[key].as<bool>() ? "true" : "false";
  }
  return fallback;
}

bool argBool(const String& key, bool fallback = false) {
  String v = getArgValue(key, fallback ? "true" : "false");
  v.toLowerCase();
  return v == "true" || v == "1" || v == "yes" || v == "on";
}

void buzzerBeep(int frequency = 1500, int duration = 70) {
  tone(BUZZER_PIN, frequency, duration);
}

void setLed(bool on) {
  // ESP8266 built-in LED is active LOW.
  digitalWrite(BUILTIN_LED_PIN, on ? LOW : HIGH);
}

void startTwoBlinkConnectionSignal() {
  // Exactly two short flashes, started only when a new app session is detected.
  ledBlinking = true;
  ledBlinksRemaining = 4; // ON/OFF x 2
  ledOn = false;
  ledNextChange = millis();
  showMessage("MIKI IS", "CONNECTED!");
  buzzerBeep(1800, 55);
}

void updateConnectionLed() {
  if (!ledBlinking || millis() < ledNextChange) return;

  ledOn = !ledOn;
  setLed(ledOn);
  ledNextChange = millis() + 150;
  ledBlinksRemaining--;

  if (ledBlinksRemaining <= 0) {
    ledBlinking = false;
    ledOn = false;
    setLed(false);
  }
}

void noteAppActivity() {
  unsigned long now = millis();
  if (!appSessionActive || (now - lastAppRequest > APP_SESSION_TIMEOUT)) {
    appSessionActive = true;
    startTwoBlinkConnectionSignal();
  }
  lastAppRequest = now;
}

// -------------------- OLED DISPLAY --------------------
void showMessage(const String& line1, const String& line2 = "") {
  screenState = "message";
  if (!oledReady) return;
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);
  display.setCursor(0, 18);
  display.println(line1);
  if (line2.length()) {
    display.setCursor(0, 34);
    display.println(line2);
  }
  display.display();
}

void drawFace(const String& mood) {
  screenState = "face";
  if (!oledReady) return;
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);

  // Face outline
  display.drawRoundRect(27, 7, 74, 50, 12, SSD1306_WHITE);

  if (mood == "sleep" || sleeping) {
    display.setTextSize(2);
    display.setCursor(43, 21);
    display.print("- -");
    display.setTextSize(1);
    display.setCursor(88, 5);
    display.print("Z");
    display.setCursor(96, 0);
    display.print("z");
  } else if (mood == "sad") {
    display.fillCircle(48, 25, 4, SSD1306_WHITE);
    display.fillCircle(80, 25, 4, SSD1306_WHITE);
    display.drawLine(43, 43, 85, 43, SSD1306_WHITE);
  } else if (mood == "angry") {
    display.drawLine(40, 17, 54, 22, SSD1306_WHITE);
    display.drawLine(74, 22, 88, 17, SSD1306_WHITE);
    display.fillCircle(48, 29, 4, SSD1306_WHITE);
    display.fillCircle(80, 29, 4, SSD1306_WHITE);
    display.drawLine(49, 45, 79, 45, SSD1306_WHITE);
  } else if (mood == "love") {
    display.fillCircle(46, 25, 5, SSD1306_WHITE);
    display.fillCircle(54, 25, 5, SSD1306_WHITE);
    display.fillTriangle(41, 27, 59, 27, 50, 39, SSD1306_WHITE);
    display.fillCircle(74, 25, 5, SSD1306_WHITE);
    display.fillCircle(82, 25, 5, SSD1306_WHITE);
    display.fillTriangle(69, 27, 87, 27, 78, 39, SSD1306_WHITE);
    display.drawLine(48, 47, 80, 47, SSD1306_WHITE);
  } else {
    display.fillCircle(48, 25, 5, SSD1306_WHITE);
    display.fillCircle(80, 25, 5, SSD1306_WHITE);
    display.drawLine(46, 41, 52, 45, SSD1306_WHITE);
    display.drawLine(52, 45, 76, 45, SSD1306_WHITE);
    display.drawLine(76, 45, 82, 41, SSD1306_WHITE);
  }

  display.setTextSize(1);
  display.setCursor(0, 0);
  display.print(petName);
  if (goodBoy) {
    display.setCursor(84, 0);
    display.print("*GOOD*");
  }
  display.display();
}

void showCustomText() {
  if (!oledReady) return;
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(constrain(textSize, 1, 2));
  int16_t x1, y1;
  uint16_t w, h;
  display.getTextBounds(customText, 0, 0, &x1, &y1, &w, &h);
  int x = textCentered ? max(0, (SCREEN_WIDTH - (int)w) / 2) : 0;
  display.setCursor(x, 24);
  display.println(customText);
  display.display();
}

void showStartup() {
  showMessage("HELLO DIPTO");
  delay(1200);
  showMessage("YOUR PET IS", petName);
  delay(1100);
  drawFace("happy");
}

// -------------------- EEPROM PET NAME ------------------
void savePetName() {
  EEPROM.begin(EEPROM_SIZE);
  for (int i = 0; i < 24; i++) EEPROM.write(i, 0);
  for (unsigned int i = 0; i < petName.length() && i < 23; i++) {
    EEPROM.write(i, petName[i]);
  }
  EEPROM.commit();
  EEPROM.end();
}

void loadPetName() {
  EEPROM.begin(EEPROM_SIZE);
  String saved;
  for (int i = 0; i < 24; i++) {
    char c = EEPROM.read(i);
    if (c == 0 || c == (char)0xFF) break;
    if (c >= 32 && c <= 126) saved += c;
  }
  EEPROM.end();
  if (saved.length() > 0) petName = saved;
  else petName = PET_DEFAULT_NAME;
}

// -------------------- TIME & ALARM ---------------------
bool timeIsValid() {
  return time(nullptr) > 1700000000;
}

void startAlarm() {
  alarmRinging = true;
  alarmRingStarted = millis();
  showMessage("ALARM!", "Press button to stop");
  buzzerBeep(2200, 250);
}

void updateAlarm() {
  if (alarmRinging) {
    if ((millis() / 350) % 2 == 0) tone(BUZZER_PIN, 1900);
    else noTone(BUZZER_PIN);
    return;
  }
  if (!alarmEnabled || sleeping || !timeIsValid()) return;
  time_t now = time(nullptr);
  struct tm* t = localtime(&now);
  if (t && t->tm_hour == alarmHour && t->tm_min == alarmMinute && t->tm_sec < 3) startAlarm();
}

// -------------------- BUTTON ---------------------------
void stopAlarm() {
  alarmRinging = false;
  noTone(BUZZER_PIN);
  showMessage("ALARM STOPPED", "Good morning!");
  delay(700);
  drawFace("happy");
}

void drawMenu() {
  screenState = "menu";
  if (!oledReady) return;
  display.clearDisplay(); display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1); display.setCursor(0,0); display.print("MIKI MENU");
  display.drawLine(0,11,127,11,SSD1306_WHITE);
  display.setTextSize(1); display.setCursor(0,20); display.print("> "); display.print(menuItems[menuIndex]);
  display.setCursor(0,43); display.print("1: NEXT  2: SELECT");
  display.setCursor(0,54); display.print("HOLD: BACK"); display.display();
}
void showButtonGuide() {
  showMessage("BUTTON GUIDE", "1x Next / Mood");
  delay(900); showMessage("2x Select", "Hold: Back / Exit");
  delay(900); showMessage("3x: Open Menu", "Alarm: Menu > Set");
  delay(900); drawMenu();
}
void enterMenu() { menuActive=true; menuIndex=0; alarmEditStep=0; drawMenu(); buzzerBeep(1700,60); }
void selectMenuItem() {
  if (menuIndex==0) { showButtonGuide(); }
  else if (menuIndex==1) {
    alarmEditStep=1; screenState="alarm-edit";
    showMessage("SET ALARM HOUR", String(alarmHour)+": (1x + / 2x next)");
  } else if (menuIndex==2) {
    menuActive=false; reactionGame=true; reactionReady=false;
    reactionGoAt=millis()+1500+(random(0,3500));
    showMessage("REACTION GAME", "Wait for GO!");
  } else { menuActive=false; drawFace(currentMood); }
}
void handleMenuClick(uint8_t clicks) {
  if (alarmEditStep) {
    if (clicks==1) {
      if (alarmEditStep==1) alarmHour=(alarmHour+1)%24;
      else alarmMinute=(alarmMinute+1)%60;
      showMessage(alarmEditStep==1?"SET ALARM HOUR":"SET ALARM MINUTE", String(alarmHour)+":"+(alarmMinute<10?"0":"")+String(alarmMinute));
    } else if (clicks>=2) {
      if (alarmEditStep==1) { alarmEditStep=2; showMessage("SET ALARM MINUTE", String(alarmHour)+":"+(alarmMinute<10?"0":"")+String(alarmMinute)); }
      else { alarmEditStep=0; alarmEnabled=true; menuActive=false; showMessage("ALARM SAVED", String(alarmHour)+":"+(alarmMinute<10?"0":"")+String(alarmMinute)); delay(900); drawFace(currentMood); }
    }
    return;
  }
  if (reactionGame) {
    if (!reactionReady) { showMessage("TOO EARLY!", "Try again"); reactionGame=false; delay(500); drawFace(currentMood); }
    else { int score=(int)(millis()-reactionStarted); if(score<bestReactionMs) bestReactionMs=score; reactionGame=false; showMessage("REACTION MS", String(score)+"  BEST "+String(bestReactionMs)); delay(1200); drawFace(currentMood); }
    return;
  }
  if (!menuActive) {
    if (clicks>=3) enterMenu();
    else if (clicks==1) {
      if (alarmRinging) { stopAlarm(); return; }
      if (sleeping) { sleeping=false; currentMood="happy"; drawFace(currentMood); return; }
      const char* moods[]={"happy","sad","angry","love","sleep","surprised","cool","excited","shy","confused","hungry","tired","cry","laugh","wink","dance","proud","scared","thinking","sick","playful","bored","wow","normal"};
      static uint8_t moodIndex=0; moodIndex=(moodIndex+1)%24; currentMood=moods[moodIndex]; sleeping=(currentMood=="sleep"); drawFace(currentMood);
    } else if (clicks==2) { showMessage("MIKI ALARM", alarmEnabled?"Alarm is ON":"Alarm is OFF"); delay(700); drawFace(currentMood); }
  } else {
    if (clicks==1) { menuIndex=(menuIndex+1)%4; drawMenu(); }
    else if (clicks>=2) selectMenuItem();
  }
}
void handleLongPress() {
  if (alarmRinging) { stopAlarm(); return; }
  if (menuActive || alarmEditStep) { menuActive=false; alarmEditStep=0; drawFace(currentMood); return; }
  goodBoy=!goodBoy; buzzerBeep(goodBoy?2000:900,120); showMessage(goodBoy?"GOOD BOY MODE":"GOOD BOY OFF",petName); delay(500); drawFace(currentMood);
}
void updateButton() {
  if (reactionGame && !reactionReady && millis()>=reactionGoAt) { reactionReady=true; reactionStarted=millis(); showMessage("GO! PRESS NOW", "Best: "+String(bestReactionMs)); }
  bool reading=digitalRead(BUTTON_PIN); unsigned long now=millis();
  if (reading!=buttonLastReading) { lastButtonChange=now; buttonLastReading=reading; }
  if ((now-lastButtonChange)>DEBOUNCE_MS && reading!=buttonStableState) {
    buttonStableState=reading;
    if (buttonStableState==LOW) { buttonDownAt=now; longPressHandled=false; }
    else if (!longPressHandled) { pendingClicks++; clickWindowStarted=now; }
  }
  if (buttonStableState==LOW && !longPressHandled && now-buttonDownAt>=LONG_PRESS_MS) { longPressHandled=true; pendingClicks=0; handleLongPress(); }
  if (pendingClicks && now-clickWindowStarted>420UL) { uint8_t c=pendingClicks; pendingClicks=0; handleMenuClick(c); }
}

// -------------------- API HANDLERS ---------------------
void handleRoot() {
  noteAppActivity();
  server.sendHeader("Access-Control-Allow-Origin", "*");
  server.send(200, "text/plain", "MIKI ESP8266 API is running");
}

void handleStatus() {
  noteAppActivity();
  String json = "{";
  json += "\"ok\":true,";
  json += "\"name\":\"" + jsonEscape(petName) + "\",";
  json += "\"mood\":\"" + jsonEscape(currentMood) + "\",";
  json += "\"sleeping\":" + String(sleeping ? "true" : "false") + ",";
  json += "\"goodBoy\":" + String(goodBoy ? "true" : "false") + ",";
  json += "\"alarmEnabled\":" + String(alarmEnabled ? "true" : "false") + ",";
  json += "\"alarmRinging\":" + String(alarmRinging ? "true" : "false") + ",";
  json += "\"alarmHour\":" + String(alarmHour) + ",";
  json += "\"alarmMinute\":" + String(alarmMinute) + ",";
  json += "\"ip\":\"" + WiFi.localIP().toString() + "\",";
  json += "\"connected\":true,";
  json += "\"menuActive\":" + String(menuActive ? "true" : "false") + ",";
  json += "\"menuIndex\":" + String(menuIndex) + ",";
  json += "\"screen\":\"" + screenState + "\",";
  json += "\"reactionGame\":" + String(reactionGame ? "true" : "false") + ",";
  json += "\"reactionReady\":" + String(reactionReady ? "true" : "false");
  json += "}";
  sendJson(200, json);
}

void handleName() {
  noteAppActivity();
  String newName = getArgValue("name", "");
  newName.trim();
  if (newName.length() == 0 || newName.length() > 16) {
    sendJson(400, "{\"ok\":false,\"error\":\"Name must be 1-16 characters\"}");
    return;
  }
  petName = newName;
  savePetName();
  showMessage("NAME UPDATED", petName);
  delay(500);
  drawFace(currentMood);
  sendOk("Pet name saved");
}

void handleText() {
  noteAppActivity();
  customText = getArgValue("text", "");
  customText.trim();
  if (customText.length() > 80) customText = customText.substring(0, 80);
  String sizeValue = getArgValue("size", "1");
  textSize = constrain(sizeValue.toInt(), 1, 2);
  textCentered = argBool("center", true);
  showCustomText();
  sendOk("Text displayed");
}

void handleMood() {
  noteAppActivity();
  String mood = getArgValue("mood", "happy");
  mood.toLowerCase();
  currentMood = mood;
  sleeping = (mood == "sleep");
  drawFace(currentMood);
  sendOk("Mood changed");
}

void handleSleep() {
  noteAppActivity();
  sleeping = true;
  currentMood = "sleep";
  noTone(BUZZER_PIN);
  drawFace("sleep");
  sendOk("MIKI is sleeping");
}

void handleWake() {
  noteAppActivity();
  sleeping = false;
  currentMood = "happy";
  drawFace("happy");
  buzzerBeep(1500, 70);
  sendOk("MIKI woke up");
}

void handleGoodBoy() {
  noteAppActivity();
  goodBoy = argBool("enabled", !goodBoy);
  drawFace(currentMood);
  sendOk(goodBoy ? "Good Boy mode on" : "Good Boy mode off");
}

void handleAlarm() {
  noteAppActivity();
  String enabled = getArgValue("enabled", "");
  if (enabled.length()) alarmEnabled = (enabled == "true" || enabled == "1");
  if (server.hasArg("hour") || server.hasArg("plain")) {
    String h = getArgValue("hour", String(alarmHour));
    String m = getArgValue("minute", String(alarmMinute));
    alarmHour = constrain(h.toInt(), 0, 23);
    alarmMinute = constrain(m.toInt(), 0, 59);
  }
  sendOk("Alarm settings updated");
}

void handleMenu() {
  noteAppActivity();
  String action=getArgValue("action", "open");
  if (action=="open") enterMenu();
  else if (action=="close") { menuActive=false; alarmEditStep=0; drawFace(currentMood); }
  else if (action=="next") { menuIndex=(menuIndex+1)%4; drawMenu(); }
  else if (action=="select") selectMenuItem();
  sendOk("Menu updated");
}

void handleAlarmStop() {
  noteAppActivity();
  stopAlarm();
  sendOk("Alarm stopped");
}

void handleNotFound() {
  server.sendHeader("Access-Control-Allow-Origin", "*");
  server.send(404, "application/json", "{\"ok\":false,\"error\":\"Not found\"}");
}

void setupRoutes() {
  server.on("/", HTTP_GET, handleRoot);
  server.on("/api/status", HTTP_GET, handleStatus);
  server.on("/api/name", HTTP_POST, handleName);
  server.on("/api/text", HTTP_POST, handleText);
  server.on("/api/mood", HTTP_POST, handleMood);
  server.on("/api/sleep", HTTP_POST, handleSleep);
  server.on("/api/wake", HTTP_POST, handleWake);
  server.on("/api/goodboy", HTTP_POST, handleGoodBoy);
  server.on("/api/alarm", HTTP_POST, handleAlarm);
  server.on("/api/alarm/stop", HTTP_POST, handleAlarmStop);
  server.on("/api/menu", HTTP_POST, handleMenu);

  server.on("/api/connect", HTTP_GET, []() {
    noteAppActivity();
    sendOk("MIKI IS CONNECTED");
  });

  server.onNotFound([]() {
    if (server.method() == HTTP_OPTIONS) handleOptions();
    else handleNotFound();
  });
}

// -------------------- WIFI -----------------------------
void connectWiFi() {
  WiFi.mode(WIFI_STA);
  WiFi.persistent(true);
  WiFi.setAutoReconnect(true);

  if (!WiFi.config(local_IP, gateway, subnet, primaryDNS, secondaryDNS)) {
    Serial.println(F("Static IP config failed; check router network."));
  }

  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print(F("Connecting to Wi-Fi"));

  unsigned long started = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - started < 20000UL) {
    delay(300);
    Serial.print('.');
    yield();
  }
  Serial.println();

  if (WiFi.status() == WL_CONNECTED) {
    wifiWasConnected = true;
    Serial.print(F("MIKI IP: "));
    Serial.println(WiFi.localIP());
    configTime(TIME_ZONE, "pool.ntp.org", "time.google.com");
    showMessage("WIFI CONNECTED", WiFi.localIP().toString());
    delay(900);
  } else {
    showMessage("WIFI NOT FOUND", "Check settings");
  }
}

// -------------------- SETUP & LOOP ---------------------
void setup() {
  Serial.begin(115200);
  pinMode(BUZZER_PIN, OUTPUT);
  noTone(BUZZER_PIN);
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  pinMode(BUILTIN_LED_PIN, OUTPUT);
  setLed(false);

  Wire.begin(OLED_SDA, OLED_SCL);
  oledReady = display.begin(SSD1306_SWITCHCAPVCC, 0x3C);
  if (!oledReady) {
    Serial.println(F("SSD1306 not found. Check OLED address/wiring."));
  }

  loadPetName();
  randomSeed(analogRead(A0));
  showStartup();

  connectWiFi();
  setupRoutes();
  server.begin();

  if (WiFi.status() == WL_CONNECTED) {
    showMessage("MIKI IS READY", WiFi.localIP().toString());
    delay(900);
    drawFace("happy");
  }
}

void loop() {
  server.handleClient();
  updateButton();
  updateConnectionLed();
  updateAlarm();

  if (WiFi.status() != WL_CONNECTED) {
    appSessionActive = false;
    if (millis() % 10000UL < 8) {
      WiFi.reconnect();
    }
  }

  // Return from temporary messages to the pet face after a short interval.
  if (!ledBlinking && !alarmRinging && !sleeping && !menuActive && !alarmEditStep && !reactionGame &&
      customText.length() == 0 && millis() - lastAnimation > 12000UL) {
    lastAnimation = millis();
    drawFace(currentMood);
  }

  yield();
}
