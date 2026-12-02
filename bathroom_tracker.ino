#include <WiFi.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>

// fill these in
const char* WIFI_NAME = "Brown-Guest";
const char* WIFI_PASS = ""; // Brown Guest has no password, put yours here for a home network or hotspot
const char* API_URL = "https://script.google.com/macros/s/AKfycbwnCYxi4MS-oaYcjqsbf8JDC1YCS9-rg6sC7b5xQ1MQpZWIZ1fEcNpuqEZ_NOmdcILUIQ/exec";
const char* ROOM = "room1"; // has to match column A in the sheet

// pins
const int trigPin = 5;
const int echoPin = 18;
const int ledPin = 4;

// settings
const float CRIT_DIST = 30;          // closer than this means door open (change per room)
const int SAFE_CHECK = 3;            // readings in a row before we believe the door changed
const unsigned long HOLD_MS = 15000; // open longer than this means held open
const unsigned long PING_MS = 60;    // time between sensor pings

enum State { VACANT, ENTERING, OCCUPIED, EXITING, HELD_OPEN };
State state = VACANT;

bool doorOpen = false;      // what we currently believe the door is doing
int streak = 0;             // readings in a row that disagree with doorOpen
unsigned long openedAt = 0; // when the door last opened
unsigned long lastPing = 0;

void setup() {
  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);
  pinMode(ledPin, OUTPUT);
  Serial.begin(115200);
  connectWifi();
  setState(VACANT); // start fresh and tell the sheet
}

void loop() {
  if (millis() - lastPing < PING_MS) return; // not time to ping yet
  lastPing = millis();

  bool changed = updateDoor();
  bool justOpened = changed && doorOpen;
  bool justClosed = changed && !doorOpen;
  unsigned long openFor = millis() - openedAt;

  switch (state) {
    case VACANT:
      if (justOpened) setState(ENTERING);
      break;

    case ENTERING:
      if (justClosed) setState(OCCUPIED);              // they went in and closed it
      else if (openFor > HOLD_MS) setState(HELD_OPEN); // nobody closed it
      break;

    case OCCUPIED:
      if (justOpened) setState(EXITING);
      break;

    case EXITING:
      if (justClosed) setState(VACANT);                // they left and closed it
      else if (openFor > HOLD_MS) setState(HELD_OPEN);
      break;

    case HELD_OPEN:
      if (justClosed) setState(VACANT);                // cleaning done or door unpropped
      break;
  }

  updateLed();
}

// WiFi and sending to the sheet

void connectWifi() {
  WiFi.begin(WIFI_NAME, WIFI_PASS);
  Serial.print("Connecting to WiFi");
  int tries = 0;
  while (WiFi.status() != WL_CONNECTED && tries < 40) { // try for about 20 sec
    delay(500);
    Serial.print(".");
    tries++;
  }
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println(" connected!");
  } else {
    Serial.println(" failed, running without WiFi");
  }
}

void sendStatus(const char* status) {
  if (WiFi.status() != WL_CONNECTED) { // lost WiFi so try to get it back
    WiFi.reconnect();
    Serial.println("No WiFi, didn't send");
    return;
  }
  WiFiClientSecure client;
  client.setInsecure(); // skip checking Google's security certificate, fine for a prototype
  HTTPClient http;
  String url = String(API_URL) + "?room=" + ROOM + "&status=" + status;
  http.begin(client, url);
  http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS); // Google bounces you to a second URL
  int code = http.GET();
  Serial.print("Sent to sheet, got code ");
  Serial.println(code); // 200 means it worked
  http.end();
}

// states

void setState(State s) {
  state = s;
  printState();
  // only send the ones the website cares about
  if (s == VACANT) sendStatus("VACANT");
  else if (s == OCCUPIED) sendStatus("OCCUPIED");
  else if (s == HELD_OPEN) sendStatus("HELD%20OPEN"); // %20 is how you write a space in a URL
}

void printState() {
  switch (state) {
    case VACANT:    Serial.println("VACANT"); break;
    case ENTERING:  Serial.println("ENTERING"); break;
    case OCCUPIED:  Serial.println("OCCUPIED"); break;
    case EXITING:   Serial.println("EXITING"); break;
    case HELD_OPEN: Serial.println("HELD OPEN"); break;
  }
}

void updateLed() {
  if (state == HELD_OPEN) {
    digitalWrite(ledPin, (millis() / 500) % 2); // blink
  } else if (state == VACANT) {
    digitalWrite(ledPin, LOW);
  } else {
    digitalWrite(ledPin, HIGH); // entering, occupied, exiting
  }
}

// sensor

// only flips doorOpen after SAFE_CHECK readings in a row agree
bool updateDoor() {
  bool readingOpen = getDistance() < CRIT_DIST;
  if (readingOpen == doorOpen) {
    streak = 0;
    return false;
  }
  streak++;
  if (streak < SAFE_CHECK) return false;
  doorOpen = readingOpen;
  streak = 0;
  if (doorOpen) openedAt = millis();
  return true; // door really changed
}

float getDistance() {
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH); // tell the sensor to send a sound pulse
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);
  long duration = pulseIn(echoPin, HIGH, 30000); // time how long the echo takes
  if (duration == 0) return 999; // no echo means nothing there
  return duration * 0.0343 / 2; // turn time into cm
}
