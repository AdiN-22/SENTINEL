#include <SPI.h>
#include <LoRa.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SH110X.h>
#define LORA_SCK   18
#define LORA_MISO  19
#define LORA_MOSI  23
#define LORA_NSS   5
#define LORA_RST   14
#define LORA_DIO0  2
#define LORA_FREQ  433E6
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
Adafruit_SH1106G display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);
#define LINK_TIMEOUT_MS 5000
unsigned long rxCount = 0;
unsigned long lastRxTime = 0;
bool linkLost = false;
float ax, ay, az, gx, gy, gz;
long irValue;
double lat, lng;
int sats;
int lastRssi = 0;
void setup() {
  Serial.begin(115200);
  Wire.begin(21, 22);
  if (!display.begin(0x3C, true)) {
    Serial.println("OLED not found");
  } else {
    display.clearDisplay();
    display.setTextColor(SH110X_WHITE);
    display.setTextSize(1);
    display.setCursor(0, 0);
    display.println("Base Station");
    display.println("Initializing...");
    display.display();
  }
  SPI.begin(LORA_SCK, LORA_MISO, LORA_MOSI, LORA_NSS);
  LoRa.setPins(LORA_NSS, LORA_RST, LORA_DIO0);
  if (!LoRa.begin(LORA_FREQ)) {
    Serial.println("LoRa init failed");
    display.clearDisplay();
    display.setCursor(0, 0);
    display.println("LoRa ERROR");
    display.display();
    while (1);
  }
  LoRa.setSpreadingFactor(7);
  LoRa.setSignalBandwidth(125E3);
  LoRa.setCodingRate4(5);
  Serial.println("Base station ready — listening...");
  display.clearDisplay();
  display.setCursor(0, 0);
  display.println("Listening...");
  display.display();
  lastRxTime = millis();
}
void loop() {
  int packetSize = LoRa.parsePacket();
  if (packetSize) {
    String payload = "";
    while (LoRa.available()) {
      payload += (char)LoRa.read();
    }
    lastRssi = LoRa.packetRssi();
    float snr = LoRa.packetSnr();
    rxCount++;
    lastRxTime = millis();
    linkLost = false;
    parsePayload(payload);
    Serial.print("RX #"); Serial.print(rxCount);
    Serial.print(" RSSI:"); Serial.print(lastRssi);
    Serial.print(" SNR:"); Serial.print(snr, 1);
    Serial.print(" | ");
    Serial.println(payload);
    updateDisplay();
  }
  if (!linkLost && millis() - lastRxTime > LINK_TIMEOUT_MS) {
    linkLost = true;
    Serial.println("ALERT: Link lost — no packet in 5s");
    display.clearDisplay();
    display.setCursor(0, 0);
    display.println("LINK LOST!");
    display.print("Last RX #"); display.println(rxCount);
    display.display();
  }
}
void updateDisplay() {
  display.clearDisplay();
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.print("RX#:"); display.print(rxCount);
  display.print(" RSSI:"); display.println(lastRssi);
  display.print("AX:"); display.print(ax, 1);
  display.print(" AZ:"); display.println(az, 1);
  display.print("IR:"); display.println(irValue);
  if (lat != 0.0 || lng != 0.0) {
    display.print("Lat:"); display.println(lat, 5);
    display.print("Lng:"); display.println(lng, 5);
  } else {
    display.println("GPS: No Fix");
  }
  display.print("Sats:"); display.println(sats);
  display.display();
}
void parsePayload(String data) {
  ax = extractFloat(data, "AX:");
  ay = extractFloat(data, "AY:");
  az = extractFloat(data, "AZ:");
  gx = extractFloat(data, "GX:");
  gy = extractFloat(data, "GY:");
  gz = extractFloat(data, "GZ:");
  irValue = (long)extractFloat(data, "IR:");
  lat = extractFloat(data, "LAT:");
  lng = extractFloat(data, "LNG:");
  sats = (int)extractFloat(data, "SAT:");
}
float extractFloat(String data, String key) {
  int start = data.indexOf(key);
  if (start == -1) return 0.0;
  start += key.length();
  int end = data.indexOf(",", start);
  if (end == -1) end = data.length();
  return data.substring(start, end).toFloat();
}
