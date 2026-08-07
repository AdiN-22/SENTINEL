#include <Wire.h>
#include <SPI.h>
#include <LoRa.h>
#include <TinyGPSPlus.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SH110X.h>
#include "MAX30105.h"

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64

// LoRa pins (VSPI)
#define LORA_SCK   18
#define LORA_MISO  19
#define LORA_MOSI  23
#define LORA_NSS   5
#define LORA_RST   14
#define LORA_DIO0  2
#define LORA_FREQ  433E6

// GPS UART2
#define GPS_RX_PIN 16
#define GPS_TX_PIN 17
#define GPS_BAUD   9600

Adafruit_SH1106G display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);
Adafruit_MPU6050 mpu;
MAX30105 particleSensor;
TinyGPSPlus gps;
HardwareSerial GPSSerial(2);

unsigned long lastSend = 0;
const unsigned long SEND_INTERVAL = 500;
unsigned long packetCount = 0;
unsigned long failCount = 0;

void setup() {
  Serial.begin(115200);
  Wire.begin(21, 22);
  GPSSerial.begin(GPS_BAUD, SERIAL_8N1, GPS_RX_PIN, GPS_TX_PIN);

  if (!display.begin(0x3C, true)) {
    Serial.println("SH1106 OLED not found");
    while (1);
  }
  display.clearDisplay();
  display.setTextColor(SH110X_WHITE);
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.println("Initializing...");
  display.display();

  if (!mpu.begin()) {
    Serial.println("MPU6050 not found");
    display.clearDisplay();
    display.setCursor(0,0);
    display.println("MPU6050 ERROR");
    display.display();
    while (1);
  }

  if (!particleSensor.begin(Wire, I2C_SPEED_STANDARD)) {
    Serial.println("MAX30102 not found");
    display.clearDisplay();
    display.setCursor(0,0);
    display.println("MAX30102 ERROR");
    display.display();
    while (1);
  }
  particleSensor.setup();

  SPI.begin(LORA_SCK, LORA_MISO, LORA_MOSI, LORA_NSS);
  LoRa.setPins(LORA_NSS, LORA_RST, LORA_DIO0);

  if (!LoRa.begin(LORA_FREQ)) {
    Serial.println("LoRa init failed");
    display.clearDisplay();
    display.setCursor(0,0);
    display.println("LoRa ERROR");
    display.display();
    while (1);
  }

  LoRa.setSpreadingFactor(7);
  LoRa.setSignalBandwidth(125E3);
  LoRa.setCodingRate4(5);
  LoRa.setTxPower(17);

  display.clearDisplay();
  display.setCursor(0,0);
  display.println("System Ready");
  display.display();
  delay(1000);
}

void loop() {
  while (GPSSerial.available() > 0) {
    gps.encode(GPSSerial.read());
  }

  sensors_event_t a, g, temp;
  mpu.getEvent(&a, &g, &temp);
  long irValue = particleSensor.getIR();

  bool gpsFix = gps.location.isValid();
  double lat = gpsFix ? gps.location.lat() : 0.0;
  double lng = gpsFix ? gps.location.lng() : 0.0;
  int sats = gps.satellites.isValid() ? gps.satellites.value() : 0;

  Serial.print("AX:"); Serial.print(a.acceleration.x,1);
  Serial.print(" AY:"); Serial.print(a.acceleration.y,1);
  Serial.print(" AZ:"); Serial.print(a.acceleration.z,1);
  Serial.print(" GX:"); Serial.print(g.gyro.x,1);
  Serial.print(" GY:"); Serial.print(g.gyro.y,1);
  Serial.print(" GZ:"); Serial.print(g.gyro.z,1);
  Serial.print(" IR:"); Serial.print(irValue);
  Serial.print(" LAT:"); Serial.print(lat, 6);
  Serial.print(" LNG:"); Serial.print(lng, 6);
  Serial.print(" SATS:"); Serial.println(sats);

  if (millis() - lastSend >= SEND_INTERVAL) {
    lastSend = millis();

    LoRa.beginPacket();
    LoRa.print("AX:"); LoRa.print(a.acceleration.x,1);
    LoRa.print(",AY:"); LoRa.print(a.acceleration.y,1);
    LoRa.print(",AZ:"); LoRa.print(a.acceleration.z,1);
    LoRa.print(",GX:"); LoRa.print(g.gyro.x,1);
    LoRa.print(",GY:"); LoRa.print(g.gyro.y,1);
    LoRa.print(",GZ:"); LoRa.print(g.gyro.z,1);
    LoRa.print(",IR:"); LoRa.print(irValue);
    LoRa.print(",LAT:"); LoRa.print(lat, 6);
    LoRa.print(",LNG:"); LoRa.print(lng, 6);
    LoRa.print(",SAT:"); LoRa.print(sats);
    bool sent = LoRa.endPacket();

    if (sent) {
      packetCount++;
      Serial.print("LoRa TX OK #"); Serial.println(packetCount);
    } else {
      failCount++;
      Serial.println("LoRa TX FAILED");
    }
  }

  display.clearDisplay();
  display.setTextSize(1);
  display.setCursor(0,0);
  display.print("AX:"); display.println(a.acceleration.x,1);
  display.print("GX:"); display.println(g.gyro.x,1);
  display.print("IR:"); display.println(irValue);

  if (gpsFix) {
    display.print("Lat:"); display.println(lat, 5);
    display.print("Lng:"); display.println(lng, 5);
  } else {
    display.println("GPS: No Fix");
  }
  display.print("Sats:"); display.println(sats);
  display.print("TX:"); display.print(packetCount);
  display.print(" F:"); display.println(failCount);
  display.display();

  delay(200);
}
